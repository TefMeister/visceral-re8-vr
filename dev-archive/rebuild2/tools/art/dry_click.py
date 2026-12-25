"""dry_click.py -- RE8-226: the empty click, made from nothing (no recording of anything): a hammer's two ticks as short metal rings.
    python dry_click.py <out.wav>        48 kHz, mono, 16 bit, about 0.13 s, peak -13 dB"""
import sys, wave
import numpy as np
SR, N = 48000, int(48000 * 0.135)
rng = np.random.default_rng(226)
def tick(at, gain, tones):
    out = np.zeros(N); i = int(at * SR); t = np.arange(N - i) / SR
    s = sum(a * np.sin(2 * np.pi * f * t + p) * np.exp(-t / d) for f, a, d, p in tones)
    s += 0.8 * np.convolve(rng.normal(size=t.size), [1, -0.9], "same") * np.exp(-t / 0.0011)      # the knock itself
    s += 0.5 * np.sin(2 * np.pi * 310 * t) * np.exp(-t / 0.006)                                   # the hand feels a weight behind it
    out[i:] = s * gain; return out
a = tick(0.002, 0.45, [(2350, .5, .006, 0), (4120, .4, .004, 1), (6900, .25, .002, 2)])
b = tick(0.047, 1.00, [(1780, .6, .011, 0), (3260, .5, .008, 1), (5480, .35, .005, 2), (8300, .2, .003, 3)])
y = a + b; y *= np.minimum(1, (N - np.arange(N)) / (0.01 * SR)); y *= 10 ** (-13 / 20) / np.abs(y).max()
with wave.open(sys.argv[1], "wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((y * 32767).astype("<i2").tobytes())
