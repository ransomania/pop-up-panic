# SPDX-License-Identifier: GPL-3.0-only
"""src/nope.h: a robot says "nope".
  pip install espeakng-loader numpy scipy && python3 tools/nope.py      (only when the voice changes: nope.h is kept in the repository.
  The speech program never says it quite the same way twice: the one kept is the one that was picked by ear)"""
import ctypes as C, espeakng_loader as e, numpy as np
from pathlib import Path
from scipy.signal import resample_poly
L = C.CDLL(str(e.get_library_path())); got = []
@C.CFUNCTYPE(C.c_int, C.POINTER(C.c_short), C.c_int, C.c_void_p)
def take(w, n, _):
    if w and n: got.append(np.ctypeslib.as_array(w, (n,)).copy())
    return 0
SR = L.espeak_Initialize(2, 0, str(e.get_data_path()).encode(), 0); L.espeak_SetSynthCallback(take); assert L.espeak_SetVoiceByName(b"en-us") == 0
for what, v in ((1, 150), (3, 45), (4, 0), (2, 100)): L.espeak_SetParameter(what, v, 0)      # speed, pitch, range, loudness
L.espeak_Synth(b"nope!", 6, 0, 1, 0, 1, None, None); L.espeak_Synchronize(); x = np.concatenate(got) / 32768
n = 220; r = np.array([np.sqrt((x[i:i + n] ** 2).mean()) for i in range(0, len(x) - n, n)])
shut = [i for i in range(len(r) // 2, len(r)) if r[i] < .0015]; a, b = shut[0] * n, (shut[-1] + 1) * n      # the lips shut; then the p, far too quiet
v, p = x[:a], x[b:][:int(.07 * SR)]
w = np.convolve(abs(v), np.ones(900) / 900, "same"); v = v / (w + .25 * w.max()); v /= abs(v).max(); v[-300:] *= np.linspace(1, 0, 300)
p = p * np.exp(-np.arange(len(p)) / (.025 * SR)); p = p / abs(p).max() * .6
y = np.concatenate([v, np.zeros(int(.06 * SR)), p])
y = np.sign(y) * abs(y) ** .8 * (.45 + .55 * (np.sin(2 * np.pi * 70 * np.arange(len(y)) / SR) > 0))      # the robot: 70 buzzes a second
y = resample_poly(y, 11025, SR); q = np.round(y / abs(y).max() * 127).astype(int)
Path(__file__).resolve().parent.parent.joinpath("src/nope.h").write_text(f"""/* SPDX-License-Identifier: GPL-3.0-only
 * Made by tools/nope.py: a robot (eSpeak NG, and a buzz) says "nope", and the p at the end is made to pop. 11025 a second, one byte each. */
#define NNOPE {len(q)}
static const signed char NOPE[NNOPE] = {{
""" + ",\n".join(",".join(map(str, q[i:i + 40])) for i in range(0, len(q), 40)) + "};\n")
