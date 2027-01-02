/* SPDX-License-Identifier: GPL-3.0-only
 * The FM-1's panel and its screen. */
#include "pop.h"
#include "font.h"
uint8_t fb[PIX * PIX] POP_POOL, led_key[27], led_btn[B_COUNT], ui_cpu;
const char *ui_build = "BROWSER";
uint8_t ui_save, ui_mouse;
const uint32_t PAL[32] = {0x000000, 0x2b1f5c, 0x5a2a7a, 0xa83a78, 0xe2605c, 0xf79a4b, 0xffc95e, 0xfff0b0, 0x1c5a86, 0x164870, 0x3f86b4, 0x3a1f4d, 0x7a3560,
    0x1f4a3c, 0xd9b8d0, 0xff5a2a, 0x2c2350, 0xc22f25, 0x14705d, 0x8a4b00, 0xffcf33, 0xf6f0df, 0xffffff, 0xcfc6e6, 0xc9bfdf, 0xdfd8ea, 0x1238c8, 0x7a1420, 0xa5262a, 0xb3261e, 0xa996ea, 0};
enum { SEA = 8, SEA2, WAVE, VOLC, VOLC2, LAND, SMOKE, LAVA, NAVY, YELLOW = 20, PAPER, WHITE, DOTS, GRID, GRID2, BLUE, SKYRED, SKYRED2, FOOTRED };
enum { PG_TUNE, PG_SHAPE, PG_WORDS, PG_COUNT };

/* ---- what the screen remembers ---- */
static uint8_t page, at, note, line, place, held, touched, perf;  /* held: the step key that is down, + 1 */
static uint8_t asking;                                          /* the question about another firmware's saves is up */
static char say[24]; static uint32_t say_ms, now_;              /* the foot's words, until say_ms */
static struct { pop_t p; uint8_t i; } undo_[48] POP_POOL; static int nundo; static int last_edit;
static const uint8_t WHITEK[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26}, BLACKK[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
static const char *const NAME[NNOTE] = {"A", "C", "D", "E", "G", "A+", "C+", "D+", "E+", "G+"};

/* ---- words ---- */
static int len_(const char *s) { int n = 0; while (s[n]) n++; return n; }
static char *cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; return d; }
static char *num(char *d, int v) { char b[8]; int n = 0; while (*d) d++; if (v < 0) { *d++ = '-'; v = -v; } do b[n++] = (char)('0' + v % 10); while ((v /= 10)); while (n) *d++ = b[--n]; *d = 0; return d; }
static void tell(const char *a, const char *b) { say[0] = 0; cat(cat(say, a), b); say_ms = now_ + 1400; }
static void tell_n(const char *a, int v) { say[0] = 0; cat(say, a); num(say, v); say_ms = now_ + 1400; }
static int glyph(char c) { int i; for (i = 0; CHARS[i]; i++) if (CHARS[i] == c) return i; for (i = 0; MORE[i]; i++) if (MORE[i] == c) return (int)sizeof(CHARS) - 1 + i; return 0; }

/* ---- dots ---- */
static void rect(int x, int y, int w, int h, int c)
{
    int i, j, a = 2 * (x < 0 ? 0 : x), b = 2 * (x + w > SCR ? SCR : x + w), e = 2 * (y + h > SCR ? SCR : y + h);
    for (j = 2 * (y < 0 ? 0 : y); j < e; j++) for (i = a; i < b; i++) fb[j * PIX + i] = (uint8_t)c;
}
static int clip_ = PIX;                                         /* letters stop here */
static int wide(const char *s) { int w = 0; for (; *s; s++) w += FONT[glyph(*s)].w; return w; }
static void dots(int x, int y, const uint32_t *r, int rows, int c)
{
    int i, j; for (j = 0; j < rows; j++) { uint32_t b = r[j]; if (y + j < 0 || y + j >= PIX) continue; for (i = x; b; i++, b <<= 1) if (b >> 31 && i >= 0 && i < clip_) fb[(y + j) * PIX + i] = (uint8_t)c; }
}
static void type(int x, int y, const char *s, int c) { for (; *s; s++) { const int g = glyph(*s); dots(x, y, FONT[g].r, ROWS, c); x += FONT[g].w; } }   /* in pixels */
static int cal_(char c) { int i; for (i = 0; CALS[i]; i++) if (CALS[i] == c) return i; return 0; }
static int big(char c) { int i; for (i = 0; BIGS[i]; i++) if (BIGS[i] == c) return i; return 0; }
static void big_(int x, int y, const char *s, int c)            /* round x, in dots */
{
    const char *p; int w = 0; for (p = s; *p; p++) w += BIGFONT[big(*p)].w;
    for (x = 2 * x - w / 2; *s; s++) { dots(x, 2 * y, BIGFONT[big(*s)].r, BIGROWS, c); x += BIGFONT[big(*s)].w; }
}
static int thin_(int x, int y, const char *s, int c)            /* big and not bold, from x, in pixels: where it ends */
{
    for (; *s; s++) { int i = 0; while (THINS[i] && THINS[i] != *s) i++; dots(x, 2 * y, THINFONT[i].r, BIGROWS, c); x += THINFONT[i].w; }
    return x;
}
static void text(int x, int y, const char *s, int c) { type(2 * x, 2 * y, s, c); }
static void mid(int x, int y, const char *s, int c) { type(2 * x - wide(s) / 2, 2 * y, s, c); }
static void right(int x, int y, const char *s, int c) { type(2 * x - wide(s), 2 * y, s, c); }

/* ---- the desktop ---- */
static void icon(int x, int y, const uint16_t *rows, const char *name)
{
    int j, i; for (j = 0; j < 10; j++) for (i = 0; i < 14; i++) if (rows[j] >> (13 - i) & 1) rect(x + i, y + j, 1, 1, WHITE);
    x += 7; for (j = -1; j < 2; j++) for (i = -1; i < 2; i++) type(2 * x - wide(name) / 2 + i, 2 * y + 23 + j, name, 1);
    type(2 * x - wide(name) / 2, 2 * y + 23, name, WHITE);
}
static const uint16_t CATS[10] = {0x0810, 0x0c30, 0x0ff0, 0x0bd0, 0x0ff0, 0x0e70, 0x0fc4, 0x0ff2, 0x0ff2, 0x0ffc};
static void wallpaper(void)
{
    static const uint8_t TOP[7] = {0, 17, 32, 45, 57, 68, 75};
    static const uint16_t BIN[10] = {0x01e0, 0x0ffc, 0x0000, 0x07f8, 0x0528, 0x0528, 0x0528, 0x0528, 0x0528, 0x03f0};
    static const uint16_t MATHS[10] = {0x0000, 0x1f00, 0x20fe, 0x2001, 0x2001, 0x2001, 0x2001, 0x2001, 0x2001, 0x1ffe};
    static const uint8_t WAVES[7][3] = {{6, 81, 7}, {59, 79, 9}, {48, 85, 11}, {4, 91, 12}, {65, 96, 14}, {30, 100, 10}, {105, 102, 9}};
    static const uint8_t GLINT[7][3] = {{86, 77, 20}, {89, 80, 15}, {83, 83, 11}, {98, 83, 12}, {91, 86, 11}, {87, 90, 7}, {98, 93, 9}};
    int i, j, n = S.nopen * 6 / (S.limit ? S.limit : 1) + (S.nopen != 0), k = S.on ? S.step >> 2 : 0;
    for (i = 0; i < 6; i++) {
        int c = 1 + i, p = i; if (S.danger && i < 2) c = SKYRED + i; if (S.danger && i > 0 && i < 3) p = SKYRED + i - 1;
        rect(0, TOP[i], SCR, TOP[i + 1] - TOP[i], c);
        if (i) for (j = 0; j < SCR; j++) rect(j, TOP[i] + (j & 1), 1, 1, p);   /* the edge between two skies, dithered */
    }
    for (j = -11; j < 2; j++) { int w = 0; while ((w + 1) * (w + 1) + j * j <= 121) w++; rect(96 - w, 73 + j, 2 * w, 1, 7); }
    rect(0, 75, SCR, 13, SEA); rect(0, 88, SCR, 32, SEA2);
    for (i = 0; i < 7; i++) { rect(GLINT[i][0], GLINT[i][1], GLINT[i][2], 1, 6); rect(WAVES[i][0], WAVES[i][1], WAVES[i][2], 1, WAVE); }
    for (j = 0; j < 30; j++) { int w = 4 + (22 * j * (j * 13 + 210)) / 18000; rect(38 - w, 46 + j, 2 * w, 1, VOLC); rect(38 + w - w * 2 / 5, 46 + j, w * 2 / 5, 1, VOLC2); }
    rect(8, 74, 61, 2, LAND); rect(11, 72, 10, 2, LAND); rect(52, 72, 12, 2, LAND);
    if (n > 7) n = 7;
    for (i = 0; i < n; i++) { int w = 4 + i * 2, x = 38 - w / 2 + i * 2 + ((i + k) & 1), y = 42 - i * 4 - (k & 1); rect(x + 1, y, w - 2, 4, SMOKE); rect(x, y + 1, w, 2, SMOKE); }
    if (S.danger) { rect(34, 45, 8, 3, LAVA); rect(36, 48, 2, 7, LAVA); rect(40, 48, 2, 13, LAVA); rect(32, 52, 2, 9, LAVA); for (i = 0; i < 5; i++) rect(27 + i * 5, 32 + (i * 7 + S.step * 3) % 12, 2, 3, YELLOW); }
    icon(76, 14, CATS, "CATS"); icon(102, 14, BIN, "BIN"); rect(97, 88, 12, 7, YELLOW); icon(96, 87, MATHS, "MATHS");
}
static void window(int i)
{
    static const uint8_t PLACE[NPOP][2] = {{2, 12}, {49, 14}, {26, 27}, {50, 42}, {3, 46}, {1, 29}, {50, 70}, {28, 40}, {8, 70}, {49, 33}, {16, 54}, {48, 62}, {6, 20}, {40, 22}, {32, 69}, {27, 48}};
    const pop_t *p = &P[i]; int x = PLACE[i][0], y = PLACE[i][1], c = COLOUR[i], s, hit = S.on && p->p[S.step] < NNOTE; char b[8] = "";
    for (s = 0; s < 36; s++) { rect(x + 69, y + 2 + s, 1, 1, NAVY); } rect(x + 2, y + 36, 68, 2, NAVY); rect(x + 69, y + 2, 2, 35, NAVY);
    rect(x, y, 69, 36, NAVY); rect(x + 1, y + 1, 67, 34, hit ? WHITE : PAPER); rect(x + 1, y + 1, 67, 9, c);
    rect(x + 57, y + 1, 11, 9, YELLOW); num(b, i + 1);
    mid(x + 62, y + 1, b, NAVY);
    clip_ = 2 * (x + 57); text(x + 2, y + 1, p->w[0], WHITE); clip_ = 2 * (x + 68); mid(x + 34, y + 11, p->w[1], NAVY); mid(x + 34, y + 20, p->w[2], c); clip_ = PIX;
    for (s = 0; s < STEPS; s++) { if (S.on && s == S.step) rect(x + 2 + s * 4, y + 30, 4, 4, NAVY); rect(x + 3 + s * 4, y + 31, 2, 2, p->p[s] < NNOTE ? c : DOTS); }
}
static void foot(const char *s, int bg, int ink) { rect(0, 110, SCR, 10, bg); mid(60, 111, s, ink); }
static void desk(void)
{
    char b[20] = ""; int i;
    wallpaper(); num(b, S.nopen); cat(b, " OPEN"); right(118, 2, b, WHITE);
    text(2, 2, S.danger ? "OH NO" : S.nopen * 5 > S.limit * 3 ? "UH-OH" : S.nopen ? "FINE" : "EMPTY", WHITE);
    for (i = 0; i < S.nopen; i++) window(S.open[i]);
    if (S.danger) for (i = 0; i < (5 - S.danger) * 3; i++) { int x = (i * 33 + 10) % 116, y = 14 + (i * 20 + S.step * 5) % 90; rect(x, y, 4, 4, YELLOW); rect(x + 1, y + 1, 2, 2, LAVA); }
    if (S.danger) {                                             /* 4...3...2...1... and then PANIC!: a number a bar, a dot a beat */
        static const char COUNT[] = "4...3...2...1..."; int x, n = (5 - S.danger) * 4;
        for (i = 0; i < n; i++) b[i] = COUNT[i];
        b[n] = 0; x = 120 - thin_(0, -40, b, WHITE) / 2; b[n - 3 + (S.step >> 2)] = 0;   /* in the middle: room for this number's dots */
        rect(0, 100, SCR, 20, FOOTRED); thin_(x, 102, b, WHITE);
        if ((int32_t)(say_ms - now_) > 0) { rect(0, 90, SCR, 10, FOOTRED); mid(60, 91, say, YELLOW); }
    } else if ((int32_t)(say_ms - now_) > 0) foot(say, NAVY, YELLOW);
    else foot(!S.on ? "PRESS PLAY" : S.nopen ? "" : "SO QUIET...", NAVY, YELLOW);
}
static void bot(void)                                           /* Fm-2: knobs for ears, keys for teeth, a mouth that moves when he talks */
{
    const int t = S.bot, y = t < 400 ? 110 - t / 8 : t > (int)BOT_MS - 400 ? 60 + (t - (int)BOT_MS + 400) / 8 : 60, talk = syn_talking(), wave = t / 200 & 1, blink = t % 1500 > 1380; int i;
    rect(91, y - 7, 2, 7, NAVY); rect(89, y - 10, 6, 5, talk && t / 120 & 1 ? YELLOW : LAVA);                   /* the lamp on top */
    rect(73, y + 6, 6, 10, NAVY); rect(74, y + 7, 4, 8, YELLOW); rect(105, y + 6, 6, 10, NAVY); rect(106, y + 7, 4, 8, YELLOW);
    rect(77, y, 30, 24, NAVY); rect(78, y + 1, 28, 22, GRID); rect(80, y + 3, 24, 18, BLUE);                    /* his face is a screen */
    for (i = 0; i < 2; i++) { const int x = 84 + i * 11; if (blink) rect(x, y + 8, 5, 1, WHITE); else { rect(x, y + 5, 5, 6, WHITE); rect(x + 2, y + 7, 2, 3, NAVY); } }
    if (talk) for (i = 0; i < 8; i++) { const int h = 1 + (t / 60 * 7 + i * 5) % 6; rect(84 + i * 2, y + 16 - h / 2, 1, h, YELLOW); }
    else { rect(86, y + 14, 2, 2, WHITE); rect(88, y + 16, 8, 2, WHITE); rect(96, y + 14, 2, 2, WHITE); }
    rect(88, y + 24, 8, 3, NAVY); rect(79, y + 27, 26, 30, NAVY); rect(80, y + 28, 24, 30, SMOKE);              /* and his tummy a little keyboard */
    for (i = 0; i < 5; i++) rect(82 + i * 4, y + 32, 3, 9, WHITE); for (i = 0; i < 4; i++) if (i != 2) rect(84 + i * 4, y + 32, 3, 5, NAVY);
    rect(70, y + 29, 9, 4, NAVY); rect(68, y + 29, 4, 14, NAVY); rect(67, y + 42, 6, 5, YELLOW);
    rect(105, y + 29, 7, 4, NAVY); rect(110 + wave * 2, y + 17, 4, 15, NAVY); rect(109 + wave * 4, y + 12, 6, 6, YELLOW);      /* he waves */
    if (t > 500 && t < (int)BOT_MS - 400) {
        rect(3, 61, 60, 37, NAVY); rect(4, 62, 58, 35, WHITE); rect(62, 72, 4, 6, NAVY); rect(61, 73, 4, 4, WHITE); rect(66, 74, 2, 2, NAVY);
        thin_(66 - thin_(0, -40, "Hi I'm", NAVY) / 2, 63, "Hi I'm", NAVY); thin_(66 - thin_(0, -40, "Fm-2.", NAVY) / 2, 79, "Fm-2.", NAVY);
    }
}
static uint32_t nope_ms;
static void blue(void)                                          /* the crash: a key code, and the four keys that undo it */
{
    char b[24] = ""; int i;
    rect(0, 0, SCR, SCR, BLUE); rect(6, 3, 108, 18, WHITE); thin_(120 - thin_(0, -40, "PANIC!", BLUE) / 2, 4, "PANIC!", BLUE);
    num(b, S.nopen); cat(b, S.nopen == 1 ? " POP-UP LOCKED" : " POP-UPS LOCKED"); text(3, 26, b, WHITE); text(3, 35, "YOUR COMPUTER!", WHITE);
    text(3, 47, "YOUR KEY CODE:", WHITE); text(3, 57, CODE[S.code % NCODE][0], YELLOW); text(3, 66, CODE[S.code % NCODE][1], YELLOW);
    text(3, 78, "TO UNLOCK, PRESS", WHITE);
    for (i = 0; i < 4; i++) { b[0] = 0; num(b, S.want[i] + 1); if (i < S.got) rect(1 + i * 30, 87, 28, 18, YELLOW); big_(15 + i * 30, 88, b, i < S.got ? BLUE : WHITE); }
    b[0] = 0; if (nope_ms && now_ - nope_ms < 700u) cat(b, "NOPE!"); else if (S.wrong) { cat(b, S.got ? "TRIES LEFT: " : "START AGAIN! LEFT: "); num(b, TRIES - S.wrong); } else if (!(S.boot >> 3 & 1)) { cat(b, "BLAME "); cat(b, S.nopen ? P[S.open[S.nopen - 1]].w[0] : "NOBODY"); } else { cat(b, "ERROR: "); cat(b, ERROR_[S.error % NERROR]); }
    text(3, 110, b, WHITE);
}
static void sheet(int x, int y, int w, int h, int c, int young) /* an empty pop-up; a young one is still opening */
{
    if (young) { x += w / 4; y += h / 4; w /= 2; h /= 2; }
    rect(x + 2, y + 2, w, h, NAVY); rect(x, y, w, h, NAVY); rect(x + 1, y + 1, w - 2, h - 2, PAPER); rect(x + 1, y + 1, w - 2, 9, c); rect(x + w - 12, y + 1, 11, 9, YELLOW); mid(x + w - 7, y + 1, "!", NAVY);
}
static void hello(void)                                         /* switched on: three pop-ups, and the third is the name */
{
    const unsigned b = S.boot;
    wallpaper();
    if (b > HELLO1) { const int y = b == HELLO1 + 1; sheet(4, 14, 69, 36, SEA, y); if (!y) { text(6, 15, "STARTUP", WHITE); mid(38, 25, "CHECKING", NAVY); mid(38, 34, "YOUR PC", SEA); } }
    if (b > HELLO2) { const int y = b == HELLO2 + 1; sheet(46, 68, 69, 36, 17, y); if (!y) { text(48, 69, "ALERT!", WHITE); mid(80, 79, "POP-UPS", NAVY); mid(80, 88, "FOUND", 17); } }
    if (b > HELLO3) { const int y = b == HELLO3 + 1; sheet(12, 31, 96, 54, 2, y); if (!y) { big_(60, 46, "POP-UP", NAVY); big_(60, 63, "PANIC!", 17); } }
}
static void boot(void)                                          /* starting up: a cat eats its way along eight cakes */
{
    int i, j, x = 6 + S.boot * 13 / 4, y = 92 - (S.boot & 1), blink = (S.boot & 15) == 7;
    rect(0, 0, SCR, SCR, 2); rect(0, 102, SCR, 18, 1);
    rect(44, 7, 34, 27, 1); rect(42, 5, 34, 27, NAVY); rect(43, 6, 32, 25, PAPER); rect(43, 6, 32, 6, 17); rect(69, 6, 6, 6, YELLOW);   /* our logo: a happy pop-up */
    rect(51, 16, 3, blink ? 1 : 4, NAVY); rect(64, 16, 3, blink ? 1 : 4, NAVY); rect(51, 24, 2, 2, NAVY); rect(53, 26, 12, 2, NAVY); rect(65, 24, 2, 2, NAVY);
    big_(60, 36, "POP-UP", WHITE); big_(60, 52, "PANIC!", YELLOW); mid(60, 70, "CAKE EDITION", WHITE);
    for (i = 0; i < 8; i++) { int cx = 15 + i * 13; if (S.boot > i * 4) continue;   /* eaten as its chord plays */
        rect(cx, 95, 8, 7, 7); rect(cx, 95, 8, 2, 4); rect(cx, 98, 8, 1, 17); rect(cx + 3, 92, 2, 3, 17); }
    for (j = 0; j < 10; j++) for (i = 0; i < 14; i++) if (CATS[j] >> i & 1) rect(x + i, y + j, 1, 1, WHITE);   /* facing the cakes */
    mid(60, 107, "STARTING UP...", SMOKE);
}
static void egg(void)                                           /* twenty cakes, one cat, one mouthful */
{
    const int t = S.egg, open = t < 2700 ? 0 : t < 3000 ? (t - 2700) / 20 : t < 3700 ? 15 : 0, full = t >= 3700, happy = t >= 4700;
    const int x = full ? 34 : 6, fat = !full ? 0 : t < 4300 ? 4 + (t / 100 & 1) * 2 : 6, hop = happy && t < 7200 && (t / 250 & 1) ? 4 : 0, y = 72 - hop;
    int i, j;
    rect(0, 0, SCR, SCR, 0); rect(0, 102, SCR, 2, VOLC2);
    for (j = 0; j < (fat ? 6 : 10); j++) for (i = 0; i < 14; i++) if (CATS[j] >> i & 1) rect(x + i * 3, y + j * 3, 3, 3, WHITE);
    if (fat) for (j = 0; j < 4; j++) {                          /* Mittens is rather round now: in the same big squares as his head, and the same on both sides (he sits on his tail) */
        static const uint8_t HALF[4] = {6, 7, 7, 6};
        const int half = 3 * (HALF[j] - (fat < 6)); rect(x + 24 - half, y + 18 + 3 * j, 2 * half, 3, WHITE);
    }
    rect(x + 14, y + 8, 20, 11, WHITE);                         /* a face of its own */
    if (happy) for (i = 0; i < 2; i++) { const int e = x + 15 + i * 13; rect(e, y + 11, 1, 2, NAVY); rect(e + 1, y + 10, 1, 2, NAVY); rect(e + 2, y + 9, 1, 2, NAVY); rect(e + 3, y + 10, 1, 2, NAVY); rect(e + 4, y + 11, 1, 2, NAVY); }
    else { rect(x + 15, y + 9, 3, 3, NAVY); rect(x + 30, y + 9, 3, 3, NAVY); }
    if (open) { rect(x + 15, y + 13, 18, open, 17); rect(x + 18, y + 13 + open - open / 4, 12, open / 4, 3); }
    else if (happy) { rect(x + 16, y + 14, 2, 2, NAVY); rect(x + 18, y + 16, 2, 2, NAVY); rect(x + 20, y + 17, 8, 2, NAVY); rect(x + 28, y + 16, 2, 2, NAVY); rect(x + 30, y + 14, 2, 2, NAVY); rect(x + 12, y + 13, 3, 2, 4); rect(x + 33, y + 13, 3, 2, 4); }
    else rect(x + 21, y + 15 + (full && (t / 150 & 1)), 6, 2, NAVY);
    for (i = 0; i < 20 && !full; i++) {                         /* they drop in one by one, then all go at once */
        const int at = 400 + i * 100, hx = 60 + i % 5 * 11, hy = 92 - i / 5 * 11; int cx = hx, cy = hy;
        if (t < at - 200) continue;
        if (t < at) cy = hy - (at - t) / 2;
        if (t >= 3000) { const int k = t - 3000 - (i % 5) * 40; if (k > 0) { cx = hx + (x + 20 - hx) * k / 520; cy = hy + (y + 18 - hy) * k / 520; if (k >= 520) continue; } }
        rect(cx, cy + 3, 9, 7, 7); rect(cx, cy + 3, 9, 2, 4); rect(cx, cy + 6, 9, 1, 17); rect(cx + 4, cy, 2, 3, 17);
    }
    if (happy) for (i = 0; i < 3; i++) { const int hx = 30 + i * 28, hy = 60 - (t - 4700) / 90 % 40 - (i & 1) * 8; rect(hx, hy, 3, 3, 17); rect(hx + 4, hy, 3, 3, 17); rect(hx, hy + 2, 7, 2, 17); rect(hx + 1, hy + 4, 5, 1, 17); rect(hx + 2, hy + 5, 3, 1, 17); rect(hx + 3, hy + 6, 1, 1, 17); }
}
static uint32_t dead_ms;                                        /* when the message came up */
static void dead(void)                                          /* the message, word for word. The cat gives it away */
{
    int i, j; rect(0, 0, SCR, SCR, 0);
    for (i = 0; i < 4; i++) { const char *s; int w = 0, x; for (s = NOTICE[i]; *s; s++) w += CALFONT[cal_(*s)].w; x = 120 - w / 2; for (s = NOTICE[i]; *s; s++) { dots(x, 14 + i * 36 + (i > 1) * 10, CALFONT[cal_(*s)].r, CALROWS, WHITE); x += CALFONT[cal_(*s)].w; } }
    {   /* seven seconds: a cake slides in, five bites, a happy cat; then the next cake */
        const int t = (int)((now_ - dead_ms) % 7000u), bites = t < 1500 ? 0 : t > 4500 ? 5 : (t - 1500) / 600 + 1, in = t >= 1500 && t < 4500, chew = in && (t - 1500) % 600 < 300;
        const int cake = t < 1000 ? 64 + (1000 - t) / 18 : 64, x = 50 + (chew ? 3 : 0) + (t < 1000 ? (now_ - dead_ms < 7000u ? 0 : (1000 - t) / 100) : bites * 2), y = 96 - (t > 5200 && t < 6400 && (t / 200 & 1) ? 2 : 0), w = 10 - 2 * bites;
        rect(36, 106, 48, 1, VOLC2);
        if (w > 0) { const int l = cake + 2 * bites; rect(l, 99, w, 7, 7); rect(l, 99, w, 2, 4); rect(l, 102, w, 1, 17); if (bites < 3) rect(cake + 4, 96, 2, 3, 17); }
        for (j = 0; j < 10; j++) for (i = 0; i < 14; i++) if (CATS[j] >> i & 1) rect(x + i, y + j, 1, 1, WHITE);   /* facing the cake */
        if (chew) { rect(x + 7, y + 5, 3, 2, 17); for (i = 0; i < 3; i++) rect(x + 12 + i * 2, 97 + (i * 5 + t / 60) % 8, 1, 1, 6); }   /* mouth open, crumbs */
        if (t > 5200 && t < 6400) { rect(x + 12, 90, 2, 2, 17); rect(x + 15, 90, 2, 2, 17); rect(x + 12, 92, 5, 1, 17); rect(x + 13, 93, 3, 1, 17); rect(x + 14, 94, 1, 1, 17); }   /* a heart */
    }
}
static void ask(void)                                           /* the save space holds something that isn't ours */
{
    rect(0, 0, SCR, SCR, NAVY); rect(4, 6, 112, 100, PAPER); rect(4, 6, 112, 11, 17); mid(60, 8, "WAIT!", WHITE);
    mid(60, 22, "ANOTHER FIRMWARE", NAVY); mid(60, 31, "HAS SAVES HERE.", NAVY); mid(60, 40, "SAVING WIPES THEM.", 17);
    mid(60, 56, "SAVE: WIPE THEM", NAVY); mid(60, 65, "AND SAVE MINE", NAVY); mid(60, 81, "HOME: NO,", NAVY); mid(60, 90, "LEAVE THEM", NAVY);
}
int ui_quiet(void) { return !S.on || (S.phase == PH_DEAD && S.boot >= 10 && !S.egg); }
void ui_saved(int how)
{
    if (how == SAVED_ASK) asking = 1; else tell(how == SAVED_OK ? "SAVED!" : "IT DIDN'T SAVE", "");
}
static void dial(int col, const char *name, const char *val, int v, int lo, int hi, int c)
{
    int x = 2 + col * 29; mid(x + 14, 76, name, NAVY); mid(x + 14, 86, val, c);
    rect(x + 2, 95, 24, 3, DOTS); rect(x + 2, 95, 1 + (v - lo) * 23 / (hi - lo), 3, c);
}
static void edit_(void)
{
    const pop_t *p = &P[S.edit]; int c = COLOUR[S.edit], i, r, head = S.on ? S.step : at; char b[24] = "", a[8] = "";
    rect(0, 0, SCR, SCR, NAVY); rect(1, 1, 118, 108, PAPER); rect(1, 1, 118, 10, c);
    num(b, S.edit + 1); cat(b, " "); cat(b, p->w[0]); text(4, 3, b, WHITE);
    for (i = 0; i < PG_COUNT; i++) rect(97 + i * 7, 4, 5, 4, i == page ? YELLOW : SMOKE);
    if (page == PG_WORDS) {
        static const char *const L[3] = {"TITLE", "LINE 1", "LINE 2"};
        text(6, 16, L[line], c);
        for (i = 0; i < 3; i++) { int y = 28 + i * 15; if (i == line) rect(4, y - 3, 112, 13, WHITE); text(6, y - 1, p->w[i], i == line ? NAVY : VOLC2); if (i == line) { char t[LETTERS + 1]; int k, w; for (k = 0; k < place && p->w[i][k]; k++) t[k] = p->w[i][k]; t[k] = 0; w = wide(t) + (place - k) * 8; rect(6 + w / 2, y + 8, 5, 2, 17); } }
        a[0] = p->w[line][place]; dial(0, "LINE", line == 0 ? "1" : line == 1 ? "2" : "3", line, 0, 2, c); b[0] = 0; num(b, place + 1); dial(1, "SPOT", b, place, 0, LETTERS - 1, c);
        dial(2, "CHAR", !a[0] || a[0] == ' ' ? "-" : a, glyph(a[0]), 0, (int)sizeof(CHARS) - 2, c);
    } else {
        rect(3 + head * 7, 11, 8, 63, YELLOW);
        for (r = 0; r < NNOTE; r++) for (i = 0; i < STEPS; i++) rect(4 + i * 7, 12 + r * 6, 6, 5, p->p[i] == NNOTE - 1 - r ? c : i & 3 ? GRID2 : GRID);
        if (page == PG_TUNE) {
            int n = p->p[at] < NNOTE ? p->p[at] : note;
            num(a, p->v + 1); dial(0, "SND", a, p->v, 0, NPOP - 1, c); dial(1, "NOTE", NAME[n], n, 0, NNOTE - 1, c);
            a[0] = 0; if (p->o > 0) cat(a, "+"); num(a, p->o); dial(2, "OCT", a, p->o, -2, 2, c); a[0] = 0; num(a, p->l); dial(3, "LOUD", a, p->l, 0, 10, c);
        } else { num(a, p->n); dial(0, "LEN", a, p->n, 0, 10, c); a[0] = 0; if (p->b > 0) cat(a, "+"); num(a, p->b); dial(1, "BEND", a, p->b, -12, 12, c); }
    }
    text(4, 101, VOICE[p->v], c); if (S.solo) right(117, 101, "SOLO", NAVY);
    foot((int32_t)(say_ms - now_) > 0 ? say : page == PG_WORDS ? "NAME IT" : "KEYS ARE STEPS", NAVY, YELLOW);
}
void ui_draw(uint32_t ms)
{
    int i; now_ = ms;
    if (S.fresh) { tell(S.fresh == 2 ? "ALL BETTER! CAKE!" : "POP!", ""); S.fresh = 0; }
    if (S.phase != PH_DEAD || S.egg) dead_ms = ms;
    if (asking) ask(); else if (S.editing) edit_(); else if (S.phase == PH_CRASH) blue(); else if (S.phase == PH_BOOT) { if (S.cold) hello(); else boot(); } else if (S.egg) egg(); else if (S.phase == PH_DEAD) dead();
    else if (S.bot) { desk(); bot(); } else desk();
    for (i = 0; i < 27; i++) led_key[i] = 0; for (i = 0; i < B_COUNT; i++) led_btn[i] = 0;
    if (S.phase == PH_PLAY) {
        for (i = 0; i < 16; i++) led_key[WHITEK[i]] = S.editing ? (S.on && S.step == i ? (P[S.edit].p[i] < NNOTE ? 1 : 2) : P[S.edit].p[i] < NNOTE ? 2 : 0) : eng_is_open(i) ? (S.on && P[i].p[S.step] < NNOTE ? 1 : 2) : 0;
        for (i = 0; i < NNOTE; i++) led_key[BLACKK[i]] = 1;
    }
    if (S.phase == PH_CRASH) for (i = 0; i < 16; i++) { int k; led_key[WHITEK[i]] = 1; for (k = 0; k < S.got; k++) if (S.want[k] == i) led_key[WHITEK[i]] = 2; }
    led_btn[B_SAVE] = asking || ui_save ? 2 : 1;
    led_btn[B_PLAY] = S.on ? (S.step & 3 ? 1 : 2) : 1; led_btn[B_EDIT] = S.editing ? 2 : 1; led_btn[B_HOME] = 1; led_btn[B_REC] = S.editing ? 0 : S.danger ? 2 : 1;
    if (S.editing) { led_btn[B_FX] = nundo ? 1 : 0; led_btn[B_SEQ] = S.solo ? 2 : 1; led_btn[B_ARP] = led_btn[B_LFO] = led_btn[B_SEL] = 1; }
}

/* ---- changing a pop-up: one turn of a knob is one undo ---- */
static pop_t *change(int what)
{
    int i, id = what ? what * 32 + S.edit : -1;
    if (id < 0 || id != last_edit) {
        if (nundo == 48) { for (i = 1; i < 48; i++) undo_[i - 1] = undo_[i]; nundo--; }
        undo_[nundo].p = P[S.edit]; undo_[nundo++].i = S.edit;
    }
    last_edit = id; return &P[S.edit];
}
static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static void hear(void) { int n = P[S.edit].p[at]; if (!S.on) eng_hear(S.edit, n < NNOTE ? n : note); }
static void set_note(int n)
{
    note = (uint8_t)n; if (P[S.edit].p[at] < NNOTE) change(100 + at)->p[at] = (uint8_t)n; touched = 1; tell("NOTE ", NAME[n]);
}
static void pick(int i) { S.edit = (uint8_t)i; at = 0; place = 0; last_edit = -1; if (S.editing) eng_set(i, 1); }
void ui_loaded(void) { eng_words(); nundo = 0; last_edit = -1; tell("LOADED", ""); }
void ui_boot(void) { page = at = note = line = place = held = touched = asking = ui_save = 0; perf = 1; nundo = 0; last_edit = -1; say[0] = 0; say_ms = 0; }

static void bye(void) { S.bot = 0; syn_hush(); }                /* Fm-2 is never in the way */
void ui_key(int k, int down)
{
    int i, w = -1, b = -1;
    if (S.cold) { if (down) eng_play(0); return; }
    if (S.bot && down) bye();
    if (asking) { if (down) { asking = 0; tell("NOT SAVED", ""); } return; }
    for (i = 0; i < 16; i++) if (WHITEK[i] == k) w = i;
    for (i = 0; i < 11; i++) if (BLACKK[i] == k) b = i;
    if (S.phase == PH_CRASH) { if (w >= 0 && down) eng_unlock(w); return; }
    if (S.phase == PH_DEAD && down && !S.egg) syn_buzz();
    if (S.phase != PH_PLAY) return;
    if (w >= 0 && !S.editing) {
        if (!down) return;
        i = !eng_is_open(w); eng_set(w, i); S.edit = (uint8_t)w; tell(i ? "" : "BYE ", P[w].w[0]);
        if (i && !S.on) for (b = 0; b < STEPS; b++) if (P[w].p[b] < NNOTE) { eng_hear(w, P[w].p[b]); break; }
    } else if (w >= 0) {                                        /* a step: down adds a note; a tap on a note takes it away; held, KNOB 2 or a black key changes it */
        if (down) {
            at = (uint8_t)w; held = (uint8_t)(w + 1); last_edit = -1;
            if (P[S.edit].p[w] >= NNOTE) { change(0)->p[w] = note; touched = 1; } else { note = P[S.edit].p[w]; touched = 0; }
            hear();
        } else if (held == w + 1) { if (!touched) change(0)->p[w] = REST; held = 0; last_edit = -1; }
    } else if (b >= 0 && b < NNOTE && down) { if (S.editing) set_note(b); eng_hear(S.edit, b); }
    else if (b == 10 && down) hear();
}
void ui_btn(int b, int down)
{
    static uint8_t held_;                                       /* how many of three buttons are down, in their order */
    static const uint8_t THREE[3] = {B_FX, B_HOME, B_GLO};
    pop_t *p; int i, n;
    if (S.cold) { if (down) eng_play(0); return; }              /* (and that is all this press does) */
    if (S.bot && down) bye();
    if (S.phase == PH_DEAD && !asking) {                        /* no way out but the switch: off and on, as it says */
        if (down && b == THREE[held_]) { if (++held_ == 3) { held_ = 0; eng_egg(); return; } } else held_ = down && b == THREE[0];
        if (down && !S.egg) syn_buzz();
        return;
    }
    held_ = 0;
    if (!down) return;
    if (asking) { asking = 0; if (b == B_SAVE) ui_save = 2; else tell("NOT SAVED", ""); return; }
    if (S.phase == PH_CRASH) { syn_nope(); nope_ms = now_ | 1; return; }   /* no way out but the code, or ten wrong keys */
    if (b == B_PLAY) { eng_play(!S.on); say_ms = now_; return; }
    if (b == B_REC && !S.editing) { eng_crash(); return; }
    if (b == B_SAVE) { if (S.phase != PH_PLAY) return; ui_save = 1; if (S.on) tell("SAVES AT STOP", ""); return; }
    if (b == B_GLO) { tell(ui_build, ui_cpu ? " CPU " : ""); if (ui_cpu) { num(say, ui_cpu); cat(say, "%"); } return; }
    if (S.phase != PH_PLAY) return;
    if (b == B_EDIT || (b == B_HOME && S.editing)) { S.editing = !S.editing; S.solo = 0; S.danger = 0; held = 0; page = PG_TUNE; if (S.editing) pick(S.edit); return; }
    if (b == B_HOME) { S.nopen = 0; S.danger = 0; tell("PHEW", ""); return; }
    if (!S.editing) { if (b == B_OCTD || b == B_OCTU) tell("PRESS EDIT FIRST", ""); return; }
    switch (b) {
    case B_FX: if (nundo) { nundo--; P[undo_[nundo].i] = undo_[nundo].p; if (S.edit != undo_[nundo].i) pick(undo_[nundo].i); last_edit = -1; tell("UNDO", ""); } else tell("NOTHING TO UNDO", ""); break;
    case B_SEL: *change(0) = FACTORY[S.edit]; tell("ORIGINAL", ""); hear(); break;
    case B_LFO: p = change(0); for (i = 0; i < STEPS; i++) p->p[i] = REST; tell("CLEARED", ""); break;
    case B_SEQ: S.solo = !S.solo; tell(S.solo ? "SOLO" : "ALL TOGETHER", ""); break;
    case B_ARP:                                                 /* surprise me */
        p = change(0); n = (int)eng_random(6); { int few = 20 + (int)eng_random(40);
        for (i = 0; i < STEPS; i++) { n = clamp(n + (int)eng_random(5) - 2, 0, NNOTE - 1); p->p[i] = (int)eng_random(100) < few + (i & 3 ? 0 : 30) ? (uint8_t)n : REST; } }
        p->v = (uint8_t)eng_random(NPOP); p->o = 0; p->n = (uint8_t)(3 + eng_random(5)); p->b = eng_random(10) < 3 ? (int8_t)((int)eng_random(25) - 12) : 0;
        tell("SURPRISE!", ""); hear(); break;
    case B_OCTD: case B_OCTU: p = change(3); p->o = (int8_t)clamp(p->o + (b == B_OCTU ? 1 : -1), -2, 2); tell_n("OCTAVE ", p->o); hear(); break;
    default: break;
    }
}
void ui_turn(int role, int n)
{
    pop_t *p; int i;
    if (S.phase == PH_DEAD && ui_mouse && role == K_PRESETS && n) { eng_egg(); return; }
    if (S.phase != PH_PLAY) return;
    if (S.bot) bye();
    if (role == K_SELECT) { pick((S.edit + n % 16 + 32) & 15); if (!S.editing) tell("EDIT: ", P[S.edit].w[0]); return; }
    if (!S.editing) {
        if (role == K_1) { S.pushy = (uint8_t)clamp(S.pushy + n, 0, 10); if (S.pushy) tell_n("PUSHY ", S.pushy); else tell("POLITE", ""); }
        else if (role == K_2) { S.bpm = (uint8_t)clamp(S.bpm + n, 80, 180); tell_n("SPEED ", S.bpm); }
        else if (role == K_3) { S.limit = (uint8_t)clamp(S.limit + n, 4, 16); if (S.nopen < S.limit) S.danger = 0; tell_n("CRASHES AT ", S.limit); }
        else if (role == K_4) { S.silly = (uint8_t)clamp(S.silly + n, 0, 10); tell_n("SILLY ", S.silly); }
        return;
    }
    if (role == K_ALGO) { page = (uint8_t)clamp(page + (n > 0 ? 1 : -1), 0, PG_COUNT - 1); return; }
    if (role == K_PRESETS || (role == K_1 && page == PG_TUNE)) { p = change(1); p->v = (uint8_t)clamp(p->v + n, 0, NPOP - 1); hear(); return; }
    if (page == PG_TUNE) {
        if (role == K_2) { i = P[S.edit].p[at] < NNOTE ? P[S.edit].p[at] : note; set_note(clamp(i + n, 0, NNOTE - 1)); hear(); }
        if (role == K_3) { p = change(3); p->o = (int8_t)clamp(p->o + n, -2, 2); hear(); }
        if (role == K_4) { p = change(4); p->l = (uint8_t)clamp(p->l + n, 0, 10); hear(); }
    } else if (page == PG_SHAPE) {
        if (role == K_1) { p = change(5); p->n = (uint8_t)clamp(p->n + n, 0, 10); hear(); }
        if (role == K_2) { p = change(6); p->b = (int8_t)clamp(p->b + n, -12, 12); hear(); }
    } else {
        if (role == K_1) { line = (uint8_t)clamp(line + n, 0, 2); place = 0; }
        if (role == K_2) place = (uint8_t)clamp(place + n, 0, LETTERS - 1);
        if (role == K_3) {
            char *s = (p = change(7 + line * 9 + place))->w[line]; int L = len_(s);
            while (L <= place) s[L++] = ' '; s[L] = 0;
            i = glyph(s[place]) + n; while (i < 0) i += (int)sizeof(CHARS) - 1; s[place] = CHARS[i % ((int)sizeof(CHARS) - 1)];
            while (L && s[L - 1] == ' ') s[--L] = 0;
        }
    }
}
