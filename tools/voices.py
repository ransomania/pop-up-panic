# SPDX-License-Identifier: GPL-3.0-only
"""src/voices.h: what the computer and the robot, FM-Bot, say. Our own voices, in nobody's likeness.
  pip install espeakng-loader numpy scipy && python3 tools/voices.py
Only when something they say changes: voices.h is kept in the repository. The speech program never says a thing quite the same
way twice, and the nope that is kept was picked by ear. Each is 11025 samples a second, packed to four bits each (IMA ADPCM)."""
import ctypes as C, numpy as np
from pathlib import Path

STEPS = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767]

def pack(q):
    """-127..127 to half-bytes, and what comes back out of them"""
    pre = k = 0; out = []; back = []
    for v in list(q) + [0] * (len(q) % 2):
        s = STEPS[k]; d = int(v) * 200 - pre; c = 8 if d < 0 else 0; d = abs(d); g = s >> 3
        for bit, part in ((4, s), (2, s >> 1), (1, s >> 2)):
            if d >= part: c |= bit; d -= part; g += part
        pre = max(-32768, min(32767, pre - g if c & 8 else pre + g)); k = max(0, min(88, k + (-1 if c & 7 < 4 else ((c & 7) - 3) * 2))); out.append(c); back.append(pre)
    return out, np.array(back)

def write(said):
    code = []; names = []
    for name, q in said:
        out, back = pack(q); names += [f"#define {name}_AT {len(code)}", f"#define {name}_END {len(code) + len(out)}"]; code += out
    b = [code[i] | code[i + 1] << 4 for i in range(0, len(code), 2)]
    Path(__file__).resolve().parent.parent.joinpath("src/voices.h").write_text("""/* SPDX-License-Identifier: GPL-3.0-only
 * Made by tools/voices.py, with eSpeak NG: the robot's nope, the last screen's message, and FM-Bot's hello. In half-bytes. */
""" + "\n".join(names) + f"\n#define NVOICES {len(b)}\nstatic const unsigned char VOICES[NVOICES] = {{\n" + ",\n".join(",".join(map(str, b[i:i + 40])) for i in range(0, len(b), 40))
        + f"}};\nstatic const short VSTEPS[{len(STEPS)}] = {{" + ",".join(map(str, STEPS)) + "};\n")
    return len(b)

def main():
    import espeakng_loader as e
    from scipy.signal import resample_poly
    L = C.CDLL(str(e.get_library_path())); got = []
    @C.CFUNCTYPE(C.c_int, C.POINTER(C.c_short), C.c_int, C.c_void_p)
    def take(w, n, _):
        if w and n: got.append(np.ctypeslib.as_array(w, (n,)).copy())
        return 0
    SR = L.espeak_Initialize(2, 0, str(e.get_data_path()).encode(), 0); L.espeak_SetSynthCallback(take); assert L.espeak_SetVoiceByName(b"en-us") == 0
    def raw(t, *how):                                           # speed, pitch, range
        for what, v in zip((1, 3, 4, 2), (*how, 100)): L.espeak_SetParameter(what, v, 0)
        got.clear(); b = t.encode(); L.espeak_Synth(b, len(b) + 1, 0, 1, 0, 1, None, None); L.espeak_Synchronize(); return np.concatenate(got) / 32768
    def level(x, n, k): w = np.convolve(abs(x), np.ones(n) / n, "same"); x = x / (w + k * w.max()); return x / abs(x).max()      # every word about as loud
    def say(*a): x = raw(*a); i = np.where(abs(x) > .01)[0]; return level(x[max(0, i[0] - 100):i[-1] + 400], 2000, .35)
    def robot(y): return np.sign(y) * abs(y) ** .8 * (.45 + .55 * (np.sin(2 * np.pi * 70 * np.arange(len(y)) / SR) > 0))      # 70 buzzes a second
    def done(y): y = resample_poly(np.concatenate([y, np.zeros(200)]), 11025, SR); return np.round(y / abs(y).max() * 127).astype(int)
    x = raw("nope!", 150, 45, 0); n = 220; r = np.array([np.sqrt((x[i:i + n] ** 2).mean()) for i in range(0, len(x) - n, n)])
    shut = [i for i in range(len(r) // 2, len(r)) if r[i] < .0015]; a, b = shut[0] * n, (shut[-1] + 1) * n      # the lips shut; then the p, far too quiet
    v, p = level(x[:a], 900, .25), x[b:][:int(.07 * SR)]; v[-300:] *= np.linspace(1, 0, 300); p = p * np.exp(-np.arange(len(p)) / (.025 * SR))
    print(write([("NOPE", done(robot(np.concatenate([v, np.zeros(int(.06 * SR)), p / abs(p).max() * .6])))),
                 ("READ", done(np.concatenate([say("Your P C has been destroyed.", 150, 30, 90), np.zeros(int(.19 * SR)), say("Turn the F M one, off, and on.", 150, 30, 90)]))),
                 ("HI", done(robot(say("Hi, I'm F M bot!", 160, 60, 0))))]), "bytes")

if __name__ == "__main__": main()
