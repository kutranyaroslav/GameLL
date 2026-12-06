#!/usr/bin/env python3
"""Synthesises the placeholder weapon and impact sounds in GameLL/Assets/Sounds/Weapons.

They are built from noise bursts, low thumps, metallic rings and short room tails,
with a few variants each so repeated shots do not sound identical (the .sound files
also randomise pitch). Replace any .wav with a real recording of the same name to
upgrade it; nothing else needs to change.

    python3 tools/generate_weapon_sounds.py
"""
import os
import wave

import numpy as np

RATE = 44100
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'GameLL', 'Assets', 'Sounds', 'Weapons')


def t(seconds):
    return np.arange(int(seconds * RATE)) / RATE


def noise(seconds, rng):
    return rng.uniform(-1.0, 1.0, int(seconds * RATE))


def lowpass(signal, cutoff):
    """One-pole low-pass filter."""
    alpha = 1.0 - np.exp(-2.0 * np.pi * cutoff / RATE)
    out = np.empty_like(signal)
    acc = 0.0
    for i, x in enumerate(signal):
        acc += alpha * (x - acc)
        out[i] = acc
    return out


def highpass(signal, cutoff):
    return signal - lowpass(signal, cutoff)


def envelope(length, attack, decay):
    time = np.arange(length) / RATE
    env = np.exp(-time / decay)
    attack_samples = max(1, int(attack * RATE))
    env[:attack_samples] *= np.linspace(0.0, 1.0, attack_samples)
    return env


def place(target, sound, at):
    start = int(at * RATE)
    end = min(len(target), start + len(sound))
    target[start:end] += sound[:end - start]


def gunshot(rng, length, crack_decay, body_decay, thump_hz, thump_decay, tail_decay, body_cutoff, brightness):
    out = np.zeros(int(length * RATE))
    size = len(out)
    crack = highpass(noise(length, rng), 2500) * envelope(size, 0.0002, crack_decay) * brightness
    body = lowpass(noise(length, rng), body_cutoff) * envelope(size, 0.0008, body_decay) * 2.2
    time = t(length)
    sweep = thump_hz * (1.0 + 0.8 * np.exp(-time / 0.01))  # pitch drops fast, like a real report
    thump = np.sin(2 * np.pi * np.cumsum(sweep) / RATE) * envelope(size, 0.001, thump_decay) * 0.9
    tail = lowpass(noise(length, rng), 900) * envelope(size, 0.02, tail_decay) * 0.35
    out += crack + body + thump + tail
    return out


def click(rng, length=0.05, ring_hz=3200, decay=0.006, level=0.7):
    size = int(length * RATE)
    time = t(length)
    ring = np.sin(2 * np.pi * ring_hz * time) * envelope(size, 0.0001, decay)
    tick = highpass(noise(length, rng), 4000) * envelope(size, 0.0001, decay * 0.5)
    return (ring * 0.6 + tick) * level


def slide(rng, length, cutoff=2200, level=0.35):
    size = int(length * RATE)
    shape = np.sin(np.linspace(0, np.pi, size)) ** 2
    return lowpass(highpass(noise(length, rng), 600), cutoff) * shape * level


def impact(rng, length, cutoff, decay, ring_hz=None, ring_level=0.0, thud_hz=None, thud_level=0.0):
    size = int(length * RATE)
    out = lowpass(noise(length, rng), cutoff) * envelope(size, 0.0002, decay) * 1.6
    time = t(length)
    if ring_hz:
        out += np.sin(2 * np.pi * ring_hz * time) * envelope(size, 0.0002, decay * 3) * ring_level
    if thud_hz:
        out += np.sin(2 * np.pi * thud_hz * time) * envelope(size, 0.001, decay * 2) * thud_level
    return out


def write(name, signal, peak=0.85):
    signal = signal - np.mean(signal)
    fade = min(len(signal), int(0.004 * RATE))
    signal[-fade:] *= np.linspace(1.0, 0.0, fade)
    signal = signal / (np.max(np.abs(signal)) or 1.0) * peak
    data = (signal * 32767).astype('<i2').tobytes()
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(RATE)
        out.writeframes(data)
    return name


def main():
    os.makedirs(OUT, exist_ok=True)
    rng = np.random.default_rng(1729)  # fixed seed: the same files every run
    names = []
    for i in range(3):
        names.append(write('PistolShot%d' % (i + 1), gunshot(rng, 0.55, 0.004, 0.035, 120 + 10 * i, 0.05, 0.16, 3200, 0.9)))
    for i in range(2):
        names.append(write('ShotgunShot%d' % (i + 1), gunshot(rng, 0.95, 0.006, 0.07, 72 + 6 * i, 0.09, 0.3, 2200, 0.7)))
    for i in range(3):
        names.append(write('SMGShot%d' % (i + 1), gunshot(rng, 0.24, 0.003, 0.018, 150 + 15 * i, 0.03, 0.07, 4200, 1.0),
                           peak=0.7))
    names.append(write('DryFire1', click(rng, 0.06, 3600, 0.005, 0.8)))

    reload = np.zeros(int(1.1 * RATE))
    place(reload, click(rng, 0.06, 2400, 0.008), 0.05)        # magazine out
    place(reload, slide(rng, 0.18, 1800, 0.25), 0.35)         # magazine in
    place(reload, click(rng, 0.06, 2800, 0.007), 0.53)
    place(reload, slide(rng, 0.12, 3000, 0.3), 0.85)          # slide racked
    place(reload, click(rng, 0.06, 3400, 0.006), 0.97)
    names.append(write('PistolReload1', reload, peak=0.6))

    shotgun_reload = np.zeros(int(2.0 * RATE))
    for k in range(3):                                        # shells pushed in
        place(shotgun_reload, click(rng, 0.07, 1900 + 150 * k, 0.012), 0.2 + 0.45 * k)
    place(shotgun_reload, slide(rng, 0.16, 1500, 0.4), 1.6)   # pump back...
    place(shotgun_reload, slide(rng, 0.12, 2000, 0.4), 1.78)  # ...and forward
    place(shotgun_reload, click(rng, 0.07, 2200, 0.01), 1.9)
    names.append(write('ShotgunReload1', shotgun_reload, peak=0.6))

    for i in range(2):
        names.append(write('ImpactStone%d' % (i + 1), impact(rng, 0.25, 5000, 0.018, 2600 + 300 * i, 0.15), peak=0.6))
        names.append(write('ImpactWood%d' % (i + 1), impact(rng, 0.25, 1800, 0.025, None, 0, 210 + 20 * i, 0.5), peak=0.6))
        names.append(write('ImpactMetal%d' % (i + 1), impact(rng, 0.45, 6000, 0.012, 1700 + 250 * i, 0.5), peak=0.55))
        names.append(write('ImpactFlesh%d' % (i + 1), impact(rng, 0.25, 900, 0.03, None, 0, 85 + 10 * i, 0.8), peak=0.6))
    for i in range(2):
        boom = gunshot(rng, 2.2, 0.008, 0.22 + 0.04 * i, 46 + 6 * i, 0.32, 0.9, 1400, 0.6)
        rumble = lowpass(noise(2.2, rng), 220) * envelope(len(boom), 0.05, 0.7) * 2.5
        names.append(write('GrenadeExplosion%d' % (i + 1), boom + rumble, peak=0.95))
        names.append(write('GrenadeBounce%d' % (i + 1), click(rng, 0.18, 2100 + 260 * i, 0.03, 0.6), peak=0.5))
    pin = np.zeros(int(0.45 * RATE))
    place(pin, click(rng, 0.06, 3000, 0.006), 0.02)            # pin pulled
    place(pin, click(rng, 0.3, 4300, 0.06, 0.4), 0.16)         # spoon flies off with a ping
    names.append(write('GrenadePin1', pin, peak=0.5))
    for i in range(2):                                         # melee swing: a rising, falling whoosh
        length = 0.32
        size = int(length * RATE)
        swell = np.sin(np.linspace(0, np.pi, size)) ** 3
        whoosh = lowpass(highpass(noise(length, rng), 500 + 150 * i), 2600 - 300 * i) * swell
        names.append(write('MeleeSwing%d' % (i + 1), whoosh, peak=0.45))
    print('wrote %d sounds to %s' % (len(names), os.path.normpath(OUT)))


if __name__ == '__main__':
    main()
