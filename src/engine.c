/* SPDX-License-Identifier: GPL-3.0-only
 * What opens, what plays and when it crashes. */
#include "pop.h"
#define _ REST
pop_t P[NPOP];
state_t S;
enum { C_NAVY = 16, C_RED, C_GREEN, C_BROWN };
const uint8_t COLOUR[NPOP] = {C_NAVY, C_NAVY, C_NAVY, C_RED, C_RED, C_BROWN, C_GREEN, C_GREEN, C_GREEN, C_GREEN, C_BROWN, C_BROWN, C_BROWN, C_BROWN, C_GREEN, C_RED};
const char *const VOICE[NPOP] = {"THUMPING KICK", "TICKY HI-HAT", "CLAP", "ROLLING BASS", "JUMPY BASS", "MEOW", "DREAMY CHORD", "FAST SPARKLES",
    "MAIN TUNE", "LITTLE BELL", "STUCK BEEP", "SAD DROOP", "LASER ZAP", "FROG CROAKS", "QUESTION", "MONSTER WOBBLE"};
/* hexadecimal, as a real one is: 0 to 9 and A to F only. Read them as words */
const char *const ERROR_[NERROR] = {"0XDEADBEEF", "0XBADF00D", "0XC0FFEE", "0XFEEDCA7", "0XFA7CA7", "0XBADD06", "0X0DDBA11", "0XB16FACE"};
/* and the key codes, just as they were written */
const char *const CODE[NCODE][2] = {{"WOOF-5R4R-QUIP-7203", ""}, {"898h990y9-b7{8}B-", "8^vr"}, {"0x00f5x0001", ""}};
#define POP(i, t, a, b, ...) {{t, a, b}, {__VA_ARGS__}, i, 0, 7, 5, 0}
const pop_t FACTORY[NPOP] = {
    POP(0, "WARNING!", "YOUR PC", "IS DOOMED", 0,_,_,_, 0,_,_,_, 0,_,_,_, 0,_,_,_),
    POP(1, "ALERT!", "9 VIRUSES", "FOUND", _,_,0,_, _,_,0,_, _,_,0,_, _,_,0,0),
    POP(2, "DANGER", "DO NOT", "TOUCH IT", _,_,_,_, 0,_,_,_, _,_,_,_, 0,_,_,0),
    POP(3, "SYSTEM", "ERROR", "0X0F5", 0,_,_,0, _,_,2,_, 0,_,_,0, _,3,_,2),
    POP(4, "CRITICAL", "PC IS", "TOO HOT", 0,_,5,_, 0,_,5,_, 3,_,7,_, 2,_,5,_),
    POP(5, "INFECTED", "VIRUS IN", "YOUR PC", 0,_,_,_, _,_,_,_, 3,_,_,_, _,_,_,_),
    POP(6, "FAILURE", "PC STOPS", "SOON", 0,_,_,_, _,_,_,_, 2,_,_,_, _,_,_,_),
    POP(7, "LAST", "WARNING", "10 SECS", 0,2,5,7, 5,2,0,2, 5,7,9,0, 5,7,2,5),
    POP(8, "INTRUDER", "IN YOUR", "PC", 5,_,_,7, _,_,9,_, 7,_,_,5, _,3,_,_),
    POP(9, "TOO LATE", "IT HAS", "STARTED", 9,_,_,_, _,_,7,_, _,_,_,_, 5,_,_,_),
    POP(10, "SCANNING", "99%", "INFECTED", 0,_,0,_, 0,_,0,_, 0,_,0,_, 0,0,0,0),
    POP(11, "LOW POWER", "PC WILL", "SHUT DOWN", _,_,_,_, _,_,_,_, 7,_,_,_, _,_,_,_),
    POP(12, "VIRUS!", "IT IS", "SPREADING", 0,_,_,_, _,_,0,_, _,_,0,_, _,_,_,_),
    POP(13, "MELTDOWN", "CHIPS ARE", "MELTING", _,_,0,_, _,0,_,_, _,_,0,_, 0,0,_,_),
    POP(14, "COUNTDOWN", "3... 2...", "1...", 0,_,2,_, 4,_,7,_, _,_,_,_, _,_,_,_),
    POP(15, "DESTROYED", "YOUR PC", "IS NEXT", 0,_,_,_, _,_,_,_, 0,_,_,_, 0,_,_,_),
};
#undef _
/* the words they used to come with: a save that still has them gets the new ones. Somebody's own words stay, and so do all tunes */
static const char OLDW[NPOP][3][LETTERS + 1] = {
    {"FREE CAKE", "CLICK", "NOW!!"}, {"YOU WON!", "A MILLION", "SPOONS"}, {"OH NO", "WE LOST", "THE CAT"}, {"UPDATE", "NOW OR", "NOW?"},
    {"BIG SALE", "USED", "SOCKS"}, {"1 NEW CAT", "IT SAYS", "MEOW"}, {"SLOW PC?", "FEED IT", "CHEESE"}, {"HOT DEAL", "3 FOR", "THE MOON"},
    {"BORED?", "LICK A", "WALL"}, {"ACCEPT?", "YES", "ALSO YES"}, {"LOADING", "99%", "99%"}, {"LOW POWER", "PLUG IN", "A POTATO"},
    {"VIRUS??", "SURELY", "NOT"}, {"WEATHER", "RAINING", "FROGS"}, {"QUIZ", "ARE YOU", "A CHAIR?"}, {"DO NOT", "OPEN", "THIS"}};
void eng_words(void)
{
    int i, j, k;
    for (i = 0; i < NPOP; i++) {
        int same = 1;
        for (j = 0; j < 3; j++) for (k = 0; k <= LETTERS; k++) { if (P[i].w[j][k] != OLDW[i][j][k]) same = 0; if (!OLDW[i][j][k]) break; }
        if (same) for (j = 0; j < 3; j++) for (k = 0; k <= LETTERS; k++) P[i].w[j][k] = FACTORY[i].w[j][k];
    }
}
static float SRe = 44100.f, left_; static uint32_t rnd = 1; static uint8_t pos;

static void crash_(void);
uint32_t eng_random(uint32_t below) { rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5; return (rnd >> 8) % below; }
int eng_is_open(int i) { int k; for (k = 0; k < S.nopen; k++) if (S.open[k] == i) return 1; return 0; }
void eng_set(int i, int open)
{
    int k, n = 0;
    if (open) { if (!eng_is_open(i)) S.open[S.nopen++] = (uint8_t)i; }
    else { for (k = 0; k < S.nopen; k++) if (S.open[k] != i) S.open[n++] = S.open[k]; S.nopen = (uint8_t)n; }
    if (S.nopen < S.limit) S.danger = 0;
}
void eng_hear(int i, int note) { if (note < NNOTE) syn_note(&P[i], note, 0); }
void eng_boot(float rate, uint32_t seed)
{
    int i; SRe = rate; rnd = seed | 1u; syn_boot(rate);
    for (i = 0; i < NPOP; i++) P[i] = FACTORY[i];
    S = (state_t){.bpm = 124, .pushy = 6, .limit = 9, .silly = 5}; S.open[0] = 0; S.open[1] = 3; S.open[2] = 8; S.nopen = 3;
    pos = 0; left_ = 0;
}
void eng_play(int on) { S.on = on != 0; pos = 0; left_ = 0; S.started = 0; S.step = 0; S.phase = PH_PLAY; S.danger = 0; S.egg = 0; S.cold = 0; S.bot = 0; syn_hush(); }
void eng_start(void) { eng_play(1); S.phase = PH_BOOT; S.wait = 3; S.boot = 0; S.cold = 1; }
void eng_crash(void) { if (S.phase != PH_PLAY || S.editing) return; if (!S.on) { S.on = 1; left_ = 0; } crash_(); pos = 1; S.started = 1; left_ += 15.f / (float)S.bpm * SRe; }

static void crash_(void)                                        /* never the same codes twice running; four different keys */
{
    int i, k;
    S.code = (uint8_t)((S.code + 1 + eng_random(NCODE - 1)) % NCODE); S.got = 0;
    for (i = 0; i < 4; i++) do { S.want[i] = (uint8_t)eng_random(16); for (k = 0; k < i && S.want[k] != S.want[i]; k++) {} } while (k < i);
    S.error = (uint8_t)((S.error + 1 + eng_random(NERROR - 1)) % NERROR);
    syn_boom(); S.phase = PH_CRASH; S.egg = 0; S.boot = 0; S.wrong = 0; S.danger = 0;
}
int eng_unlock(int key)
{
    static const float UP[4] = {392.f, 493.9f, 587.3f, 784.f};
    if (S.phase != PH_CRASH) return 0;
    if (key != S.want[S.got] && key == S.want[0]) { S.got = 1; syn_chime(UP[0]); }   /* starting again from the first is right, not wrong */
    else if (key != S.want[S.got]) { S.got = 0; S.wrong++; syn_blip(70, 0.35f, 0.25f); syn_blip(74, 0.35f, 0.25f); }
    else { syn_chime(UP[S.got]); S.got++; }
    if (S.got < 4) { if (S.wrong >= TRIES) { S.phase = PH_DEAD; S.boot = 0; S.wait = 3; pos = 0; } return S.got != 0; }
    S.phase = PH_BOOT; S.wait = 3; S.boot = 0; pos = 0;         /* two bars of starting up, then there is the cake */
    return 2;
}
static void bar(void)                                           /* at each bar's first step: does another one open? */
{
    if (S.danger) { if (--S.danger == 0) { crash_(); return; } }
    if (S.nopen < NPOP && eng_random(10) < S.pushy) {
        int k = (int)eng_random((uint32_t)(NPOP - S.nopen)), i;
        for (i = 0; i < NPOP; i++) if (!eng_is_open(i) && k-- == 0) { eng_set(i, 1); S.fresh = 1; break; }
    }
}
static void tick(void)
{
    int step = pos, k; float wild; pos = (uint8_t)((pos + 1) & 15);
    if (S.phase == PH_DEAD && (S.wait > 0 || syn_talking())) {  /* the boom fades for two beats, the voice reads the message, and then the alarm */
        if ((step & 3) == 0 && S.wait > 0 && --S.wait == 0) syn_read();
        return;
    }
    if (S.phase == PH_DEAD) { if ((step & 3) == 0 && S.boot < 10 && !S.egg) { if (S.boot != 8) syn_alarm(S.boot < 8 ? S.boot : 8); S.boot++; } return; }   /* (a beat's rest before the cat) */
    if (S.phase != PH_PLAY) {
        if (S.phase == PH_CRASH) { if ((step & 3) == 0) { syn_blip(110, 0.04f, 0.05f); S.boot++; } return; }   /* locked until the four keys are pressed, or PLAY stops it */
        if (step == 0) S.wait--;
        if (S.wait <= 0 && S.cold) { eng_play(0); S.bot = 1; return; }
        if (S.wait <= 0) { S.phase = PH_PLAY; S.nopen = 1; S.open[0] = 0; S.started = 0; S.fresh = 2; }
        else if (S.cold) {                                      /* one, two, and the big one */
            if (S.boot == HELLO1) syn_chime(392.f); else if (S.boot == HELLO2) syn_chime(523.25f);
            else if (S.boot == HELLO3) { syn_chime(523.25f); syn_chime(659.26f); syn_chime(783.99f); syn_chime(1046.5f); }
            S.boot++; return;
        }
        else { if ((step & 3) == 0) syn_cake((S.boot >> 2) + 1); S.boot++; return; }
    }
    if (S.editing) {                                            /* nothing opens or crashes while one is being edited */
        S.step = (uint8_t)step; S.danger = 0; S.started = 0;
        if (S.solo) eng_hear(S.edit, P[S.edit].p[step]); else for (k = 0; k < S.nopen; k++) eng_hear(S.open[k], P[S.open[k]].p[step]);
        return;
    }
    if (step == 0 && S.started) { bar(); if (S.phase != PH_PLAY) return; }
    S.started = 1; S.step = (uint8_t)step;
    if (S.nopen >= S.limit) {                                   /* the countdown, a beep a number, each one higher */
        const int fresh = !S.danger; if (fresh) S.danger = 4;
        if (fresh || step == 0) syn_blip(440.f + 110.f * (float)(4 - S.danger), 0.16f, 0.16f);
    } else S.danger = 0;
    wild = S.danger ? (float)(5 - S.danger) * 0.024f * (float)S.silly : 0;
    for (k = 0; k < S.nopen; k++) { int c = P[S.open[k]].p[step]; if (c < NNOTE) syn_note(&P[S.open[k]], c, wild); }
    if (S.danger == 1 && step >= 8) syn_blip(300.f + (float)step * 60.f, 0.06f, 0.12f);
}
static float egg_;                                              /* parts of a ms */
void eng_egg(void) { if (S.phase == PH_DEAD && !S.egg) { S.egg = 1; S.boot = 10; S.wait = 0; syn_hush(); egg_ = 0; } }
static void egg_run(uint32_t n)                                 /* its sounds, by the clock its picture uses */
{
    uint32_t was = S.egg, now, i;
    egg_ += (float)n * 1000.f / SRe * (was < 3700 ? 1.75f : was < 4700 ? 2.f : 1.f); i = (uint32_t)egg_; egg_ -= (float)i; now = was + i;
    for (i = 0; i < 20; i++) if (was < 400 + i * 100 && now >= 400 + i * 100) syn_egg((int)i);
    if (was < 3700 && now >= 3700) syn_egg(20);
    if (was < 4900 && now >= 4900) syn_egg(21);
    S.egg = now >= EGG_MS ? 0 : (uint16_t)now;
}
void eng_run(float *l, float *r, uint32_t n)
{
    uint32_t at = 0, i;
    if (S.egg) egg_run(n);
    if (S.bot) {                                                /* up he comes, says it, and goes */
        const uint32_t was = S.bot, now = was + (n * 1000u + (uint32_t)SRe / 2u) / (uint32_t)SRe;
        if (was < 600 && now >= 600) syn_hi();
        S.bot = now >= BOT_MS ? 0 : (uint16_t)now;
    }
    while (at < n) {
        uint32_t m = n - at;
        if (S.on) { while (left_ < 1.f) { tick(); left_ += 15.f / (float)S.bpm * SRe; } if ((float)m > left_) m = (uint32_t)left_; left_ -= (float)m; }
        syn_run(l + at, m); at += m;
    }
    for (i = 0; i < n; i++) r[i] = l[i];
}
