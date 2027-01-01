/*
 * alien_gun.h -- two light guns on the "FirmSpaceGunok" Arduino firmware, which identifies as an Aliens gun (USB 04B4:6870):
 * each gun is a HID gamepad (X/Y on axes 0/1, buttons), and its recoil is a 2-byte HID output report { 0x02, 0x00|0x01 }.
 * One game instance plays ONE of the two guns (menu "Aliens Gun"). Shared by Time Crisis (engine/) and the System 23 host (tc2/).
 */
#ifndef ENG_ALIEN_GUN_H
#define ENG_ALIEN_GUN_H
#include <stdbool.h>

struct eng_ui_page;

void alien_gun_init(void);                        /* after the settings file is loaded */
bool alien_gun_is_ours(int device_index);         /* an SDL joystick that is one of these guns (kept away from the pad code) */
void alien_gun_scan(void);                        /* hot-plug */
bool alien_gun_aim(float *x, float *y, bool *on); /* false = no gun selected / plugged in; x, y = 0..1; on = false: off-screen */
bool alien_gun_held(const char *action);          /* "trigger", "pedal" or "coin" */
void alien_gun_recoil(bool on);                   /* call as often as wanted: the report is written on changes only */
int  alien_gun_player(void);                      /* 1 or 2 (1 when the guns are off) */
const struct eng_ui_page *alien_gun_page(void);   /* NULL before alien_gun_init (a game without a light gun) */
#endif
