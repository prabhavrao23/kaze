"""Rebuild the offline two-layer motor bank from the named Commons originals.

Run from project root with numpy and soundfile. Place original files in
.build/engines/ under the names in assets/ENGINE-CREDITS.txt, or use numbered
imports and files.json (the corresponding Commons File: titles). No network
access or external dependencies are required for playback.
"""
from pathlib import Path
import json
import numpy as np
import soundfile as sf
from steady_load import steady_load

root = Path('.build/engines')
# Curated low and high load sections in seconds. Keep narration, intros and music
# outside both loops. Some sounds use a related model with the same layout.
edits = [
    ('911 GT3 RS', 0, 107.43, 36.14),
    ('Miata', 1, 527.79, 323.37),
    ('Huracan EVO', 9, 120.0, 316.0),
    ('GR86', 3, 43.31, 29.74),
    ('GR Supra', 4, 28.9, 5.59),
    ('Mustang GT', 5, 126.51, 103.72),
    ('M4 CSL', 19, 23.3, 12.1),
    ('GT-R', 7, 167.08, 168.36),
    ('C8', 8, 56.87, 37.29),
    ('R8', 9, 399.15, 126.5),
    ('F8', 10, 110.63, 44.2),
    ('720S', 11, 31.53, 104.36),
    ('P1', 12, 83.63, 81.07),
    ('LaFerrari', 13, 23.1, 111.5),
    ('Chiron', 14, 17.32, 29.70),
    ('M3 E92', 17, 3.95, 1.98),
    ('M4 F82', 18, 17.12, 49.55),
]

def excerpt(x, rate, time, harmonic):
    # Convert input to 24 kHz mono and remove DC, rumble and the harshest
    # high frequencies. Use an overlap to smooth out the loop seam.
    t = int(time * rate)
    section = x[t:t+int(20480 * rate / 24000)+1]
    assert len(section) >= int(20480 * rate / 24000)
    y = np.interp(np.arange(20480) * (rate / 24000), np.arange(len(section)), section)
    hz = np.fft.rfftfreq(len(y), 1 / 24000)
    y = np.fft.irfft(np.fft.rfft(y) * np.clip((hz-38)/45,0,1) * np.clip((6000-hz)/2200,0,1))
    if harmonic:
        # Track a single engine order to remove acceleration and the pitch
        # glide of the trackside pass. Keep all the recorded overtones.
        frames = np.arange(0, len(y), 384)
        padded = np.pad(y, 1024, mode='reflect')
        peaks = []
        hertz = np.fft.rfftfreq(16384, 1 / 24000)
        inside = (hertz > harmonic*.8) & (hertz < harmonic*1.2)
        for j in frames:
            freq = abs(np.fft.rfft(padded[j:j+2048] * np.hanning(2048), n=16384))
            peaks.append(hertz[inside][np.argmax(freq[inside])])
        pitch = np.convolve(np.pad(peaks,2,mode='edge'), [1,2,3,2,1], mode='valid')/9
        ix = np.arange(len(y))
        warp = np.cumsum(np.interp(ix, frames, pitch))
        y = np.interp(np.linspace(warp[0],warp[-1],len(y)),warp,y)
    fade = np.sin(np.linspace(0,np.pi/2,4096))**2
    y[:4096] = y[:4096] * fade + y[-4096:] * (1-fade)
    y = y[:16384]
    # Avoid a repeating loud/quiet pulse on sustained throttle.
    envelope = np.convolve(np.pad(y*y, (768,767), mode='wrap'),
                           np.hanning(1536)/768, mode='valid')
    y /= np.sqrt(envelope + .065*y.var())
    return (np.tanh(y / (y.std()*2.4)) * 30000).astype('<i2')

credits = ['Kaze engine samples', 'Derived from recordings on Wikimedia Commons.',
           'Changes include excerpts, mono conversion, filtering, crossfades, pitch shifting, engine order alignment and mixing.',
           'Some vehicles use related engines or other trims. Licenses below apply to the corresponding audio.',
           'CC BY 3.0  https://creativecommons.org/licenses/by/3.0/',
           'CC BY-SA 3.0  https://creativecommons.org/licenses/by-sa/3.0/']
with open('assets/engines.pcm','wb') as dest:
    for index, (car, i, low, high) in enumerate(edits):
        info = json.loads(Path('scripts/engine_sources.json').read_text())[str(i)]
        source = root / info['name']
        if not source.is_file():
            source = root / f'{i}.opus'
        data, rate = sf.read(source, dtype='float32', always_2d=True)
        x = data.mean(1)
        partials = {17:(253,285),18:(0,414),19:(0,140),5:(193,181),8:(140,200),
                    1:(350,380),0:(352,357),10:(161,252),11:(214,337)}
        for timestamp, harmonic in zip((low,high),partials.get(i,(0,0))):
            clip = excerpt(x, rate, timestamp, harmonic)
            dest.write((steady_load(clip, index) if timestamp == high else clip).tobytes())
        credits += ['',f"{car}  /  {info['by']}  /  {info['license']}  /  {low:.2f} s, {high:.2f} s",
                    info['name'],'https://commons.wikimedia.org/wiki/File:'+info['name']]
        print(car, low, high,flush=True)
Path('assets/ENGINE-CREDITS.txt').write_text('\n'.join(credits)+'\n')
