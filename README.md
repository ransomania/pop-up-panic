# Pop-up Panic

A silly groovebox for the M-VAVE FM-1. Every pop-up window is part of the tune, and they open by themselves. Close
them, or let them pile up until the whole thing crashes, on the beat, and turns itself off and on again.

**[Play it in your browser](https://ransomania.github.io/pop-up-panic/sim/)** · **[Install it on an FM-1](https://ransomania.github.io/pop-up-panic/install/)**

It is a music toy. It contains no virus and does nothing to your computer.

**State:** runs in the browser, and there is a test build for the FM-1, which has run on a real one. SAVE keeps the pop-ups on it.

## What is here

| Where | What |
| --- | --- |
| `src/engine.c` | The sequencer: what opens, what plays, when it crashes. The 16 pop-ups it starts with |
| `src/synth.c` | The 16 sounds |
| `src/ui.c`, `src/font.h` | The FM-1's keys, knobs and screen, and the lettering |
| `src/web.c`, `web/` | The browser's side: the same `src/` as WebAssembly, in a drawing of the FM-1 |
| `app/` | The FM-1's side |
| `tests/` | The instrument alone, the whole firmware on a PC, the page in a real browser |

`src/` is portable C11: no maths library, no `malloc`, no 64-bit division, so it can go on the FM-1's chip.

    ./test.sh                     # the instrument, with random hands
    ./build.sh                    # the simulator: build/site/index.html
    python3 tests/page_test.py    # the simulator in a browser (needs Playwright)

## On the FM-1

`app/` puts the same `src/` on the FM-1, on [Tessera](https://github.com/Rastapopolix/tessera)'s platform at a fixed commit.
What is on `main` is on [the site](https://ransomania.github.io/pop-up-panic/install/), to install from Chrome or Edge.
**A push to `main` goes live**, so work on a branch. Each branch's build is under **Actions**, the newest run, **pop-up-panic** at
the foot: in that zip, `install-pop-up-panic.html` holds the build and installs it.

- Identity FM-1_767 (P-O-P on a phone's keys), USB 0x0D01.
- SAVE keeps the 16 pop-ups and the knobs in one flash sector, 0xF9000 (`src/save.c`), once the tune is stopped. Reel, Insular,
  Rinse, Strofa and one copy of Tessera MIDI's project 4 use that sector too, so it asks before it replaces anything that isn't
  ours. There is no second copy: a power cut during a save can lose it. It writes nowhere else but an update; `tests/app_test.c` checks that.
- OCT- and OCT+ held for five seconds: update mode. OCT- held alone while switching on: the way back if it won't start.
- GLO shows the build's number and how busy the sound is.
- `./firmware.sh` builds it on a Linux PC with JieLi's toolchain.

## Licence and credits

GPL-3.0-only (`LICENSE`). The drawing of the FM-1 (`web/shell.js`) and the recorder (`web/record.js`) are by Theo Dainis, after Felucca's page by Leo
Kuroshita. The FM-1's side runs on Tessera's platform (Theo Dainis), which grew from Melodee by Kerem Kilic (keremimo) and
Felucca by Leo Kuroshita (Hügelton Instruments); the installer (`web/fm1ota.js`, `web/fm1pkg.js`) is theirs too. The letters on the FM-1's screen (`src/font.h`) are made from
Liberation Serif Bold by Red Hat (SIL OFL 1.1), which has the shapes of Times New Roman, and Carlito by tyPoland Lukasz
Dziedzic (SIL OFL 1.1), which has Calibri's. The voices (`src/nope.h`, `src/read.h`) are made with eSpeak NG (GPL-3.0). The pages use the reader's own Times New Roman, or Tinos.
M-VAVE has no part in this project.
