#!/bin/sh
# The whole instrument on a PC, with the compiler's own checks on; its screens go to build/screens.png if Pillow is there
set -e
cd "$(dirname "$0")"; mkdir -p build
${CC:-gcc} -std=c11 -O1 -g -Wall -Wextra -Wno-misleading-indentation -Wno-missing-field-initializers -Wno-sign-compare -fsanitize=address,undefined -fno-sanitize-recover -o build/test tests/test.c src/engine.c src/synth.c src/ui.c
./build/test
python3 - <<'P' || true
from PIL import Image
n=['start','empty','danger','crash','boot','edit','shape','words']
im=Image.new('RGB',(4*368,2*368),'#888')
for i,x in enumerate(n): im.paste(Image.open(f'build/{x}.ppm').resize((360,360),0),((i%4)*368,(i//4)*368))
im.save('build/screens.png')
P
