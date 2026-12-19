"""Rebuild the sound effects with Python 3, NumPy and SciPy.

All sources are deterministic noise, modelled impacts, airflow and vibration.
Run offline from anywhere. The game only reads the WAV files.
"""
from pathlib import Path
import numpy as np
from scipy import signal
from scipy.io.wavfile import write

ROOT = Path(__file__).resolve().parent.parent / 'samples'
RATE = 44100
rng = np.random.default_rng(87391)
rand = rng.uniform
TAU = np.pi * 2


def time(seconds):
    return np.arange(round(seconds * RATE)) / RATE


def rms(x):
    return np.sqrt(np.mean(x * x) + 1e-15)


def put(buffer, at, x, amp=1):
    offset = round(at * RATE)
    n = min(len(x), len(buffer) - offset)
    if n > 0:
        buffer[offset:offset + n] += x[:n] * amp


def band(x, lo, hi):
    sos = signal.butter(3, [lo, hi], btype='bandpass', fs=RATE, output='sos')
    return signal.sosfilt(sos, x)


def noise(t, lo, hi):
    x = band(rng.standard_normal(len(t)), lo, hi)
    return x / rms(x)


def env(t, attack, decay):
    return -np.expm1(-t / attack) * np.exp(-t / decay)


def swell(t, at, rise, fall):
    return np.exp(-np.square((t - at) / np.where(t < at, rise, fall)))


def drift(t, speed):
    keys = np.arange(0, t[-1] + 2 / speed, 1 / speed)
    return np.interp(t, keys, rand(-1, 1, len(keys)))


def vibrate(hz):
    return np.sin(TAU * np.cumsum(hz) / RATE)


def rumble(t, base, decay):
    pitch = base * (1.0 + 2.6 * np.exp(-t / .019) + .5 * np.exp(-t / .12))
    return (vibrate(pitch) + .25 * noise(t, 55, 200)) * env(t, .002, decay)


def crack(t, pitch=1):
    return (noise(t, 450*pitch, 7800) * env(t, .0002, .008)
            + noise(t, 100*pitch, 750*pitch) * env(t, .0005, .029))


def metal(t, size, decay, bronze=False):
    # Inharmonic flexural modes from the struck point to the rim.
    modes = [1, 1.93, 2.38, 3.02, 4.04, 5.43, 6.82, 8.96, 11.4, 13.7] if bronze else [
        1, 1.42, 2.34, 2.78, 4.09, 5.13, 6.5, 8.87, 10.4, 11.01, 13.8, 15.92]
    x = np.zeros_like(t)
    for i, mode in enumerate(modes):
        hz = size * mode * rand(.98, 1.02)
        if hz >= 11300:
            break
        tail = decay * rand(.48, 1.12) / (1 + mode * .11)
        gain = rand(.52, 1.0) / np.sqrt(mode)
        phase = TAU * hz * t + rand(0, TAU)
        ring = np.sin(phase) + .46 * np.sin(phase + TAU * t * rand(2.5, 8.4))
        x += ring * gain * env(t, .0016, tail)
    return x


def shards(x, at, span, count, amp, pitch=1):
    for _ in range(count):
        u = rand(0, 1) ** 1.8
        t = time(rand(.025, .17))
        hz = rand(670, 4000) * pitch
        chip = metal(t, hz, rand(.012, .05)) + crack(t, 1.4) * .38
        put(x, at + span * u, chip, amp * rand(.22, 1.) * (1 - u * .82))


def air(t, at, rise, fall, depth=1.0):
    # The blade comes close, then the wake passes the listener.
    gust = noise(t, 85*depth, 510*depth) * swell(t, at, rise, fall)
    edge = noise(t, 900*depth, 6300*depth) * swell(t, at*.88, rise*.76, fall*.5)
    whine = vibrate(depth * (740 - 400 * np.tanh((t-at) / fall) + 53 * drift(t, 90)))
    return (gust + edge * .43 + whine * .34 * swell(t, at, rise*.5, fall*.8)) * (
        1.0 + .24 * drift(t, 61))


def growl(t, size, length):
    # An irregular glottal pulse train through three broad vocal resonances.
    f = size * (1.05 + .34 * swell(t, length*.23, length*.17, length*.21)
                - .42*t/length + .099 * drift(t, 37) + .05 * drift(t, 205))
    source = np.tanh(4.2 * vibrate(f) + vibrate(f*.523) + .21 * rng.normal(size=len(t)))
    body = np.zeros_like(t)
    for lo, hi, amp in [(53, 240, .85), (315, 690, .87), (890, 1280, .39), (1420, 2880, .18)]:
        v = band(source, lo, hi)
        body += v * amp / rms(v)
    return body * (1 + .3 * drift(t, 46)) * swell(t, .22*length, .18*length, .42*length)


def bubbles(buffer, at, span, count, amp):
    for _ in range(count):
        t = time(.118)
        hz = rand(340, 1680) * (1 - .4 * np.exp(-t/.012) + .03 * drift(t, 99))
        put(buffer, at + span * rand(0, 1), vibrate(hz) * env(t, .0018, .017), amp * rand(.18, 1))


def stone_room(x, wet):
    # Early wall reflections followed by a diffuse, dark tail.
    t = time(1.6)
    tail = noise(t, 130, 5300) * env(t, .045, .205) + .67 * noise(t, 60, 580) * env(t, .05, .33)
    tail[:round(.024*RATE)] = 0
    impulse = tail / np.linalg.norm(tail)
    for at, vol in [(.019, -.42), (.036, .51), (.057, .37), (.094, -.29)]:
        impulse[round(at*RATE)] = vol
    reflected = signal.oaconvolve(x, impulse)[:len(x)]
    return x + reflected * (wet * rms(x) / rms(reflected))


def save(name, x, wet=.30):
    x = band(x, 35, 11800)
    x = stone_room(x, wet)
    # Soft peak limiting keeps short contacts audible on laptop speakers.
    target = np.quantile(np.abs(x), .998)
    x = np.tanh(1.28 * x / target)
    x *= .83 / np.max(np.abs(x))
    end = round(RATE * min(.086, .24*len(x)/RATE))
    x[-end:] *= .5 + .5*np.cos(np.linspace(0, np.pi, end))
    x[:24] *= np.linspace(0, 1, 24)
    write(ROOT / f'{name}.wav', RATE, np.rint(x * 32767).astype('<i2'))


def combat():
    for i in range(3):
        t = time(.52)
        blade = air(t, rand(.068, .11), .052, .095, rand(.94, 1.27))
        blade += .9 * rumble(t, 86, .07) + .39 * metal(t, rand(580, 940), .081)
        save(f'swing{i}', blade, .26)

        t = time(.67)
        impact = 2.0 * crack(t) + 2.7 * rumble(t, rand(80, 105), .081)
        impact += .84 * noise(t, 160, 1900) * env(t, .007, .046)
        impact += .72 * metal(t, rand(305, 445), .151)
        shards(impact, .014, .12, 8, .35)
        save(f'hit{i}', impact, .29)

        t = time(.39)
        boot = 1.4 * rumble(t, rand(98, 126), .031) + .41 * crack(t, .4)
        boot += noise(t, 250, 1880) * env(t, .006, .041)
        put(boot, rand(.044, .072), crack(t, .61), .26)
        shards(boot, .024, .124, 4, .14, .58)
        save(f'step{i}', boot, .21)

    for i in range(2):
        t = time(.78)
        hurt = rumble(t, 55, .117) + .42 * crack(t) + .9 * growl(t, rand(90, 133), .32)
        put(hurt, .031, metal(t, rand(200, 300), .079), .35)
        save(f'hurt{i}', hurt, .28)
        t = time(1.12)
        recoil = metal(t, rand(674, 750), .371) + metal(t, rand(210, 256), .23)
        recoil += 1.2*crack(t, 1.57) + 2.8*rumble(t, 107, .074)
        shards(recoil, .011, .189, 15, .31)
        save(f'parry{i}', recoil, .47)

    t = time(.9)
    heavy = air(t, .185, .117, .158, .63) + .42 * metal(t, 235, .15)
    put(heavy, .119, rumble(t, 51, .127), 1.48)
    shards(heavy, .002, .083, 5, .17, .61)
    save('heavy', heavy)

    t = time(1.25)
    broken = 1.26*rumble(t, 77, .16) + crack(t, .56) + .51*metal(t, 192, .18)
    put(broken, .062, crack(t, 1.18), 1.1)
    shards(broken, .035, .62, 64, .71)
    save('break', broken, .42)

    t = time(.62)
    roll = air(t, .165, .113, .089, .51) + noise(t, 900, 5300) * env(t, .09, .12)
    put(roll, .214, rumble(t, 73, .049), 2.1)
    put(roll, .218, crack(t, .37), .62)
    shards(roll, .041, .368, 19, .29, .61)
    save('roll', roll, .21)

    t = time(.57)
    arrow = .48 * crack(t, .93) + .54 * metal(t, 471, .061) + air(t, .052, .023, .08, 1.76)
    save('arrow', arrow, .34)

    t = time(.62)
    scrape = noise(t, 1950, 5940) * swell(t, .101, .084, .051)
    scrape += vibrate(1370 + 145*drift(t, 143)) * env(t, .021, .061)
    put(scrape, .058, metal(t, 590, .11), .83)
    save('warning', scrape, .28)

    t = time(1.37)
    kill = .75 * growl(t, 71, .38) + rumble(t, 66, .16) + .33 * air(t, .21, .18, .39, 1.75)
    shards(kill, .095, .49, 22, .31)
    save('kill', kill, .43)


def powers():
    t = time(1.14)
    heal = .33 * crack(t, .37) + .21 * metal(t, 904, .083)
    heal += .51 * noise(t, 280, 4620) * swell(t, .34, .184, .19)
    bubbles(heal, .07, .49, 27, .94)
    save('heal', heal, .44)

    t = time(1.02)
    cast = air(t, .295, .23, .13, 1.31) + .53*air(t, .32, .195, .19, .45)
    cast += noise(t, 3550, 7660) * swell(t, .23, .18, .083) * (.47 + .36*drift(t, 190))
    save('cast', cast, .49)

    t = time(1.61)
    blast = 1.41 * rumble(t, 49, .248) + .79 * crack(t)
    blast += noise(t, 62, 496) * env(t, .026, .222) * (1 + .52*drift(t, 53))
    blast += noise(t, 620, 6100) * env(t, .005, .118) * .46
    shards(blast, .082, .59, 24, .25, .38)
    save('blast', blast, .53)

    t = time(1.81)
    wave = air(t, .13, .094, .31, .61) + 1.4 * rumble(t, 59, .24)
    wave += noise(t, 420, 6900) * env(t, .19, .318) * (1 + .38*drift(t, 55))
    bubbles(wave, .09, .81, 49, .46)
    save('wave', wave, .47)

    t = time(2.52)
    roar = growl(t, 62, 1.36) + .64*growl(t, 45, 1.09) + rumble(t, 57, .411)
    roar += .42 * noise(t, 33, 410) * swell(t, .76, .48, .311)
    save('roar', roar, .54)

    t = time(3.41)
    death = 1.33*rumble(t, 46, .53) + growl(t, 59, .88)
    death += .64 * noise(t, 86, 1025) * swell(t, .58, .42, .76)
    death += .43 * metal(t, 93, 1.26, True)
    save('death', death, .66)


def interactions():
    t = time(.186)
    click = .54*crack(t, .76) + .48*metal(t, 480, .021)
    put(click, .022, crack(t, .53), .23)
    save('click', click, .18)

    t = time(.77)
    pickup = .66 * metal(t, 773, .13) + .48*air(t, .072, .055, .098, 1.66)
    shards(pickup, .017, .132, 8, .37)
    save('pickup', pickup, .49)

    t = time(1.77)
    level = rumble(t, 80, .15) + .62*crack(t, 1.22) + .82*metal(t, 306, .47)
    level += .36 * noise(t, 520, 5200) * swell(t, .21, .132, .337)
    shards(level, .028, .24, 19, .21)
    save('level', level, .57)

    t = time(2.47)
    start = .81*rumble(t, 49, .32) + .94*metal(t, 106, .65, True)
    start += .48*noise(t, 57, 484) * env(t, .09, .47) * (1 + .83*drift(t, 39))
    shards(start, .012, .47, 17, .28, .38)
    save('start', start, .52)

    t = time(2.3)
    shrine = .61*metal(t, 196, .67, True) + .52*air(t, .311, .22, .55, .79)
    shrine += .43 * noise(t, 530, 5650) * swell(t, .63, .51, .43)
    save('shrine', shrine, .65)

    t = time(2.061)
    seal = rumble(t, 56, .176) + .68*crack(t, .52)
    seal += .37*noise(t, 97, 1020) * swell(t, .32, .26, .37) * (1 + .8*drift(t, 39))
    shards(seal, .023, .64, 53, .37, .53)
    put(seal, .053, metal(t, 139, .557, True), .72)
    save('seal', seal, .51)

    t = time(4.21)
    win = rumble(t, 60, .361) + .78*metal(t, 168, 1.36, True)
    win += .24*noise(t, 75, 3900)*swell(t, .731, .51, .89)
    shards(win, .14, 1.07, 41, .16)
    save('win', win, .66)


def coast():
    # Crossfade a three-second handle around the loop boundary at equal power.
    t = time(31.0)
    surf = np.zeros_like(t)
    for at in (1.7, 7.4, 12.2, 19.8, 25.9, 30.6):
        surf += rand(.36, .95) * swell(t, at, rand(.64, 1.86), rand(1.4, 2.9))
    wind = .73 + .31*drift(t, .72) + .08*drift(t, 2.71)
    common = wind*noise(t, 44, 176) + surf*.71*noise(t, 78, 357)
    common += .27*wind*noise(t, 292, 359)*(.63 + .33*drift(t, .62))
    sides = []
    for _ in range(2):
        foam = noise(t, 570, 6230) * (.86 + .11*drift(t, 4.1) + .16*drift(t, 13.71))
        wash = (.24 + surf) * (.66*noise(t, 161, 1710) + .34*foam)
        x = common*.86 + wash + .38*wind*noise(t, 83, 490)
        fade = 3 * RATE
        angle = np.linspace(0, .5*np.pi, fade)
        x[:fade] = x[-fade:]*np.cos(angle) + x[:fade]*np.sin(angle)
        sides.append(x[:-fade])
    x = np.stack(sides, axis=-1)
    write(ROOT / 'coast.wav', RATE, np.rint(x * (27400/np.max(np.abs(x)))).astype('<i2'))


if __name__ == '__main__':
    ROOT.mkdir(exist_ok=True)
    combat()
    powers()
    interactions()
    coast()
