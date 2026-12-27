#!/usr/bin/env python3
"""Generate SHONEN OVERDRIVE's texture and audio assets (deterministic).

Output:
  assets/textures/*.jpg|webp   high-resolution (2048px) procedural textures
  assets/audio/*.wav           44.1 kHz sound effects + a 96 s looping BGM bed

Run:  python3 tools/gen_assets.py     (needs: pip install pillow numpy)
Everything here is original, synthesized content - no third-party audio/art.
"""
import os
import wave
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
TEX = os.path.join(ROOT, 'assets', 'textures')
AUD = os.path.join(ROOT, 'assets', 'audio')
SR = 44100
rng = np.random.default_rng(20261226)


def ensure(d):
    os.makedirs(d, exist_ok=True)


# ----------------------------------------------------------------- textures
def tile_noise(h, w, beta=2.0, seed=None):
    """Seamlessly tileable fractal noise in [0,1] (1/f^beta spectrum via FFT)."""
    r = np.random.default_rng(seed) if seed is not None else rng
    white = r.standard_normal((h, w))
    fy = np.fft.fftfreq(h)[:, None]
    fx = np.fft.fftfreq(w)[None, :]
    f = np.sqrt(fx * fx + fy * fy)
    f[0, 0] = 1.0
    spec = np.fft.fft2(white) / (f ** beta)
    spec[0, 0] = 0
    n = np.real(np.fft.ifft2(spec))
    n -= n.min()
    return n / (n.max() + 1e-9)


def save_jpg(arr, name, q=90):
    Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), 'RGB').save(
        os.path.join(TEX, name), 'JPEG', quality=q, optimize=True, progressive=True)


def make_asphalt():
    S = 2048
    n1 = tile_noise(S, S, 2.2, seed=1)
    n2 = tile_noise(S, S, 1.2, seed=2)   # grit
    speck = (rng.random((S, S)) < 0.004).astype(float)
    base = np.array([58, 58, 68], float)
    lum = 0.75 + 0.35 * n1 + 0.25 * (n2 - 0.5) + 0.6 * speck
    img = base[None, None, :] * lum[..., None]
    # wet sheen streaks (lighter, cool) along the vertical direction
    streak = tile_noise(S, S, 3.0, seed=3)
    img += (np.clip(streak - 0.6, 0, 1) * 120)[..., None] * np.array([0.5, 0.6, 0.9])
    # crosswalk: white bars across the lane, yellow edge lines
    for x in range(120, S, 240):
        img[400:760, x:x + 140] = [228, 228, 235]
    img[:, :44] = [250, 204, 21]
    img[:, S - 44:] = [250, 204, 21]
    img[S // 2 - 10:S // 2 + 10, :] = img[S // 2 - 10:S // 2 + 10, :] * 0.6 + np.array([120, 120, 60]) * 0.4
    save_jpg(img, 'asphalt.jpg')


def make_facade(name, wall):
    """Lit-window facade tile. `wall` = base RGB of the building wall."""
    S = 2048
    img = np.zeros((S, S, 3), float)
    img[:] = np.array(wall, float)
    img *= (0.85 + 0.3 * tile_noise(S, S, 1.6, seed=hash(name) % 997))[..., None]
    cell = 128
    for y in range(40, S - 40, cell):
        for x in range(40, S - 40, cell):
            r = rng.random()
            if r < 0.42:   # lit window: warm / cool / pink
                c = [(255, 217, 122), (165, 243, 252), (255, 140, 200)][int(rng.integers(3))]
                k = 0.7 + 0.5 * rng.random()
                col = np.array(c, float) * k
            else:
                col = np.array([24, 20, 48], float)
            img[y:y + 84, x:x + 84] = col
            # frame / mullion
            img[y + 84:y + 88, x:x + 84] = img[y + 84:y + 88, x:x + 84] * 0.3
    save_jpg(img, name + '.jpg')


def make_sky():
    W, H = 1024, 2048
    t = np.linspace(0, 1, H)[:, None]
    stops = [(0.0, (30, 16, 64)), (0.45, (109, 40, 217)), (0.72, (255, 122, 60)), (1.0, (255, 195, 122))]
    col = np.zeros((H, 3))
    for (a, ca), (b, cb) in zip(stops[:-1], stops[1:]):
        m = (t[:, 0] >= a) & (t[:, 0] <= b)
        u = ((t[m, 0] - a) / (b - a))[:, None]
        col[m] = np.array(ca) * (1 - u) + np.array(cb) * u
    img = np.repeat(col[:, None, :], W, axis=1)
    img *= (0.94 + 0.12 * tile_noise(H, W, 2.5, seed=9))[..., None]
    # stars in the upper sky
    stars = rng.random((H, W)) < 0.0009
    stars[H // 3:] = False
    img[stars] = [255, 240, 255]
    save_jpg(img, 'sky.jpg', q=88)


def make_glow():
    S = 512
    yy, xx = np.mgrid[0:S, 0:S]
    d = np.sqrt((xx - S / 2) ** 2 + (yy - S / 2) ** 2) / (S / 2)
    a = np.clip(1 - d, 0, 1) ** 2.2
    core = np.clip(1 - d * 3.2, 0, 1) ** 1.5
    rgb = np.stack([255 * np.ones_like(a), 190 + 60 * core, 110 + 120 * core], -1)
    rgba = np.dstack([np.clip(rgb, 0, 255), np.clip(a * 255, 0, 255)]).astype(np.uint8)
    Image.fromarray(rgba, 'RGBA').save(os.path.join(TEX, 'glow.webp'), 'WEBP', quality=92)


def make_cloud():
    S = 1024
    yy, xx = np.mgrid[0:S, 0:S] / S
    n = tile_noise(S, S, 1.8, seed=5)
    # soft blob falloff from a horizontal band
    band = np.exp(-((yy - 0.5) / 0.22) ** 2) * np.exp(-((xx - 0.5) / 0.42) ** 2)
    a = np.clip((n * 1.2 + band * 0.9 - 0.45) * 1.6, 0, 1) * band * 1.6
    a = np.clip(a, 0, 1)
    rgb = np.stack([255 * np.ones_like(a), 180 + 40 * n, 200 + 30 * n], -1)
    rgba = np.dstack([np.clip(rgb, 0, 255), np.clip(a * 255, 0, 255)]).astype(np.uint8)
    Image.fromarray(rgba, 'RGBA').save(os.path.join(TEX, 'cloud.webp'), 'WEBP', quality=88)


# -------------------------------------------------------------------- audio
def t_of(dur):
    return np.arange(int(SR * dur)) / SR


def env(n, a=0.005, d=0.2, s=0.0, r=0.1):
    """ADSR-ish envelope over n samples (times in seconds, approximate)."""
    e = np.ones(n)
    na, nd, nr = int(a * SR), int(d * SR), int(r * SR)
    if na: e[:na] = np.linspace(0, 1, na)
    if nd: e[na:na + nd] = np.linspace(1, 1 - (1 - s) * 0.5, min(nd, n - na))[:max(0, min(nd, n - na))]
    if nr: e[-nr:] *= np.linspace(1, 0, nr)
    return e


def sweep(f0, f1, dur, shape='sine'):
    t = t_of(dur)
    f = np.linspace(f0, f1, len(t))
    ph = 2 * np.pi * np.cumsum(f) / SR
    if shape == 'saw':
        return 2 * (ph / (2 * np.pi) % 1) - 1
    if shape == 'square':
        return np.sign(np.sin(ph))
    return np.sin(ph)


def noise(dur):
    return rng.uniform(-1, 1, int(SR * dur))


def lowpass(x, cutoff):
    # simple one-pole filter via FFT-free recursive smoothing (vectorized with cumsum trick is complex;
    # use a short FIR moving average for a mild cutoff)
    k = max(1, int(SR / (2 * cutoff)))
    return np.convolve(x, np.ones(k) / k, mode='same')


def bandpass_sweep(dur, f0, f1, q_len=0.01):
    x = noise(dur)
    t = t_of(dur)
    fc = np.linspace(f0, f1, len(t))
    out = np.zeros_like(x)
    # windowed-sinc-free approximation: modulate noise with chirp-tracked envelope
    k = max(1, int(SR * q_len))
    out = np.convolve(x, np.ones(k) / k, mode='same')
    return out * (0.6 + 0.4 * np.sin(2 * np.pi * fc * t / (SR / 60)) ** 2)


def norm(x, peak=0.8):
    m = np.max(np.abs(x)) + 1e-9
    return x / m * peak


def sfx_hit():
    d = 0.28; t = t_of(d)
    thump = sweep(180, 45, d) * np.exp(-t * 14)
    crack = noise(d) * np.exp(-t * 60)
    return norm(0.7 * thump + 0.5 * crack)


def sfx_slash():
    d = 0.32; t = t_of(d)
    w = bandpass_sweep(d, 3500, 900, 0.004) * np.sin(np.pi * np.clip(t / d, 0, 1)) ** 1.5
    return norm(w)


def sfx_boom():
    d = 0.9; t = t_of(d)
    sub = sweep(120, 28, d) * np.exp(-t * 4.5)
    crackle = lowpass(noise(d), 1200) * np.exp(-t * 6)
    return norm(0.9 * sub + 0.4 * crackle)


def sfx_cast():
    d = 0.45; t = t_of(d)
    tone = sweep(420, 1400, d) * np.sin(np.pi * np.clip(t / d, 0, 1))
    shimmer = sweep(840, 2800, d) * 0.3 * np.exp(-t * 5)
    return norm(tone + shimmer)


def sfx_beam():
    d = 1.0; t = t_of(d)
    trem = 0.7 + 0.3 * np.sin(2 * np.pi * 14 * t)
    tone = sweep(92, 88, d, 'saw') * 0.6 + sweep(184, 176, d, 'sine') * 0.4
    hiss = lowpass(noise(d), 3000) * 0.25
    return norm((tone + hiss) * trem * env(len(t), 0.05, 0.1, 0.9, 0.2))


def sfx_block():
    d = 0.4; t = t_of(d)
    partials = [523, 1117, 1733, 2589]
    clang = sum(np.sin(2 * np.pi * f * t) * np.exp(-t * (8 + i * 3)) for i, f in enumerate(partials))
    return norm(clang + noise(d) * np.exp(-t * 80) * 0.4)


def sfx_dash():
    d = 0.35; t = t_of(d)
    w = bandpass_sweep(d, 600, 2600, 0.006) * np.sin(np.pi * np.clip(t / d, 0, 1))
    return norm(w)


def sfx_tele():
    d = 0.55; t = t_of(d)
    tone = sweep(900, 300, d) * np.exp(-t * 3)
    echo = np.concatenate([np.zeros(int(0.12 * SR)), tone])[:len(t)] * 0.5
    return norm(tone + echo)


def sfx_roar():
    d = 1.2; t = t_of(d)
    vib = np.sin(2 * np.pi * 6 * t) * 6
    f = 70 + vib
    ph = 2 * np.pi * np.cumsum(f) / SR
    growl = 2 * ((ph / (2 * np.pi)) % 1) - 1
    grit = lowpass(noise(d), 500) * 0.5
    return norm((growl * 0.7 + grit) * env(len(t), 0.1, 0.3, 0.8, 0.4))


def sfx_ult():
    d = 1.5; t = t_of(d)
    rise = sweep(260, 1040, d) * np.clip(t / d, 0, 1) ** 2
    boom = sweep(90, 35, d) * np.exp(-np.maximum(t - 0.8, 0) * 5)
    shimmer = sum(np.sin(2 * np.pi * f * t) for f in (1320, 1760, 2640)) * 0.1 * np.clip(t / d, 0, 1)
    return norm(0.7 * rise + 0.8 * boom + shimmer)


def sfx_heal():
    d = 0.7; out = np.zeros(int(SR * d))
    for i, f in enumerate([523.25, 659.25, 783.99, 1046.5]):
        s = int(i * 0.09 * SR); tt = t_of(0.45)
        note = np.sin(2 * np.pi * f * tt) * np.exp(-tt * 7)
        out[s:s + len(note)] += note[:len(out) - s]
    return norm(out)


def sfx_charge():
    d = 0.9; t = t_of(d)
    f = np.linspace(200, 620, len(t))
    tone = np.sin(2 * np.pi * np.cumsum(f) / SR) * (0.4 + 0.6 * np.clip(t / d, 0, 1))
    hiss = lowpass(noise(d), 2500) * np.clip(t / d, 0, 1) * 0.4
    return norm(tone + hiss)


def sfx_fire():
    d = 0.45; t = t_of(d)
    crackle = lowpass(noise(d), 4000) * (rng.random(len(t)) < 0.2) * np.exp(-t * 10)
    whoosh = lowpass(noise(d), 900) * np.exp(-t * 4)
    return norm(crackle + whoosh + 0.2 * sweep(260, 120, d) * np.exp(-t * 8))


def bgm_loop():
    """96 s seamless loop: four 8-bar chords (Am - F - C - G) at 80 BPM, stereo."""
    beat = 60.0 / 80.0
    chord_beats = 32                      # 8 bars of 4 beats
    chord_len = chord_beats * beat        # 24 s per chord
    total = 4 * chord_len                 # 96 s loop
    N = int(SR * total)
    L = np.zeros(N); R = np.zeros(N)
    chords = [(220.0, 261.63, 329.63), (174.61, 220.0, 261.63),
              (261.63, 329.63, 392.0), (196.0, 246.94, 293.66)]

    # 1) detuned pad per chord, faded at chord edges
    for ci, notes in enumerate(chords):
        s0 = int(ci * chord_len * SR)
        n = int(chord_len * SR)
        t = np.arange(n) / SR
        pad = np.zeros(n)
        for f in notes:
            for det in (-1.2, 1.2):
                pad += sweep(f + det, f + det, n / SR, 'saw') * 0.03
        pad = lowpass(pad, 900) * np.minimum(1, t / 0.8) * np.minimum(1, (chord_len - t) / 0.8)
        L[s0:s0 + n] += pad
        R[s0:s0 + n] += pad * 0.95

    # 2) plucked 8th-note arpeggio, panned alternately, following the chords
    step = beat / 2
    nn = int(0.5 * SR)
    tt = np.arange(nn) / SR
    for k in range(int(total / step)):
        s0 = int(k * step * SR)
        if s0 + nn > N:
            break
        ci = min(3, int((k * step) // chord_len))
        f = chords[ci][k % 3] * 2
        pl = (np.sin(2 * np.pi * f * tt) + 0.3 * np.sin(4 * np.pi * f * tt)) * np.exp(-tt * 9) * 0.05
        pan = 0.35 if k % 2 else 0.65
        L[s0:s0 + nn] += pl * (1 - pan)
        R[s0:s0 + nn] += pl * pan

    # 3) soft kick on beats 1 & 3, closed hat on every offbeat
    kn = int(0.25 * SR)
    kt = np.arange(kn) / SR
    kick = np.sin(2 * np.pi * (55 + 90 * np.exp(-kt * 30)) * kt) * np.exp(-kt * 14) * 0.25
    hn = int(0.05 * SR)
    hat = noise(0.05) * np.exp(-np.arange(hn) / SR * 90) * 0.04
    for b in range(int(total / beat)):
        s0 = int(b * beat * SR)
        if b % 2 == 0 and s0 + kn <= N:
            L[s0:s0 + kn] += kick; R[s0:s0 + kn] += kick
        h0 = int((b + 0.5) * beat * SR)
        if h0 + hn <= N:
            L[h0:h0 + hn] += hat; R[h0:h0 + hn] += hat * 0.8

    stereo = np.stack([L, R], -1)
    return stereo / (np.max(np.abs(stereo)) + 1e-9) * 0.55


def write_wav(path, data, stereo=False):
    if stereo:
        ints = np.clip(data * 32767, -32768, 32767).astype('<i2')
        nch = 2
    else:
        ints = np.clip(data * 32767, -32768, 32767).astype('<i2')
        nch = 1
    with wave.open(path, 'wb') as w:
        w.setnchannels(nch)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(ints.tobytes())


def main():
    ensure(TEX); ensure(AUD)
    print('textures...')
    make_asphalt()
    make_facade('facade_plum', (92, 58, 110))
    make_facade('facade_indigo', (58, 52, 104))
    make_facade('facade_violet', (78, 44, 92))
    make_sky()
    make_glow()
    make_cloud()
    print('sfx...')
    sfx = {
        'hit': sfx_hit, 'slash': sfx_slash, 'boom': sfx_boom, 'cast': sfx_cast,
        'beam': sfx_beam, 'block': sfx_block, 'dash': sfx_dash, 'tele': sfx_tele,
        'roar': sfx_roar, 'ult': sfx_ult, 'heal': sfx_heal, 'charge': sfx_charge, 'fire': sfx_fire,
    }
    for name, fn in sfx.items():
        write_wav(os.path.join(AUD, name + '.wav'), fn())
    print('bgm...')
    write_wav(os.path.join(AUD, 'bgm_loop.wav'), bgm_loop(), stereo=True)
    print('done')


if __name__ == '__main__':
    main()
