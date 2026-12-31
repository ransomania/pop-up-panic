# Pop-up Panic

A silly groovebox for the M-VAVE FM-1. Every pop-up window is part of the tune, and they open by themselves. Close
them, or let them pile up until the whole thing crashes, on the beat, and turns itself off and on again.

It is a music toy. It contains no virus and does nothing to your computer.

**State:** runs in the browser. There is no build for a real FM-1 yet.

## What is here

| Where | What |
| --- | --- |
| `src/engine.c` | The sequencer: what opens, what plays, when it crashes. The 16 pop-ups it starts with |
| `src/synth.c` | The 16 sounds |
| `src/ui.c`, `src/font.h` | The FM-1's keys, knobs and screen, and the lettering |
| `src/web.c`, `web/` | The browser's side: the same `src/` as WebAssembly, in a drawing of the FM-1 |
| `tests/` | The instrument alone, then the page in a real browser |

`src/` is portable C11: no maths library, no `malloc`, no 64-bit division, so it can go on the FM-1's chip.

    ./test.sh                     # the instrument, with random hands
    ./build.sh                    # the simulator: build/site/index.html
    python3 tests/page_test.py    # the simulator in a browser (needs Playwright)

## Before it goes on an FM-1

- `app/`: the FM-1's side. The sound runs in an interrupt there, so the panel must ask it for changes through a queue.
- Its own firmware identity and USB number. FM-1_767 (P-O-P) looked free on 31 December 2026; check again.
- Measure the sound engine: up to 24 voices, on one core.
- Saving. The FM-1's save space is shared with other firmwares, so ask before replacing what is there.

## Licence and credits

GPL-3.0-only (`LICENSE`). The drawing of the FM-1 (`web/shell.js`) is by Theo Dainis, after Felucca's page by Leo
Kuroshita. The page uses the fonts Silkscreen, Atkinson Hyperlegible and DotGothic16 (SIL OFL) from Google Fonts.
M-VAVE has no part in this project.
