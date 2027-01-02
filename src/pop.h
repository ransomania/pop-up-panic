/* SPDX-License-Identifier: GPL-3.0-only
 * Pop-up Panic: a groovebox for the M-VAVE FM-1 where every pop-up window is part of the tune.
 * Portable C11: no libm, no malloc, no 64-bit division, no double. The host calls the functions below. */
#ifndef POP_H
#define POP_H
#include <stdint.h>
#ifndef POP_POOL
#define POP_POOL                                                /* on the FM-1: the big memory, for what is not needed at once */
#define POP_HOT                                                 /* and in RAM: what runs for every sample */
#endif
#define NPOP 16
#define STEPS 16
#define NNOTE 10
#define REST 255
#define LETTERS 9
enum { B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC, B_OCTD, B_OCTU, B_COUNT };
enum { K_SELECT, K_ALGO, K_PRESETS, K_1, K_2, K_3, K_4, K_COUNT };
enum { PH_PLAY, PH_CRASH, PH_BOOT, PH_DEAD };                   /* dead: the message, until the power */
#define TRIES 10                                                /* a crash takes so many wrong keys; right ones are free */
/* one pop-up. FIXED: 51 bytes, the web page reads and writes it */
typedef struct {
    char w[3][LETTERS + 1];                                     /* its title and two lines */
    uint8_t p[STEPS];                                           /* the note on each step, or REST */
    uint8_t v; int8_t o; uint8_t l, n; int8_t b;                /* whose sound; octave; loudness; length; bend */
} pop_t;
_Static_assert(sizeof(pop_t) == 51, "the page knows this layout");
typedef struct {
    uint8_t bpm, pushy, limit, silly;                           /* what KNOB 1 to 4 set */
    uint8_t on, phase, step, boot, started, danger;             /* danger: bars until the crash, 0 none */
    int8_t wait;
    uint8_t open[NPOP], nopen;                                  /* in the order they opened: the last is on top */
    uint8_t editing, solo, edit;
    uint8_t error;                                              /* which code this crash has */
    uint8_t code, want[4], got;                                 /* a crash: its key code, the four white keys that unlock it, how many are done */
#define HELLO1 3u                                                /* the steps of the start-up scene at which its three pop-ups open */
#define HELLO2 9u
#define HELLO3 15u
    uint8_t cold;                                               /* starting up because it was switched on, not after a crash */
#define BOT_MS 4200u
    uint16_t bot;                                               /* FM-Bot says hello: his clock in ms, 0 when he isn't there */
    uint16_t egg;                                               /* a secret: its clock in ms, 0 when it isn't there */
    uint8_t wrong;                                              /* wrong keys in this crash */
    uint8_t fresh;                                              /* a pop-up opened by itself: the screen says POP! */
} state_t;
extern pop_t P[NPOP];
extern const pop_t FACTORY[NPOP];
extern const uint8_t COLOUR[NPOP];
extern const char *const VOICE[NPOP];
#define NCODE 3
extern const char *const CODE[NCODE][2];                        /* the crash's key codes, in one line or two of 19 */
#define NERROR 8
extern const char *const ERROR_[NERROR];                        /* the blue screen's codes: at most 12 letters */
extern state_t S;
/* engine.c */
void eng_boot(float rate, uint32_t seed);
void eng_run(float *l, float *r, uint32_t n);
void eng_play(int on);
void eng_start(void);                                           /* switched on: the start-up scene, then the desktop, waiting for PLAY. Anything pressed skips it */
void eng_crash(void);
#define EGG_MS 7086u                                            /* five seconds: its clock runs fast until the smile */
void eng_egg(void);
void eng_words(void);                                           /* after a load: old first words become the new ones */
int eng_unlock(int key);                                        /* a white key while it is crashed: 1 right, 0 wrong, 2 unlocked */
int eng_is_open(int i);
void eng_set(int i, int open);
void eng_hear(int i, int note);                                 /* now, whatever the sequencer does */
uint32_t eng_random(uint32_t below);
/* synth.c */
void syn_boot(float rate);
void syn_note(const pop_t *p, int note, float wild);
void syn_cake(int cakes);                                       /* the start-up tune: the chord after so many cakes, 1 to 8 */
void syn_alarm(int n);                                          /* the message's: 0 to 7 a toy fire engine falling asleep, 8 the cat */
void syn_egg(int what);                                         /* 0 to 19 a cake lands, 20 the gulp, 21 a very happy cat */
void syn_nope(void);
void syn_read(void);
void syn_hi(void);
int syn_talking(void);
void syn_hush(void);
void syn_buzz(void);
void syn_boom(void);
void syn_blip(float hz, float s, float vol);
void syn_chime(float hz);                                       /* a bell, as loud as the tune */
void syn_run(float *out, uint32_t n);
/* ui.c, draw.c */
#define SCR 120                                                 /* the pictures' dots, each 2 x 2 of the FM-1's pixels; the letters use every pixel */
#define PIX 240
extern uint8_t fb[PIX * PIX], led_key[27], led_btn[B_COUNT];
extern const uint32_t PAL[32];
void ui_boot(void);
void ui_key(int k, int down);
void ui_btn(int b, int down);
void ui_turn(int role, int n);
void ui_draw(uint32_t ms);
extern const char *ui_build;                                    /* the host's: which build this is */
extern uint8_t ui_save;                                         /* SAVE: 1 wanted, 2 wanted over another firmware's. The host does it, then calls ui_saved */
enum { SAVED_OK, SAVED_ASK, SAVED_BAD };
int ui_quiet(void);                                             /* may a waiting SAVE go ahead: stopped, or the last screen once its alarm is over */
void ui_saved(int how);
extern uint8_t ui_cpu;                                          /* how busy the sound is, in a hundred */
extern uint8_t ui_mouse;                                        /* 1: played with a mouse, where three buttons are hard to hold */
void ui_loaded(void);                                           /* P was replaced from outside */
#endif
