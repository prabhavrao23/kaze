"""Prepare the loaded layer of each recorded motor for crank-synchronous playback."""
import numpy as np

# Two-revolution cycles per 16384-frame loop, in Garage.hpp order.
# Matched to the dominant measured partials, e.g. E92 277 Hz / 8.
cycles = [41, 43, 25, 39, 28, 31, 23, 27, 34, 30, 22, 29, 26, 24, 27, 24, 24]


def steady_load(pcm, car):
    x = pcm.astype(float)
    n = len(x)
    freq = np.fft.rfftfreq(n, 1/24000)
    spec = np.fft.rfft(x)
    # Average over the whole recording, not a single combustion cycle.
    # Pool drifting sidebands into integer engine orders. Retain each
    # recording's own relative amplitudes and strongest partial phases.
    step = cycles[car]
    tonal = np.zeros_like(spec)
    for k in range(step, len(spec)-step, step):
        band = spec[k-step//2:k+(step+1)//2]
        strongest = band[np.argmax(abs(band))]
        level = np.linalg.norm(band)
        tonal[k] = level * np.exp(1j*np.angle(strongest)) / (1 + (freq[k]/1600)**2)
    # Retain broadband intake and exhaust texture. Remove low frequency
    # pitch sweeps and level the texture in overlapping circular windows.
    bed = np.fft.irfft(spec * np.clip((freq-350)/600, 0, 1))
    width = 960
    energy = np.convolve(np.pad(bed**2, (width//2, width//2-1), mode='wrap'),
                         np.hanning(width)*2/width, mode='valid')
    bed /= np.sqrt(energy + .12*bed.var())
    y = np.fft.irfft(tonal)
    y = y/y.std() + .46*bed
    y = np.tanh(y*.38)
    return np.clip(y * (x.std()/y.std()), -31700, 31700).astype('<i2')
