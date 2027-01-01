/* SPDX-License-Identifier: GPL-3.0-only
 * Pop-up Panic on the FM-1: the firmware's one unit, on Tessera's platform (Theo Dainis; Melodee by keremimo and Felucca by
 * Leo Kuroshita under it), after Insular's app.c. The platform keeps the boot, USB, the audio interrupt and the update entry;
 * this file defines its app_* hooks and hands the panel and the screen to src/, the same code as the browser's.
 *   python3 tessera/tools/build.py --app .
 * It writes one flash sector, SV_AT, for the pop-ups (src/save.c), and only when SAVE is pressed. */
#include "build_options.h"
#ifndef MELODEE_CACHE_RAM
#define MELODEE_CACHE_RAM 0
#endif
#ifndef MELODEE_CORE1_TEST
#define MELODEE_CORE1_TEST 0
#endif
#define MELODEE_FLASH 1                                 /* the update entry needs the driver */
#define MELODEE_OTA 1                                   /* always replaceable over USB */
#define MELODEE_OTA_DRYRUN 0
#define MELODEE_USB_AUDIO 1
#define UH_NAME8_TEST 1
#define UH_CDC 1                                        /* (the USB host as Insular builds it; it is never switched on) */
#define UH_MULTI 1
#define MELODEE_USB_HOST 1
#define MELODEE_CDC 0
#define MELODEE_UART 1
#ifndef MELODEE_ID
#define MELODEE_ID "FM-1_767"                           /* "POP" on a phone's keys */
#endif
#ifndef MELODEE_VERSION
#define MELODEE_VERSION "v0.1-dev"
#endif
/* the save sector, which others use too (Reel, Insular, Rinse, Strofa, one copy of Tessera MIDI's project 4): SAVE asks before
 * it replaces what isn't ours. The driver may write there and where an update is staged, nowhere else */
#define SV_AT 0xF9000u
#define FL_RANGE_OK(off, n) (FL_IN(off, n, SV_AT, SV_AT + 0x1000u) || FL_IN(off, n, FL_OTA_LO, FL_OTA_HI))
#define APP_USB_BCD 0x0D01
#define APP_USB_STR2 {26, 3, 'P', 0, 'o', 0, 'p', 0, '-', 0, 'u', 0, 'p', 0, ' ', 0, 'P', 0, 'a', 0, 'n', 0, 'i', 0, 'c', 0}
#define APP_USB_STR3 {20, 3, 'P', 0, 'o', 0, 'p', 0, '-', 0, 'u', 0, 'p', 0, ' ', 0, 'I', 0, 'n', 0}
#define APP_USB_STR4 {22, 3, 'P', 0, 'o', 0, 'p', 0, '-', 0, 'u', 0, 'p', 0, ' ', 0, 'O', 0, 'u', 0, 't', 0}
#define TESS_BIG_SCREEN 0
#include <stdint.h>
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_power.h"
#include "fm1_clock.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#include "fm1_cache.h"
#include "fm1_multicore.h"
#include "fm1_input.h"
#include "fm1_timer.h"
#include "fm1_audio.h"
#include "fm1_adc.h"
#include "fm1_lcd_hw.h"
#include "melodee_tables.h"
#include "libc.c"
#ifndef LCD_BAUD
#define LCD_BAUD 1u                                     /* 30 MHz, as Soft Wax found clean */
#endif
#include "lcd.c"
#include "gfx.c"
#include "core.h"
#define MIDI_TIME_NOW() fm1_ticks()
#define MIDI_TICKS_PER_MS (1000u * FM1_TICKS_PER_US)
#include "usb.c"
#include "midi_uart.c"
static void app_sysex_byte(uint8_t b) { (void)b; }
static int app_sysex_short(const uint8_t *m, uint32_t n) { (void)m; (void)n; return 0; }
static void hexs(char *b, uint32_t v)
{
    uint32_t i;
    for (i = 0; i < 8u; i++) b[i] = "0123456789ABCDEF"[(v >> (28u - 4u * i)) & 15u];
    b[8] = 0;
}
static void scr_wake_now(void);                         /* device.c */
static void crash_where(char *b, uint32_t audio, uint32_t stage, uint32_t page, uint32_t ms)
{
    (void)stage; (void)page; (void)ms;
    str_cpy(b, audio ? "IN AUDIO" : "MAIN LOOP", 10);
}

/* ---- Pop-up Panic ---- */
#define POP_POOL __attribute__((section(".pool")))
#define POP_HOT __attribute__((noinline, section(".audio_text"), aligned(16)))
#if defined(__has_include) && __has_include("build_number.h")
#include "build_number.h"                               /* the workflow's: #define POP_BUILD "BUILD 12" */
#endif
#ifndef POP_BUILD
#define POP_BUILD "DEV BUILD"
#endif
#undef NOISE
#include "names.h"
#include "../src/synth.c"
#include "../src/engine.c"
#include "../src/ui.c"
#include "../src/save.c"
enum { BTNS = B_COUNT, KNOBS_ = K_COUNT };
#include "names_end.h"
#define DEV_LIGHTS 2                                    /* a button that can be pressed glows a little */
#define DEV_DARK 0                                      /* the screen stays on */
#define DEV_POWER(l) ((void)(l))
#include "device.c"

static int crow_wants(void) { return 0; }
static uint32_t crow_take(uint8_t *b, uint32_t max) { (void)b; (void)max; return 0; }
static void crow_in(const uint8_t *b, uint32_t n) { (void)b; (void)n; }

static void pop_load(void);                             /* after the driver, below */
static void pop_save(void);
static uint32_t pop_master = 1024u;
static void app_boot_settings(void) { ux.bg = 0; ux.theme = ux.text = ux.ink = 0xFFFFu; }
static void app_boot_clock(uint32_t mhz) { (void)mhz; }
static void app_boot_splash(void) { lcd_fill(0, 0, 240, 240, 0); }
static void app_boot_state(void) { eng_boot(44100.0f, fm1_ticks() * 2654435761u); ui_boot(); ui_build = POP_BUILD; pop_load(); pop_eng_start(); }
static void app_boot_cores(void) {}
static void app_boot_start(void) {}
static void app_boot_shown(void) {}
static void app_loop_start(uint32_t ms) { (void)ms; }
static void app_usb_host(void) { uh.want = 0; uh.msg = 0; }
static void app_usb_retried(uint32_t ms) { (void)ms; }
static void app_usb_audio_switched(void) {}
static void app_master(uint32_t k10) { pop_master = k10; pn.master = (uint16_t)k10; }
static uint32_t app_uboot_buttons(void) { return 3u; }  /* OCT- and OCT+ held 5 s: the way back, always */
static void app_uboot_countdown(uint32_t left) { (void)left; }
static void app_uboot_screen(const char *what, uint32_t wake)
{
    (void)wake;
    lcd_fill(0, 0, 240, 240, T_BG);
    draw_text_box(0, 110, 240, &AF_M, what, T_THEME, 1);
}
static void app_service(uint32_t ms) { (void)ms; }
static void app_service_after(uint32_t ms) { (void)ms; }
static void app_quiet(void) { const uint32_t f = irq_save(); if (pop_S.on) eng_play(0); irq_restore(f); }
static void app_redraw(void) { gfx_forget(); }

/* the screen, in two strips of 240 x 120 */
static void pop_blit(void)
{
    uint16_t pal[32];
    uint32_t i, x, y, s;
    for (i = 0; i < 32u; i++) { const uint32_t c = pop_PAL[i]; pal[i] = swap16((uint16_t)((c >> 8 & 0xF800u) | (c >> 5 & 0x07E0u) | (c >> 3 & 0x1Fu))); }
    for (s = 0; s < 2u; s++) {
        cv_begin(240, 120, 0);
        for (y = 0; y < 120u; y++) {
            const uint8_t *src = pop_fb + (s * 120u + y) * 240u;
            uint16_t *d = cv_px + y * 240u;
            for (x = 0; x < 240u; x++) d[x] = pal[src[x] & 31u];
        }
        cv_blit(0, s * 120u);
    }
}
static void pop_led(uint32_t id, uint32_t v)            /* 0 off, 1 dim, 2 lit */
{
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][p] == (int8_t)id) {
                const uint8_t m = (uint8_t)(1u << r);
                fm1_led[p] = v == 2u ? fm1_led[p] | m : fm1_led[p] & (uint8_t)~m;
                fm1_led_dim[0][p] = v == 1u ? fm1_led_dim[0][p] | m : fm1_led_dim[0][p] & (uint8_t)~m;
            }
}
static volatile uint32_t pop_cpu;
/* the panel changes what the sound is reading, so each touch is done with the sound's interrupt held back: some microseconds */
#define TOUCH(x) do { const uint32_t f_ = irq_save(); x; irq_restore(f_); } while (0)
static void app_frame(uint32_t m)
{
    static uint32_t shown, btns_were, keys_were;
    uint32_t i, press, down, btns, notes, up;
    /* the matrix ids of the labels B_FX .. B_OCTU and K_SELECT .. K_4 (panel_link.c PN_BTN_DEF, PN_ENC_DEF) */
    static const uint8_t BTN[BTNS] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
    static const uint8_t ENC[KNOBS_] = {0, 1, 6, 2, 3, 4, 5};
    if (dev_frame()) return;
    press = fm1_input_edges(0); down = fm1_input_note_edges(); btns = fm1_in.buttons; notes = fm1_in.notes;
    for (i = 0; i < 27u; i++) if (down >> i & 1u) TOUCH(ui_key((int)i, 1));
    for (i = 0; i < (uint32_t)BTNS; i++) if (press >> BTN[i] & 1u) TOUCH(ui_btn((int)i, 1));
    for (i = 0; i < (uint32_t)KNOBS_; i++) { int32_t d = fm1_enc_take(ENC[i]); if (d) TOUCH(ui_turn((int)i, d)); }
    up = (keys_were | down) & ~notes; keys_were = notes;    /* (after the knobs: a step held while one turns; a tap between two frames: both) */
    for (i = 0; i < 27u; i++) if (up >> i & 1u) TOUCH(ui_key((int)i, 0));
    up = (btns_were | press) & ~btns; btns_were = btns;
    for (i = 0; i < (uint32_t)BTNS; i++) if (up >> BTN[i] & 1u) TOUCH(ui_btn((int)i, 0));
    if (ui_save && pop_ui_quiet()) pop_save();              /* (only while nothing sounds: the sound pauses for it) */
    if (m - shown < 33u) return;
    shown = m;
    ui_cpu = (uint8_t)(pop_cpu * 100u >> 8);
    ui_draw(m);
    dev_lights();
    for (i = 0; i < 27u; i++) pop_led(14u + i, led_key[i]);
    for (i = 0; i < (uint32_t)BTNS; i++) pop_led(BTN[i], led_btn[i]);
    pop_blit();
    dev_shown();
}

/* ---- the audio interrupt ---- */
static void app_audio_half(void) {}
static float pop_l[CTL], pop_r[CTL];
static void app_audio_block(int32_t *out, uint32_t n, uint32_t t_out)
{
    const float vol = (float)pop_master * (32767.0f / 1024.0f);
    uint32_t i;
    (void)t_out;
    mi_r = mi_w; RING_PUBLISH(); midi_in_overflow = 0;  /* (nothing listens to MIDI yet) */
    eng_run(pop_l, pop_r, n);
    for (i = 0; i < n; i++) out[2u * i] = out[2u * i + 1u] = (int32_t)(pop_l[i] * vol);
}
static const int32_t *app_audio_stems(void) { return 0; }
static uint32_t app_audio_usb_q12(void) { return 4096u; }
static void app_audio_post(int32_t *out, uint32_t n) { (void)out; (void)n; }
static uint32_t app_audio_done(uint32_t all)
{
    uint32_t q8 = all / FM1_TICKS_PER_US * 256u / (HALF_FRAMES * 1000000u / 44100u);
    pop_cpu = q8 > pop_cpu ? q8 : pop_cpu - ((pop_cpu - q8) >> 6);
    return q8;
}
#include "audio.c"
#include "fm1_flash.h"
#include "storage_hw.c"
#include "ota.c"
#include "ota_hw.c"
static uint8_t pop_rec[SV_SIZE] POP_POOL;
static void pop_load(void) { if (flash_ok && !st_read(SV_AT, pop_rec, SV_SIZE)) sv_load(pop_rec); pop_eng_words(); }
static void pop_save(void)                              /* erased, written and read back; twice at most */
{
    uint8_t r[64];
    uint32_t tries, i, j;
    const int sure = ui_save == 2;
    ui_save = 0;
    if (!flash_ok || st_read(SV_AT, pop_rec, SV_SIZE)) { ui_saved(SAVED_BAD); return; }
    if (sv_what(pop_rec) == SV_OTHER && !sure) { ui_saved(SAVED_ASK); return; }
    sv_pack(pop_rec);
    for (tries = 0; tries < 2u; tries++) {
        fm1_wdt_feed();
        if (st_erase(SV_AT) || st_prog(SV_AT, pop_rec, SV_SIZE)) continue;
        for (i = 0; i < SV_SIZE; i += sizeof r) {
            if (st_read(SV_AT + i, r, sizeof r)) break;
            for (j = 0; j < sizeof r && r[j] == pop_rec[i + j]; j++) {}
            if (j < sizeof r) break;
        }
        if (i >= SV_SIZE) { ui_saved(SAVED_OK); return; }
    }
    ui_saved(SAVED_BAD);
}
static void app_boot_storage(void)                      /* what an interrupted update left */
{
    uint32_t f = irq_save(), jid = FL_FAR(fl_jedec_ram)();
    flash_ok = jid == 0x856014u || jid == 0xB36014u;
    irq_restore(f);
    if (flash_ok) ota_boot_cleanup();
}
static int app_flash_ok(void) { return flash_ok; }
#include "main.c"
