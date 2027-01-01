#!/bin/sh
# The whole instrument on a PC, with the compiler's own checks on; its screens go to build/screens.png if Pillow is there
set -e
cd "$(dirname "$0")"; mkdir -p build
${CC:-gcc} -std=c11 -O1 -g -Wall -Wextra -Wno-misleading-indentation -Wno-missing-field-initializers -Wno-sign-compare -fsanitize=address,undefined -fno-sanitize-recover -o build/test tests/test.c src/engine.c src/synth.c src/save.c src/ui.c -lm
./build/test
python3 - <<'P' || true
from PIL import Image
n=['start','empty','danger','crash','boot','edit','shape','words']
im=Image.new('RGB',(4*488,2*488),'#888')
for i,x in enumerate(n): im.paste(Image.open(f'build/{x}.ppm').resize((480,480),0),((i%4)*488,(i//4)*488))
im.save('build/screens.png')
P
