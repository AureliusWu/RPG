"""Prepare the original ASHTIDE: Returning Bells masters for both runtimes.

python bell_loops.py directory-of-masters [working-directory]
Masters are separate from the redistributed 44.1 kHz PCM game assets.
"""
from pathlib import Path
import sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly

def join(a, b, size):
    # Overlap one full bar so the attack of the incoming pattern is never cut.
    ramp = np.linspace(0., 1., size)[:, None]
    ramp = ramp * ramp * (3. - 2. * ramp)
    return np.concatenate((a[:-size], a[-size:] * (1.-ramp) + b[:size] * ramp, b[size:]))

def render(pcm, name, out):
    music = resample_poly(pcm.astype(np.float64), 147, 160, axis=0)
    bar = 105840 if name in ('harbor', 'watch') else 88200
    if name == 'harbor':
        # The change at the ship's bell is stark on headphones. Bring the
        # response in under the tail of the previous pizzicato figure.
        music = join(music[:25*bar], music[25*bar:], bar)
    music = join(music[-bar:], music[:-bar], bar)
    music *= 2200.0 / np.std(music)
    if np.max(np.abs(music)) > 31300:
        raise ValueError('Check the gain before exporting')
    audio = np.rint(music).astype('<i2')
    wavfile.write(out / (name + '.wav'), 44100, audio)
    seam = np.abs(music[0] - music[-1]).max()
    print('%s %.2f sec, peak %.2f dBFS, RMS %.2f dBFS, splice %.0f' %
          (name, len(audio) / 44100, 20*np.log10(np.abs(audio).max()/32768),
           20*np.log10(np.std(audio)/32768), seam))
    if seam > max(1000, np.abs(np.diff(music[:4410], axis=0)).max()*1.5):
        raise ValueError('Check the loop seam')

if __name__ == '__main__':
    dest = Path(sys.argv[2]) if len(sys.argv) > 2 else Path(__file__).resolve().parents[1] / 'samples'
    dest.mkdir(parents=True, exist_ok=True)
    sources = list(Path(sys.argv[1]).glob('*.wav'))
    for track, frames in (('harbor', 3801600), ('spire', 3936000),
                          ('watch', 4723200), ('shore', 4800000),
                          ('swell', 4416000)):
        candidates = [p for p in sources if p.stat().st_size == frames * 4 + 44]
        if len(candidates) != 1:
            raise ValueError('Use a private directory containing the original masters')
        sr, data = wavfile.read(candidates[0])
        if sr != 48000 or data.shape != (frames, 2) or data.dtype != np.int16:
            raise ValueError('Expected the 48 kHz stereo PCM16 master')
        render(data, track, dest)
