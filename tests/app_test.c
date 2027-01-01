/* SPDX-License-Identifier: GPL-3.0-only
 * The whole FM-1 firmware on a PC (tests/app_host.py): booted, played from its keys and knobs, its sound and screen read back,
 * and every write to the flash counted: there must be none. */
#include <stdio.h>
#include <sys/mman.h>
enum { CTL_ = sizeof pop_l / sizeof *pop_l };
static unsigned char nor[1 << 20]; static int writes, bad; unsigned sim_room = 100000;
int sim_erase(unsigned o) { printf("     erase %05X\n", o); writes++; return 0; }
int sim_prog(unsigned o, const unsigned char *s, unsigned n) { (void)s; printf("     write %05X, %u\n", o, n); writes++; return 0; }
int sim_read(unsigned o, unsigned char *d, unsigned n) { unsigned i; for (i = 0; i < n; i++) d[i] = nor[(o + i) & 0xFFFFF]; return 0; }
static unsigned short scr[240 * 240];
void sim_blit(unsigned x, unsigned y, unsigned w, unsigned h, const unsigned short *px) { unsigned i, j; for (j = 0; j < h; j++) for (i = 0; i < w; i++) scr[(y + j) * 240 + x + i] = px[j * w + i]; }
static void ok(const char *n, int v) { printf("%s %s\n", v ? "ok  " : "FAIL", n); if (!v) bad = 1; }
static float peak;
static void audio(unsigned ms)
{
    int32_t o[2 * CTL_]; unsigned n = ms * 441u / (10u * CTL_), i, k;
    for (k = 0; k < n; k++) { app_audio_block(o, CTL_, 0); for (i = 0; i < 2 * CTL_; i++) { float a = (float)(o[i] < 0 ? -o[i] : o[i]); if (a > peak) peak = a; } }
}
static void run(unsigned ms) { while (ms >= 40) { audio(40); app_frame(fm1_ms += 40); ms -= 40; } }
static void btn(unsigned id) { fm1_in.pressed |= 1u << id; app_frame(fm1_ms += 40); }
static void down(unsigned k) { fm1_in.notes_pressed |= 1u << k; fm1_in.notes |= 1u << k; app_frame(fm1_ms += 40); }
static void up(unsigned k) { fm1_in.notes &= ~(1u << k); app_frame(fm1_ms += 40); }
static void enc(unsigned id, int d) { fm1_in.enc_steps[id] = (int16_t)d; app_frame(fm1_ms += 40); }
static void shot(const char *n) { FILE *f = fopen(n, "wb"); int i; fprintf(f, "P6 240 240 255\n"); for (i = 0; i < 240 * 240; i++) { unsigned v = swap16(scr[i]); fputc(v >> 8 & 0xF8, f); fputc(v >> 3 & 0xFC, f); fputc(v << 3 & 0xF8, f); } fclose(f); }
int main(void)
{
    int c = 0, was = 0, i;
    if (mmap((void *)0x10000, 0x200000, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) { puts("no low memory"); return 1; }   /* the chip's registers: plain memory here */
    memset(nor, 0xFF, sizeof nor);                      /* a clean chip: what an update that was cut short left is the platform's to clear */
    app_boot_settings(); app_boot_storage(); app_boot_state(); app_frame(fm1_ms += 40); shot("build/fm1-start.ppm");
    ok("starts with three pop-ups", pop_S.nopen == 3 && !pop_S.on);
    btn(12); ok("PLAY plays", pop_S.on); run(2000); ok("and is heard", peak > 2000 && peak < 32768);
    down(0); up(0); ok("a white key closes a pop-up", !eng_is_open(0)); down(0); up(0); ok("and opens it", eng_is_open(0));
    enc(2, 9); ok("KNOB 1 is pushiness", pop_S.pushy == 10); enc(3, 100); ok("KNOB 2 is speed", pop_S.bpm == 180);
    for (i = 0; i < 1500; i++) { run(40); if (pop_S.phase != was) { was = pop_S.phase; if (was == 1) { if (!c++) { run(80); shot("build/fm1-crash.ppm"); } { static const unsigned char w[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26}; int k; for (k = 0; k < 4; k++) { int key = w[pop_S.want[k]]; down(key); up(key); } } } } }
    ok("it crashes and starts again", c >= 2); ok("never louder than full", peak < 32768);
    if (pop_S.phase == 1) { btn(12); btn(12); }
    while (pop_S.phase) run(40);
    btn(6); ok("EDIT", pop_S.editing); { int e = pop_S.edit, at0 = pop_P[e].p[0]; down(0); enc(3, 2); up(0); shot("build/fm1-edit.ppm"); ok("a held step takes KNOB 2's note", pop_P[e].p[0] != 255 && pop_P[e].p[0] != at0); }
    btn(9); btn(7); shot("build/fm1-glo.ppm"); btn(6); ok("EDIT again: done", !pop_S.editing);
    for (i = 0; i < 200000; i++) { int r = (int)eng_random(100); if (r < 40) down(eng_random(27)); else if (r < 60) { fm1_in.notes = 0; app_frame(fm1_ms += 40); } else if (r < 75) { unsigned b = eng_random(14); btn(b); } else if (r < 90) enc(eng_random(7), (int)eng_random(9) - 4); else audio(12); }
    ok("random hands", pop_S.nopen <= 16);
    ok("nothing was written to the flash", !writes);
    return bad;
}
