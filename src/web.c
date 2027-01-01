/* SPDX-License-Identifier: GPL-3.0-only
 * The browser's host: the same instrument as on the FM-1, as WebAssembly. */
#include "pop.h"
#define X(n) __attribute__((export_name(#n), used))
static float L[4096], R[4096];
void *memset(void *d, int c, __SIZE_TYPE__ n) { uint8_t *p = d; while (n--) *p++ = (uint8_t)c; return d; }
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) { uint8_t *p = d; const uint8_t *q = s; while (n--) *p++ = *q++; return d; }
static float hz = 44100;
X(boot) void boot(float rate, uint32_t seed) { hz = rate; eng_boot(rate, seed); ui_boot(); ui_mouse = 1; }
X(power) void power(uint32_t seed);
X(rate) void rate(float r, uint32_t seed);
void rate(float r, uint32_t seed) { hz = r; static pop_t keep[NPOP]; state_t s = S; int i; for (i = 0; i < NPOP; i++) keep[i] = P[i]; eng_boot(r, seed); S = s; for (i = 0; i < NPOP; i++) P[i] = keep[i]; }
void power(uint32_t seed) { boot(hz, seed); }                   /* off and on */
X(start) void start(void) { eng_start(); }
X(render) void render(uint32_t n) { eng_run(L, R, n > 4096 ? 4096 : n); }
X(key) void key(int k, int d) { ui_key(k, d); }
X(btn) void btn(int b, int d) { ui_btn(b, d); }
X(turn) void turn(int r, int n) { ui_turn(r, n); }
X(draw) void draw(uint32_t ms) { if (ui_save && ui_quiet()) { ui_save = 0; ui_saved(SAVED_OK); } ui_draw(ms); }   /* (the page keeps every change by itself) */
X(left) float *left(void) { return L; }
X(right) float *right(void) { return R; }
X(screen) uint8_t *screen(void) { return fb; }
X(pal) const uint32_t *pal(void) { return PAL; }
X(keys) uint8_t *keys(void) { return led_key; }
X(btns) uint8_t *btns(void) { return led_btn; }
X(pops) pop_t *pops(void) { return P; }
X(loaded) void loaded(void) { ui_loaded(); }
X(factory) void factory(void) { int i; for (i = 0; i < NPOP; i++) P[i] = FACTORY[i]; ui_loaded(); }
X(editing) int editing(void) { return S.editing; }
X(where) int where(void) { return S.egg ? 9 : S.phase; }
