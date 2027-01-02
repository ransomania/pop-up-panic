# SPDX-License-Identifier: GPL-3.0-only
"""src/read.h: a computer voice, our own and in nobody's likeness, reads the last screen's message.
  pip install espeakng-loader numpy scipy && python3 tools/read.py      (only when the voice changes: read.h is kept in the repository.
  The speech program never says it quite the same way twice. Under 55000 bytes, or the FM-1 has no room for it)"""
import ctypes as C, espeakng_loader as e, numpy as np
from pathlib import Path
from scipy.signal import resample_poly
L = C.CDLL(str(e.get_library_path())); got = []
@C.CFUNCTYPE(C.c_int, C.POINTER(C.c_short), C.c_int, C.c_void_p)
def take(w, n, _):
    if w and n: got.append(np.ctypeslib.as_array(w, (n,)).copy())
    return 0
SR = L.espeak_Initialize(2, 0, str(e.get_data_path()).encode(), 0); L.espeak_SetSynthCallback(take); assert L.espeak_SetVoiceByName(b"en-us") == 0
for what, v in ((1, 150), (3, 30), (4, 90), (2, 100)): L.espeak_SetParameter(what, v, 0)      # speed, pitch, range, loudness
def say(t):
    got.clear(); b = t.encode(); L.espeak_Synth(b, len(b) + 1, 0, 1, 0, 1, None, None); L.espeak_Synchronize(); x = np.concatenate(got) / 32768
    i = np.where(abs(x) > .01)[0]; x = x[max(0, i[0] - 100):i[-1] + 400]
    w = np.convolve(abs(x), np.ones(2000) / 2000, "same"); x = x / (w + .35 * w.max()); return x / abs(x).max()      # every word about as loud
y = np.concatenate([say("Your P C has been destroyed."), np.zeros(int(.19 * SR)), say("Turn the F M one, off, and on."), np.zeros(200)])
q = np.round(np.clip(resample_poly(y, 11025, SR), -1, 1) * 127).astype(int)
Path(__file__).resolve().parent.parent.joinpath("src/read.h").write_text(f"""/* SPDX-License-Identifier: GPL-3.0-only
 * Made by tools/read.py: a computer voice (eSpeak NG) reads the last screen's message. 11025 a second, one byte each. */
#define NREAD {len(q)}
static const signed char READ[NREAD] = {{
""" + ",\n".join(",".join(map(str, q[i:i + 40])) for i in range(0, len(q), 40)) + "};\n")
