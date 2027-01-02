/* SPDX-License-Identifier: GPL-3.0-only
 * The whole instrument on a PC: hours of random hands, then the things that must be so. Writes its screens to build/. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/save.h"
static float L[512], R[512]; static uint32_t ms; static float peak; static double sum; static long ns;
#define OK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
static void run(int blocks) { while (blocks--) { eng_run(L, R, 512); for (int i = 0; i < 512; i++) { float a = L[i] < 0 ? -L[i] : L[i]; OK(a <= 1.f); if (a > peak) peak = a; sum += a * a; ns++; } ms += 12; } }
static void shot(const char *n) { char f[64]; ui_draw(ms); snprintf(f, 64, "build/%s.ppm", n); FILE *o = fopen(f, "wb"); fprintf(o, "P6 240 240 255\n"); for (int i = 0; i < PIX * PIX; i++) { uint32_t c = PAL[fb[i]]; fputc(c >> 16, o); fputc(c >> 8, o); fputc(c, o); } fclose(o); }
static void sane(void)
{
    OK(S.nopen <= NPOP); for (int i = 0; i < S.nopen; i++) for (int k = i + 1; k < S.nopen; k++) OK(S.open[i] != S.open[k]);
    for (int i = 0; i < NPOP; i++) { for (int j = 0; j < 3; j++) OK(memchr(P[i].w[j], 0, 10)); for (int s = 0; s < 16; s++) OK(P[i].p[s] < NNOTE || P[i].p[s] == REST); OK(P[i].v < 16 && P[i].l <= 10 && P[i].n <= 10 && abs(P[i].o) <= 2 && abs(P[i].b) <= 12); }
}
static const int W[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static void tap(int k) { ui_key(k, 1); ui_key(k, 0); }
int main(void)
{
    eng_boot(44100, 7); ui_boot(); shot("start");
    for (int i = 0; i < NERROR; i++) { OK(strlen(ERROR_[i]) <= 12); OK(!strncmp(ERROR_[i], "0X", 2) && strspn(ERROR_[i] + 2, "0123456789ABCDEF") == strlen(ERROR_[i]) - 2); }   /* real hex */
    { int ink = 0; for (int i = 0; i < PIX * 20; i++) ink += fb[i] == 22; OK(ink > 300); }   /* white letters along the top of the desktop */
    int crashes = 0, was = 0, boots = 0, code = -1;   /* (each crash is unlocked by hand) */ ui_btn(B_PLAY, 1);
    for (int i = 0; i < 86 * 240; i++) { run(1); if (S.phase != was) { was = S.phase; if (was == PH_CRASH) { crashes++; OK(S.error != code); code = S.error; if (crashes == 1) shot("crash"); } if (was == PH_CRASH) { run(300); OK(S.phase == PH_CRASH); for (int k = 0; k < 4; k++) tap(W[S.want[k]]); was = S.phase; } if (was == PH_BOOT) { boots++; run(150); if (boots == 1) shot("boot"); } } if (S.danger == 2 && !crashes) shot("danger"); sane(); }
    printf("four minutes: %d crashes, %d reboots, peak %.2f, level %.3f\n", crashes, boots, peak, sum / ns); OK(crashes >= 3 && boots >= crashes - 1);
    /* the start-up tune: each cake's new note is in its chord, and was not in the one before. The level of one pitch, by Goertzel's sum */
    { static const double HZ[8] = {130.81, 196.00, 261.63, 329.63, 466.16, 587.33, 698.46, 932.33}; double had[8] = {0};
      for (int c = 1; c <= 8; c++) {
          static float buf[2048]; syn_boot(44100); eng_play(0); syn_cake(c);
          for (int i = 0; i < 8; i++) eng_run(buf, R, 512); for (int i = 0; i < 4; i++) eng_run(buf + i * 512, R, 512);   /* (from where each ow starts) */
          double lv[8]; for (int n = 0; n < 8; n++) { double k = 2 * __builtin_cos(2 * 3.14159265358979 * HZ[n] / 44100), a = 0, b = 0; for (int i = 0; i < 2048; i++) { double t = buf[i] * (0.5 - 0.5 * __builtin_cos(2 * 3.14159265358979 * i / 2047)) + k * a - b; b = a; a = t; } lv[n] = __builtin_sqrt(a * a + b * b - k * a * b) / 2048; }
          OK(lv[c - 1] > 0.004); if (c > 1) OK(lv[c - 1] > 1.8 * had[c - 1]);   /* (a low cat has overtones up there) */ for (int n = 0; n < 8; n++) had[n] = lv[n]; } }
    /* the key code: the right four keys unlock it, a wrong one starts them again, and left alone it stays locked */
    for (int i = 0; i < NCODE; i++) for (int j = 0; j < 2; j++) OK(strlen(CODE[i][j]) <= 19);
    eng_boot(44100, 7); ui_boot(); ui_btn(B_REC, 1); OK(S.phase == PH_CRASH); run(20);
    tap(W[S.want[0]]); tap(W[S.want[1]]); OK(S.got == 2); shot("code"); tap(W[S.want[3]]); OK(S.got == 0 && S.phase == PH_CRASH);
    for (int i = 0; i < 4; i++) tap(W[S.want[i]]);
    OK(S.phase == PH_BOOT); peak = 0; { int i = 0; while (S.phase == PH_BOOT && i < 86 * 20) { run(1); i++; } OK(i > 250 && i < 450); } OK(peak > 0.25f);   /* the start-up tune is heard */ OK(S.phase == PH_PLAY && S.nopen == 1 && S.open[0] == 0); shot("unlocked");
    for (int n = 0; n < NCODE * 4; n++) { int c = S.code; eng_crash(); OK(S.phase == PH_CRASH && S.code != c); char f[8] = "code0"; f[4] += S.code; if (n & 1) S.boot = 8; shot(f); eng_play(0); }
    ui_btn(B_REC, 1); run(86 * 120); OK(S.phase == PH_CRASH);
    for (int b = 0; b < B_COUNT; b++) { run(60); peak = 0; ui_btn(b, 1); ui_btn(b, 0); run(30); OK(S.phase == PH_CRASH && S.on && !S.wrong && !S.got && !ui_save && peak > 0.15f && peak < 0.9f); } shot("nope");   /* every button only says nope */
    while (S.phase == PH_CRASH) tap(W[S.want[3]]); OK(S.phase == PH_DEAD); run(86 * 20);
    peak = 0; run(60); OK(peak < 0.01f); ui_btn(B_SAVE, 1); ui_btn(B_SAVE, 0); run(30); OK(peak > 0.15f && peak < 0.9f && S.phase == PH_DEAD); run(200); peak = 0; run(30); OK(peak < 0.01f); tap(W[3]); run(30); OK(peak > 0.15f);   /* the buzzer */
    peak = 0; ui_btn(B_PLAY, 1); ui_btn(B_PLAY, 0); run(30); OK(S.phase == PH_DEAD && peak > 0.15f);   /* PLAY is no way out */
    OK(ui_quiet()); ui_saved(SAVED_ASK); ui_btn(B_PLAY, 1); OK(S.phase == PH_DEAD); ui_saved(SAVED_ASK); ui_btn(B_REC, 1); OK(S.phase == PH_DEAD); ui_saved(SAVED_ASK); ui_btn(B_SAVE, 1); OK(ui_save == 2 && S.phase == PH_DEAD); ui_save = 0;
    eng_play(0); OK(S.phase == PH_PLAY && !S.on);
    { static float l[64], r[64]; FILE *o = fopen("build/nope.raw", "wb"); syn_boot(44100); syn_nope(); for (int i = 0; i < 400; i++) { syn_run(l, 64); fwrite(l, 4, 64, o); } fclose(o); syn_boot(44100); (void)r; }
    /* ten wrong keys, and right ones are free, then the message until PLAY or the power */
    eng_boot(44100, 7); ui_boot(); ui_btn(B_REC, 1); for (int i = 0; i < 3; i++) tap(W[S.want[i]]); OK(S.got == 3 && !S.wrong); for (int i = 0; i < 9; i++) { tap(W[S.want[0]]); tap(W[S.want[3]]); } OK(S.phase == PH_CRASH && S.wrong == 9); shot("left");
    ui_draw(ms); uint32_t d0 = ms;
    tap(W[S.want[1]]); OK(S.phase == PH_DEAD); { int i = 0; while (!syn_talking() && i++ < 400) run(1); OK(i > 40 && i < 200); peak = 0; while (syn_talking() && i++ < 900) run(1); OK(i > 400 && i < 700 && !S.boot && peak > 0.3f && peak < 0.9f && !ui_quiet()); }   /* the message is read out */
    run(20); peak = 0; run(300); OK(peak > 0.1f && peak < 0.6f); run(86 * 4); peak = 0; run(86 * 60); OK(peak < 0.001f); OK(S.phase == PH_DEAD); tap(3);   /* an alarm, not loud, and then quiet */ ui_turn(K_1, 1); { static const int T[6] = {600, 1400, 1700, 2900, 4200, 5500}; uint32_t m0 = d0 + 7000 * ((ms - d0) / 7000 + 1); for (int i = 0; i < 6; i++) { char f[8] = "dead0"; f[4] += i; ms = m0 + T[i]; shot(f); } } OK(S.phase == PH_DEAD);
    ui_btn(B_PLAY, 1); OK(S.phase == PH_DEAD); eng_play(0); OK(S.phase == PH_PLAY && !S.on); eng_crash(); OK(S.wrong == 0);
    for (int i = 0; i < 9; i++) tap(W[S.want[1]]);
    for (int i = 0; i < 4; i++) tap(W[S.want[i]]);
    OK(S.phase == PH_BOOT); eng_play(0);
    /* a save with the old words: they change, its tune and somebody's own words don't */
    { pop_t k0 = P[0], k1 = P[1]; strcpy(P[0].w[0], "FREE CAKE"); strcpy(P[0].w[1], "CLICK"); strcpy(P[0].w[2], "NOW!!"); P[0].p[5] = 4;
      strcpy(P[1].w[0], "YOU WON!"); strcpy(P[1].w[1], "A MILLION"); strcpy(P[1].w[2], "HATS"); ui_loaded();
      OK(!memcmp(P[0].w, FACTORY[0].w, sizeof P[0].w) && P[0].p[5] == 4); OK(!strcmp(P[1].w[0], "YOU WON!") && !strcmp(P[1].w[2], "HATS")); P[0] = k0; P[1] = k1; }
    /* switched on: the cat, then the desktop, stopped and just as it was; anything pressed skips it, and does no more than that */
    eng_boot(44100, 7); ui_boot(); { state_t s0 = S; int i = 0; eng_start(); peak = 0; while (S.phase == PH_BOOT && i < 86 * 20) { run(1); i++; if (i == 60 || i == 110 || i == 200) { char f[8] = "cold0"; f[4] += i / 90; shot(f); } } OK(i > 250 && i < 450 && peak > 0.25f && peak < 0.95f);
      OK(S.phase == PH_PLAY && !S.on && !S.cold && S.nopen == s0.nopen && !memcmp(S.open, s0.open, sizeof S.open)); OK(S.bot);
      run(20); { int i = 0; peak = 0; while (S.bot && i++ < 600) { run(1); if (i == 15 || i == 90 || i == 200) { char f[5] = "bot0"; f[3] += i / 80; shot(f); } } OK(i > 300 && i < 380 && peak > 0.25f && peak < 0.95f && !syn_talking()); }   /* FM-Bot says hello, and goes */
      run(200); peak = 0; run(200); OK(peak < 0.001f);
      for (int k = 0; k < 3; k++) { eng_start(); while (S.phase == PH_BOOT) run(1); run(90); OK(S.bot && syn_talking()); if (!k) ui_btn(B_PLAY, 1); else if (k == 1) ui_turn(K_SELECT, 1); else tap(W[1]); OK(!S.bot && !syn_talking() && (k || S.on)); }   /* he is never in the way */
      eng_boot(44100, 7); ui_boot(); s0 = S;
      for (int b = 0; b < B_COUNT; b++) { eng_start(); ui_turn(K_1, 1); OK(S.cold); ui_btn(b, 1); ui_btn(b, 0); OK(!S.cold && S.phase == PH_PLAY && !S.on && !S.editing && !ui_save && S.nopen == s0.nopen); }
      eng_start(); tap(W[1]); OK(!S.cold && S.nopen == s0.nopen); eng_start(); while (S.phase == PH_BOOT) run(1); ui_btn(B_PLAY, 1); OK(S.on && S.phase == PH_PLAY); eng_boot(44100, 7); ui_boot(); }
    /* the countdown: four bars, then the crash */
    eng_boot(44100, 7); ui_boot(); eng_play(1); S.pushy = 0; for (int i = 0; i < 12; i++) eng_set(i, 1); S.limit = 10; { int was = 9, seen = 0; for (int i = 0; i < 86 * 12 && S.phase == PH_PLAY; i++) { run(1); if (S.danger != was && S.danger) { OK(was == 9 || was == 0 || S.danger == was - 1); was = S.danger; seen++; } if (S.step == 13 && S.danger) { char f[8] = "count0"; f[5] += S.danger; shot(f); } } OK(seen == 4 && S.phase == PH_CRASH); } eng_play(0); eng_boot(44100, 7); ui_boot();
    /* three buttons held in their order, and only so */
    { static const int B[6][3] = {{B_HOME, B_FX, B_GLO}, {B_FX, B_GLO, B_HOME}, {B_GLO, B_HOME, B_FX}, {B_FX, B_HOME, B_SEQ}, {B_FX, B_FX, B_GLO}, {B_HOME, B_GLO, B_FX}};
      eng_crash(); while (S.phase == PH_CRASH) tap(W[S.want[3]]);
      for (int i = 0; i < 6; i++) { for (int k = 0; k < 3; k++) ui_btn(B[i][k], 1); OK(!S.egg); for (int k = 0; k < 3; k++) ui_btn(B[i][k], 0); }
      ui_btn(B_FX, 1); ui_btn(B_FX, 0); ui_btn(B_HOME, 1); ui_btn(B_GLO, 1); OK(!S.egg); ui_btn(B_HOME, 0); ui_btn(B_GLO, 0);
      ui_btn(B_FX, 1); ui_btn(B_HOME, 1); ui_btn(B_GLO, 1); OK(S.egg); ui_btn(B_GLO, 0); ui_btn(B_HOME, 0); ui_btn(B_FX, 0); OK(S.egg);
      static const int T[6] = {1500, 2600, 3350, 4000, 5000, 6900}; peak = 0; for (int i = 0; i < 6; i++) { while (S.egg < T[i]) run(1); char f[8] = "egg0"; f[3] += i; shot(f); } OK(peak > 0.2f);
      while (S.egg) run(1);
      { uint32_t n = 0; ui_btn(B_FX, 1); ui_btn(B_HOME, 1); ui_btn(B_GLO, 1); OK(S.egg); while (S.egg && n < 441000) { static float l[64], r[64]; eng_run(l, r, 64); n += 64; } OK(n > 4900 * 44.1 && n < 5100 * 44.1); }
      ui_btn(B_GLO, 0); ui_btn(B_HOME, 0); ui_btn(B_FX, 0); int i = 0; while (S.egg && i++ < 900) run(1); OK(!S.egg && S.phase == PH_DEAD);
      ui_turn(K_PRESETS, 1); OK(!S.egg); ui_mouse = 1; ui_turn(K_1, 1); ui_turn(K_SELECT, 1); OK(!S.egg); ui_turn(K_PRESETS, -1); OK(S.egg); ui_mouse = 0;   /* with a mouse only */ eng_play(1); OK(S.phase == PH_PLAY && !S.egg); ui_btn(B_FX, 1); ui_btn(B_HOME, 1); ui_btn(B_GLO, 1); OK(!S.egg); eng_play(0); eng_set(0, 1); }
    /* two right, then from the first again: that is a fresh start, not a wrong key */
    eng_crash(); tap(W[S.want[0]]); tap(W[S.want[1]]); for (int i = 0; i < 4; i++) tap(W[S.want[i]]);
    OK(S.phase == PH_BOOT && S.wrong == 0); eng_play(0);
    /* the saved record: ours comes back whole; blank, another's or one bit wrong is never loaded */
    { static uint8_t b[SV_SIZE], z[SV_SIZE]; memset(z, 0xFF, sizeof z); OK(sv_what(z) == SV_BLANK && !sv_load(z));
      eng_boot(44100, 7); strcpy(P[3].w[0], "MINE"); P[3].v = 13; S.bpm = 99; sv_pack(b); OK(sv_what(b) == SV_OURS);
      eng_boot(44100, 7); OK(strcmp(P[3].w[0], "MINE")); OK(sv_load(b) && !strcmp(P[3].w[0], "MINE") && P[3].v == 13 && S.bpm == 99);
      eng_boot(44100, 7); for (unsigned i = 0; i < SV_SIZE * 8; i += 7) { b[i / 8] ^= 1 << i % 8; OK(sv_what(b) == SV_OTHER && !sv_load(b)); b[i / 8] ^= 1 << i % 8; } OK(!memcmp(P, FACTORY, sizeof P)); }
    /* SAVE waits for a stop; the question takes SAVE for yes, and any key for no */
    ui_boot(); eng_play(1); ui_btn(B_SAVE, 1); OK(ui_save == 1); ui_save = 0; eng_play(0); ui_saved(SAVED_ASK); shot("ask"); tap(0); OK(!ui_save && eng_is_open(0)); ui_saved(SAVED_ASK); ui_btn(B_HOME, 1); OK(!ui_save && S.nopen); ui_saved(SAVED_ASK); ui_btn(B_SAVE, 1); OK(ui_save == 2); ui_save = 0;
    /* polite: nothing opens */
    eng_boot(44100, 7); ui_boot(); ui_turn(K_1, -20); eng_play(1); run(86 * 20); OK(S.nopen == 3); ui_btn(B_HOME, 1); run(200); OK(S.nopen == 0); shot("empty");
    /* edit: add, take away, hold and change, undo */
    eng_boot(44100, 7); ui_boot(); tap(W[4]); OK(S.edit == 4 && eng_is_open(4)); ui_btn(B_EDIT, 1); OK(S.editing); shot("edit");
    OK(P[4].p[1] == REST); tap(W[1]); OK(P[4].p[1] < NNOTE); tap(W[1]); OK(P[4].p[1] == REST);
    ui_key(W[2], 1); OK(P[4].p[2] == 5); ui_turn(K_2, 2); ui_key(W[2], 0); OK(P[4].p[2] == 7); ui_btn(B_FX, 1); OK(P[4].p[2] == 5);
    ui_btn(B_LFO, 1); for (int i = 0; i < 16; i++) OK(P[4].p[i] == REST); ui_btn(B_FX, 1); OK(P[4].p[0] == 0);
    ui_turn(K_3, 1); ui_turn(K_3, 1); OK(P[4].o == 2); ui_btn(B_FX, 1); OK(P[4].o == 0);
    ui_turn(K_ALGO, 1); shot("shape"); ui_turn(K_ALGO, 1); ui_turn(K_3, 1); OK(!strcmp(P[4].w[0], "DRITICAL")); ui_turn(K_2, 8); ui_turn(K_3, 3); OK(!strcmp(P[4].w[0], "DRITICALC")); shot("words"); ui_btn(B_SEL, 1); OK(!memcmp(&P[4], &FACTORY[4], 51));
    ui_btn(B_PLAY, 1); for (int i = 0; i < 86 * 60; i++) { run(1); OK(S.phase == PH_PLAY); } ui_btn(B_EDIT, 1); OK(!S.editing);
    /* every sound at every extreme */
    for (int v = 0; v < 16; v++) for (int o = -2; o <= 2; o += 2) for (int n = 0; n <= 10; n += 5) for (int b = -12; b <= 12; b += 12) { P[0].v = v; P[0].o = o; P[0].n = n; P[0].b = b; P[0].l = 10; eng_hear(0, 9); eng_hear(0, 0); run(12); }
    P[0] = FACTORY[0];
    /* each sound is heard */
    for (int v = 0; v < 16; v++) { syn_boot(44100); sum = ns = 0; peak = 0; P[0].v = v; eng_play(0); eng_hear(0, 3); run(40); printf("%-15s peak %.2f\n", VOICE[v], peak); OK(peak > 0.02f); }
    P[0] = FACTORY[0];
    /* random hands */
    srand(3); eng_boot(48000, 99); ui_boot();
    for (long i = 0; i < 400000; i++) {
        int r = rand() % 100; if (r < 45) ui_key(rand() % 27, rand() & 1); else if (r < 60) ui_btn(rand() % B_COUNT, 1); else if (r < 90) ui_turn(rand() % K_COUNT, rand() % 41 - 20); else run(1 + rand() % 3);
        if (i % 50 == 0) { ui_draw(ms); sane(); }
    }
    printf("all good\n"); return 0;
}
