/* gun_state_out.h -- the game's own credits / ammo / life as outputs, read from its RAM at the addresses of DJ GLiTCH's
 * MAME-LUA-SCRIPT-STATE-OUTPUTS database (database.lua, 2026.07.03; GPL-3.0). All are bytes. */
#ifndef ENG_GUN_STATE_OUT_H
#define ENG_GUN_STATE_OUT_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct { uint32_t credits, status, ammo, life; } gun_state_addr;     /* offsets into the RAM passed in */
typedef struct { int v[4]; int damage_left; int valid; } gun_state_cache;    /* zeroed = send everything */

/* one recoil pulse per shot: 3 frames on, then at least 1 off, so a solenoid is never left energised */
typedef struct { int on, off, pending; } gun_pulse;
static inline int gun_pulse_step(gun_pulse *p, int shot)
{
    if (shot) p->pending = 1;
    if (p->on) { if (--p->on) return 1; p->off = 1; return 0; }
    if (p->off) { p->off--; return 0; }
    if (p->pending) { p->pending = 0; p->on = 3; return 1; }
    return 0;
}

/* returns 1 when the ammo went down (a shot) */
static inline int gun_state_out(gun_state_cache *c, const uint8_t *ram, const gun_state_addr *a, int player, void (*pub)(const char *, int))
{
    const int now[4] = { ram[a->credits], ram[a->status], ram[a->ammo], ram[a->life] };
    static const char *const name[4] = { "Credits", "GameStatus", "Ammo", "Life" };
    char n[24];
    if (c->damage_left && --c->damage_left == 0) { snprintf(n, sizeof n, "P%d_Damage", player); pub(n, 0); }
    for (int i = 0; i < 4; i++) {
        if (c->valid && now[i] == c->v[i]) continue;
        if (i < 2) pub(name[i], now[i]);
        else { snprintf(n, sizeof n, "P%d_%s", player, name[i]); pub(n, now[i]); }
    }
    if (c->valid && now[3] < c->v[3] && c->v[3] <= 9) { snprintf(n, sizeof n, "P%d_Damage", player); pub(n, 1); c->damage_left = 6; }
    const int shot = c->valid && now[2] < c->v[2];
    memcpy(c->v, now, sizeof now);
    c->valid = 1;
    return shot;
}
#endif
