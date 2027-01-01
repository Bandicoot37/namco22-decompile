/* alien_gun.c -- see alien_gun.h. Settings (the game's cfg): alien_gun (0 off, 1, 2), alien_recoil, alien_swap,
 * alien_btn_trigger / _pedal / _coin, alien<n>_x0 / _x1 / _y0 / _y1 (calibration). ALIENGUN_DBG=1 logs axes and buttons. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include <eng_cfg.h>                 /* <>: each tree (engine/, tc2/src/eng/) resolves its own copy */
#include <eng_ui.h>
#include "alien_gun.h"

#define VID 0x04B4
#define PID 0x6870
#define HAVE_HID SDL_VERSION_ATLEAST(2, 0, 18)

static bool ready;
static int sel = 1, recoil_en = 1, swap;
static int btn[3] = { 0, 1, 2 };                  /* trigger, pedal, coin */
static const char *const btn_action[3] = { "trigger", "pedal", "coin" };
static const char *const btn_key[3] = { "alien_btn_trigger", "alien_btn_pedal", "alien_btn_coin" };
static SDL_Joystick *js[2];
static int cal[2][4];                             /* x0 x1 y0 y1: raw values at the top-left and bottom-right of the picture */
static int last_rec;
#if HAVE_HID
static SDL_hid_device *hid[2];
#endif

bool alien_gun_is_ours(int i) { return SDL_JoystickGetDeviceVendor(i) == VID && SDL_JoystickGetDeviceProduct(i) == PID; }
int  alien_gun_player(void) { return sel == 2 ? 2 : 1; }

static int hid_slot(void) { return (alien_gun_player() - 1) ^ swap; }

static bool hid_send(int slot, bool on)
{
#if HAVE_HID
    const unsigned char r[2] = { 0x02, on ? 0x01 : 0x00 };
    return hid[slot] && SDL_hid_write(hid[slot], r, sizeof r) >= 0;
#else
    (void)slot; (void)on; return false;
#endif
}

/* release only a solenoid this instance energised: the other gun belongs to the other instance */
static void release(void) { if (last_rec) hid_send(hid_slot(), false); last_rec = 0; }

void alien_gun_recoil(bool on)
{
    if (!ready) return;
    const int v = on && sel && recoil_en;
    if (v == last_rec) return;
    last_rec = v;
    if (!hid_send(hid_slot(), v) && v) {
        static bool said; if (!said) { said = true; fprintf(stderr, "[ALIEN] recoil: the HID device could not be written (Linux: see docs/ALIEN_GUN.md)\n"); }
    }
}

void alien_gun_scan(void)
{
    if (!ready) return;
    for (int g = 0; g < 2; g++) if (js[g]) { SDL_JoystickClose(js[g]); js[g] = NULL; }
    for (int i = 0, g = 0, n = SDL_NumJoysticks(); i < n && g < 2; i++)
        if (alien_gun_is_ours(i)) {
            js[g] = SDL_JoystickOpen(i);
            if (js[g]) { fprintf(stderr, "[ALIEN] gun %d: %s, %d axes, %d buttons\n", g + 1, SDL_JoystickName(js[g]),
                                 SDL_JoystickNumAxes(js[g]), SDL_JoystickNumButtons(js[g])); g++; }
        }
#if HAVE_HID
    release();
    for (int g = 0; g < 2; g++) if (hid[g]) { SDL_hid_close(hid[g]); hid[g] = NULL; }
    struct SDL_hid_device_info *list = SDL_hid_enumerate(VID, PID), *d;
    int g = 0;
    for (d = list; d && g < 2; d = d->next) {
        if (d->usage_page == 1 && d->usage != 4 && d->usage != 5) continue;   /* not the joystick / gamepad collection */
        hid[g] = SDL_hid_open_path(d->path, 0);
        if (hid[g]) { fprintf(stderr, "[ALIEN] recoil device %d: %s\n", g + 1, d->path); g++; }
    }
    SDL_hid_free_enumeration(list);
#endif
}

static void load_cal(void)
{
    static const char *const s[4] = { "x0", "x1", "y0", "y1" };
    for (int g = 0; g < 2; g++) for (int k = 0; k < 4; k++) {
        char key[24]; snprintf(key, sizeof key, "alien%d_%s", g + 1, s[k]);
        cal[g][k] = eng_cfg_int(key, (k & 1) ? 32767 : -32768);
    }
}

static void at_exit(void) { release(); }          /* never leave a solenoid energised */

void alien_gun_init(void)
{
    ready = true;
    sel = eng_cfg_int("alien_gun", 1); if (sel < 0 || sel > 2) sel = 1;
    recoil_en = eng_cfg_int("alien_recoil", 1) != 0;
    swap = eng_cfg_int("alien_swap", 0) != 0;
    for (int b = 0; b < 3; b++) btn[b] = eng_cfg_int(btn_key[b], b);
    load_cal();
    SDL_InitSubSystem(SDL_INIT_JOYSTICK);
#if HAVE_HID
    SDL_hid_init();
#endif
    alien_gun_scan();
    atexit(at_exit);
}

static SDL_Joystick *cur(void) { return ready && sel && js[sel - 1] && SDL_JoystickGetAttached(js[sel - 1]) ? js[sel - 1] : NULL; }

bool alien_gun_aim(float *x, float *y, bool *on)
{
    SDL_Joystick *j = cur();
    if (!j) return false;
    const int *c = cal[sel - 1];
    const int rx = SDL_JoystickGetAxis(j, 0), ry = SDL_JoystickGetAxis(j, 1);
    float nx = c[1] != c[0] ? (float)(rx - c[0]) / (float)(c[1] - c[0]) : 0.5f;
    float ny = c[3] != c[2] ? (float)(ry - c[2]) / (float)(c[3] - c[2]) : 0.5f;
    *on = nx > -0.02f && nx < 1.02f && ny > -0.02f && ny < 1.02f;
    *x = nx < 0 ? 0 : nx > 1 ? 1 : nx;
    *y = ny < 0 ? 0 : ny > 1 ? 1 : ny;
    { static int dbg = -1, n; if (dbg < 0) dbg = getenv("ALIENGUN_DBG") != NULL;
      if (dbg && ++n % 60 == 0) {
          fprintf(stderr, "[ALIEN] gun %d raw %d %d -> %.3f %.3f on %d buttons", sel, rx, ry, *x, *y, *on);
          for (int b = 0; b < SDL_JoystickNumButtons(j); b++) if (SDL_JoystickGetButton(j, b)) fprintf(stderr, " %d", b);
          fprintf(stderr, "\n"); } }
    return true;
}

bool alien_gun_held(const char *action)
{
    SDL_Joystick *j = cur();
    if (!j) return false;
    for (int b = 0; b < 3; b++)
        if (!strcmp(action, btn_action[b])) return SDL_JoystickGetButton(j, btn[b]) != 0;
    return false;
}

/* ---- the menu page ------------------------------------------------------ */
enum { R_GUN, R_RECOIL, R_SWAP, R_TEST, R_CAL, R_TRIGGER, R_PEDAL, R_COIN, R_N };
static int cap_what;                              /* 0 none, 1 calibrate top-left, 2 calibrate bottom-right, 3+b = bind button b */
static int cap_x, cap_y;

static bool capture(const SDL_Event *e, void *u)
{
    (void)u;
    if (!e) { cap_what = 0; return true; }        /* cancelled: the menu closed */
    if (e->type == SDL_KEYDOWN && e->key.keysym.scancode == SDL_SCANCODE_ESCAPE) { cap_what = 0; return true; }
    SDL_Joystick *j = cur();
    if (!j) { cap_what = 0; return true; }
    if (e->type != SDL_JOYBUTTONDOWN || e->jbutton.which != SDL_JoystickInstanceID(j)) return false;
    if (cap_what >= 3) {
        const int b = cap_what - 3;
        btn[b] = e->jbutton.button; eng_cfg_set_int(btn_key[b], btn[b]);
        cap_what = 0; return true;
    }
    const int x = SDL_JoystickGetAxis(j, 0), y = SDL_JoystickGetAxis(j, 1);
    if (cap_what == 1) { cap_x = x; cap_y = y; cap_what = 2; return false; }
    if (abs(x - cap_x) > 2000 && abs(y - cap_y) > 2000) {                   /* two real corners, not the same spot twice */
        const int v[4] = { cap_x, x, cap_y, y };
        static const char *const s[4] = { "x0", "x1", "y0", "y1" };
        for (int k = 0; k < 4; k++) { char key[24]; snprintf(key, sizeof key, "alien%d_%s", sel, s[k]); cal[sel - 1][k] = v[k]; eng_cfg_set_int(key, v[k]); }
        cap_what = 0; return true;
    }
    return false;
}

static int  nrows(void) { return R_N; }
static bool has_value(int r) { return r <= R_SWAP; }
static void text(int r, char *l, size_t ln, char *v, size_t vn)
{
    static const char *const label[R_N] = { "Gun", "HID recoil", "Recoil device", "Test recoil", "Calibrate", "Trigger button", "Pedal button", "Coin button" };
    snprintf(l, ln, "%s", label[r]);
    v[0] = 0;
    if (r == R_GUN) {
        if (!sel) snprintf(v, vn, "OFF");
        else snprintf(v, vn, "Gun %d (%s)", sel, cur() ? "connected" : "not found");
    } else if (r == R_RECOIL) snprintf(v, vn, "%s", recoil_en ? "ON" : "OFF");
    else if (r == R_SWAP) snprintf(v, vn, "%s", swap ? "swapped" : "same number");
    else if (r == R_CAL) snprintf(v, vn, "%s", cap_what == 1 ? "shoot TOP-LEFT" : cap_what == 2 ? "shoot BOTTOM-RIGHT" : "");
    else if (r >= R_TRIGGER) {
        const int b = r - R_TRIGGER;
        if (cap_what == 3 + b) snprintf(v, vn, "press a gun button");
        else snprintf(v, vn, "%d", btn[b]);
    }
}
static void change(int r, int dir)
{
    if (r == R_GUN) { release(); sel = (sel + (dir < 0 ? 2 : 1)) % 3; eng_cfg_set_int("alien_gun", sel); }
    else if (r == R_RECOIL) { release(); recoil_en = !recoil_en; eng_cfg_set_int("alien_recoil", recoil_en); }
    else if (r == R_SWAP) { release(); swap = !swap; eng_cfg_set_int("alien_swap", swap); }
    else if (r == R_TEST) { if (sel && hid_send(hid_slot(), true)) { SDL_Delay(60); hid_send(hid_slot(), false); } }
    else if (cur()) { cap_what = r == R_CAL ? 1 : 3 + (r - R_TRIGGER); eng_ui_capture_input(capture, NULL); }
}
static void notes(void (*line)(const char *fmt, ...))
{
    line("Gun 1 / Gun 2 = the two Aliens guns (04B4:6870); outputs are sent as P1_ / P2_");
    line("Calibrate: shoot the top-left corner, then the bottom-right one (Esc cancels)");
    line("HID recoil ON: remove the ghd lines from OutputHooker, or the gun is driven twice");
}
static const eng_ui_page page = { "Aliens Gun", 460, 160, 24, nrows, has_value, NULL, text, change, notes };
const struct eng_ui_page *alien_gun_page(void) { return ready ? &page : NULL; }
