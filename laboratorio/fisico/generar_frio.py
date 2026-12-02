# EL AFLOJADO COMO CUERO SIN CALENTAR (JP: «estaba sin calentar»; se afina al sol, al fuego, con
# una estufa): más pesado (húmedo) y con más pérdida. Las dos cosas se ajustan con la grabación del
# aflojado (`m1_66.wav`): esto ya no es predicción, es medir cuánto cambia el cuero frío.
import json, subprocess, numpy as np, wave
from scipy.special import jv
from scipy.signal import butter, sosfiltfilt, hilbert
import hacer_parche as hp
from modelo import Tambor
g = json.load(open('golpe.json'))
SIG = 0.65
hp.SIGMA = SIG
t = Tambor(sigma=SIG, h=hp.H, M=7, N=8)
base = 67.0105
T = 423.0
for _ in range(2):
    ms = t.modos(T); f = [x for x in ms if x['m'] == 1 and x['n'] == 1][0]['hz']; T *= (base / f) ** 2
ms = hp.todos(t, T)
f11 = [x for x in ms if x['m'] == 1 and x['n'] == 1][0]['hz']
med = hp.leer_todo('kultrun_aflojado')
nv0 = hp.niveles(ms, g['r0'], g['tau'], g['p'], f11) * g['esc']
fases0 = [0.0 if np.sign(jv(x['m'], x['j'] * g['r0'] / hp.A)) >= 0 else np.pi for x in ms]
def partir(ms, nv, cd, fases):
    eps, th = g['EPS'], g['THETA']; o = ([], [], [], [])
    for x, a, c, fa in zip(ms, nv, cd, fases):
        if x['m'] == 0: o[0].append(x); o[1].append(a); o[2].append(c); o[3].append(fa); continue
        d = eps * (x['m'] ** 2 - 1)
        for s, peso in ((-1, abs(np.cos(x['m'] * th))), (1, abs(np.sin(x['m'] * th)))):
            y = dict(x); y['hz'] = x['hz'] * (1 + s * d / 2); o[0].append(y); o[1].append(a * peso); o[2].append(c); o[3].append(fa)
    return o[0], np.array(o[1]), np.array(o[2]), o[3]
def caida_banda(fn, lo, hi):
    w = wave.open(fn); fm = w.getframerate(); x = np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(float)
    e = np.convolve(x * x, np.ones(64), 'same'); i = int(np.argmax(e > 0.05 * e.max())); x = x[i:]
    y = sosfiltfilt(butter(4, [lo, hi], 'band', fs=fm, output='sos'), x); env = sosfiltfilt(butter(2, 30, fs=fm, output='sos'), np.abs(hilbert(y)))
    d = 20 * np.log10(env + 1e-9); return (d[int(0.005 * fm)] - d[int(0.1 * fm)]) / 0.095
objetivo = [caida_banda('/tmp/lab/real_m1_66.wav', 100, 200), caida_banda('/tmp/lab/real_m1_66.wav', 200, 400)]
print('real: caída 5–100 ms', [round(v) for v in objetivo], 'dB/s')
mejor = None
for L in [72, 150, 250, 350, 500, 700]:
    cd = hp.caidas(ms, L, g['B'], g['F0'])
    m2, nv, cd2, fa = partir(ms, nv0, cd, fases0)
    hp.escribir('kultrun_aflojado (físico, frío)', f'aflojado como cuero sin calentar: σ = {SIG} kg/m², pérdida {L} dB/s; T = {T:.0f} N/m', f11, med['raiz'], m2, nv, cd2, fa, med, '/tmp/lab/frio.parche', extra=[(g['toc']['hz'], g['toc']['caida'], g['toc']['nivel'], 0.0)])
    subprocess.run(['/home/claude/mvtrongvn/bin/tocar', '/tmp/lab/frio.wav', '--parche', '/tmp/lab/frio.parche', '--dur', '2.5', '--normalizar'], capture_output=True, cwd='/home/claude/mvtrongvn')
    v = [caida_banda('/tmp/lab/frio.wav', 100, 200), caida_banda('/tmp/lab/frio.wav', 200, 400)]
    err = np.hypot(v[0] - objetivo[0], v[1] - objetivo[1])
    print(f'  L {L:4d}: caída {[round(x) for x in v]} dB/s', flush=True)
    if mejor is None or err < mejor[0]: mejor = (err, L)
L = mejor[1]
cd = hp.caidas(ms, L, g['B'], g['F0']); m2, nv, cd2, fa = partir(ms, nv0, cd, fases0)
hp.escribir('kultrun_aflojado (físico, frío)', f'aflojado como cuero sin calentar: σ = {SIG} kg/m², pérdida {L} dB/s; T = {T:.0f} N/m', f11, med['raiz'], m2, nv, cd2, fa, med, 'fisico_kultrun_aflojado_frio.parche', extra=[(g['toc']['hz'], g['toc']['caida'], g['toc']['nivel'], 0.0)])
print('elegido L', L, 'T', round(T))
