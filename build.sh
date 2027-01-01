#!/bin/sh
# The simulator in build/site/index.html: the instrument as WebAssembly in one page (clang and wasm-ld)
set -e
cd "$(dirname "$0")"; mkdir -p build/site
clang --target=wasm32 -std=c11 -O2 -ffreestanding -nostdlib -Wall -Wno-misleading-indentation -Wno-missing-field-initializers \
  -Wl,--no-entry -Wl,-z,stack-size=32768 -o build/pop.wasm src/engine.c src/synth.c src/save.c src/ui.c src/web.c
python3 - <<'P'
import base64
w = base64.b64encode(open("build/pop.wasm", "rb").read()).decode()
open("build/site/index.html", "w").write(open("web/sim.html").read().replace("@@WASM@@", w).replace("@@SHELL@@", open("web/shell.js").read()).replace("@@RECORD@@", open("web/record.js").read()))
P
ls -l build/pop.wasm build/site/index.html
