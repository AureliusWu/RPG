"""Turn the 79.2-second original master into a gapless 32-bar game loop.

Usage: python loop.py path/to/original.wav
Input is the Sound master, held separately from the shipped samples.
"""
from pathlib import Path
import sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly

def prepare(source):
    rate, pcm = wavfile.read(source)
    if rate != 48000 or pcm.shape != (3801600, 2) or pcm.dtype != np.int16:
        raise ValueError('Expected the 48 kHz stereo PCM16 master')
    data = resample_poly(pcm.astype(np.float64), 147, 160, axis=0)
    length, bar = 3386880, 105840
    # The last bar continues exactly on the downbeat of the first one.
    # Correlated bass lines need a constant-sum splice for consistent gain.
    f = np.linspace(0, 1, bar)[:, None]
    f = f*f*(3 - 2*f)
    data[:bar] = data[length:length + bar]*(1-f) + data[:bar]*f
    output = np.rint(data[:length])
    if np.max(np.abs(output)) > 32766:
        raise ValueError('PCM range exceeded')
    destination = Path(__file__).resolve().parents[1] / 'samples' / 'duel.wav'
    wavfile.write(destination, 44100, output.astype('<i2'))

if __name__ == '__main__':
    prepare(sys.argv[1])
