import sys, os, numpy as np
sys.argv = [sys.argv[0], 'none']
from sfx import T, bp, lpf, hpf, noise, modal, mix, env_ad, save, render, SR, rng
os.chdir(os.path.dirname(os.path.abspath(__file__)))
# fire cast: whoosh + crackle burst
d = 0.6; wh = bp(noise(d), 300, 2500) * env_ad(d, 0.06, 0.18); cr = hpf(noise(0.25), 2000) * np.exp(-T(0.25) / 0.05) * 0.6
save('cast_fire', mix((0, wh), (0.03, cr)), reverb=0.15, peak=0.6)
# ice cast: glassy shimmer
ev = []
for i, k in enumerate([88, 91, 95, 100]): ev += [(i * 0.035, 'on', 0, k, 70), (i * 0.035 + 0.4, 'off', 0, k, 0)]
sh = render(ev, 0.8, {0: 14}).mean(axis=1)
save('cast_ice', mix((0, sh / (np.abs(sh).max() + 1e-9) * 0.7), (0, hpf(noise(0.3), 5000) * np.exp(-T(0.3) / 0.08) * 0.4)), reverb=0.25, peak=0.55)
# lightning zap: buzzy crack
d = 0.45; t = T(d); saw = ((t * 95) % 1 - 0.5) * np.sign(np.sin(2 * np.pi * 7 * t))
z = (saw * 0.6 + hpf(noise(d), 1200) * 0.8) * np.exp(-t / 0.12)
save('zap', mix((0, z), (0, hpf(noise(0.03), 3000) * 2)), reverb=0.12, peak=0.65)
# heal: warm chord swell
ev = []
for k in (72, 76, 79, 84): ev += [(0.0, 'on', 0, k, 60), (0.9, 'off', 0, k, 0)]
a = render(ev, 1.4, {0: 52}).mean(axis=1); save('heal', a, reverb=0.3, peak=0.5)
# mana: sparkle up
ev = []
for i, k in enumerate([79, 84, 88, 91, 96]): ev += [(i * 0.05, 'on', 0, k, 65), (i * 0.05 + 0.3, 'off', 0, k, 0)]
a = render(ev, 0.9, {0: 9}).mean(axis=1); save('mana', a, reverb=0.2, peak=0.5)
print('ok')
