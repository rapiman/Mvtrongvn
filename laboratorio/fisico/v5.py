# VERSIÓN 5: todo ajustado contra la GRABACIÓN REAL (no contra el parche medido), y lo que se oye
# de cada modo calculado (lo que irradia al aire), no una inclinación ajustada.
import json, subprocess, numpy as np, wave, sys
from scipy.special import jv, jn_zeros
from scipy.signal import butter, sosfiltfilt, hilbert, find_peaks
import hacer_parche as hp
from modelo import Tambor
from radiacion import R
from hacer_parche import contacto_directo
FM = 44100
SIG = float(sys.argv[1]) if len(sys.argv) > 1 else 0.23
F11 = 128.3  # la nota en la cola de la grabación real
hp.SIGMA = SIG
t = Tambor(sigma=SIG, h=hp.H, M=7, N=8)
T = 822.0 * SIG / 0.212
for _ in range(3):
    ms = t.modos(T); f = [x for x in ms if x['m'] == 1 and x['n'] == 1][0]['hz']; T *= (F11 / f) ** 2
ms = hp.todos(t, T)
for x in ms: x['R'] = R(x['m'], x['n'], x['hz'])
serie = [[x for x in ms if x['m'] == m and x['n'] == 1][0]['hz'] for m in range(1, 6)]
print(f"σ {SIG}  T {T:.0f}  serie {[round(s) for s in serie]}  (real 128 196 256 323)")
g = json.load(open('golpe.json'))
# --- la grabación real
w = wave.open('/tmp/lab/kultrun_grabacion_real.wav'); xr = np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(float); xr /= np.abs(xr).max()
def bandas(x):
    out = []
    for lo in [62, 125, 250, 500, 1000, 2000, 4000]:
        y = sosfiltfilt(butter(4, [lo, lo * 2], 'band', fs=FM, output='sos'), x); env = sosfiltfilt(butter(2, 30, fs=FM, output='sos'), np.abs(hilbert(y)))
        out.append([20 * np.log10(env[int(tt * FM)] + 1e-9) for tt in (0.005, 0.02, 0.05, 0.1, 0.2, 0.4)])
    return np.array(out)
Br = bandas(xr)
# --- caídas: una pérdida del cuero, con las caídas del real
real_cd = {(1, 1): 29.5, (2, 1): 47.9, (3, 1): 51.9, (4, 1): 48.9}
sel = [x for x in ms if (x['m'], x['n']) in real_cd]
L = float(sum(x['frac'] * (real_cd[(x['m'], x['n'])] - x['rad']) for x in sel) / sum(x['frac'] ** 2 for x in sel))
cd = hp.caidas(ms, L, g['B'], g['F0'])
def niveles(r0, tau):
    out = []
    for x in ms:
        m, j = x['m'], x['j']
        forma = abs(jv(m, j * r0 / hp.A) / abs(jv(m + 1, j)) / np.sqrt(np.pi * (2 if m == 0 else 1)))
        w_ = 2 * np.pi * x['hz']; cs = []
        for tt in tau * np.linspace(0.75, 1.25, 9):
            u = w_ * tt / np.pi; cs.append(abs(np.cos(w_ * tt / 2) / (1 - u * u)) if abs(1 - u * u) > 1e-6 else np.pi / 4)
        out.append(forma * np.sqrt(np.mean(np.square(cs))) * np.sqrt(x['R'] * x['frac']))
    return np.array(out)
fases = lambda r0: [0.0 if np.sign(jv(x['m'], x['j'] * r0 / hp.A)) >= 0 else np.pi for x in ms]
tt_ = np.arange(int(0.45 * FM)) / FM
def sonar(nv, fa, toc=0.0, ftoc=None, ctoc=None):
    y = np.zeros_like(tt_)
    for x, a, c, f_ in zip(ms, nv, cd, fa):
        if a < 1e-7: continue
        y += a * np.exp(-c / 8.6859 * tt_) * np.sin(2 * np.pi * x['hz'] * tt_ + f_)
    if toc: y += toc * np.exp(-ctoc / 8.6859 * tt_) * np.sin(2 * np.pi * ftoc * tt_)
    return y / np.abs(y).max()
mejor = None
for r0 in ([float(sys.argv[2])] if len(sys.argv) > 2 else [0.09, 0.10, 0.11, 0.12]):
    for tau in [0.0015, 0.0025, 0.0035, 0.005]:
        nv = niveles(r0, tau); y = sonar(nv, fases(r0)); B = bandas(np.concatenate([y, np.zeros(FM)]))
        e = float(np.sqrt(np.mean((B[:, :5] - Br[:, :5]) ** 2)))
        print(f"  r0 {r0*100:.0f} cm  contacto {tau*1000:.1f} ms  error {e:.1f} dB", flush=True)
        if mejor is None or e < mejor[0]: mejor = (e, r0, tau)
_, r0, tau = mejor
nv = niveles(r0, tau); fa = fases(r0)
ftoc, ctoc = contacto_directo(tau)
mt = None
for G in np.linspace(0, 3, 13) * np.max(nv):
    y = sonar(nv, fa, G, ftoc, ctoc); B = bandas(np.concatenate([y, np.zeros(FM)]))
    e = float(np.sqrt(np.mean((B[:, :3] - Br[:, :3]) ** 2)))
    if mt is None or e < mt[0]: mt = (e, G)
G = mt[1]
print(f"elegido: r0 {r0*100:.0f} cm, contacto {tau*1000:.1f} ms, toc {ftoc:.0f} Hz nivel {G/np.max(nv):.2f}, pérdida {L:.0f}")
# partir (amarre/calor disparejo) y escribir
eps, th = g['EPS'], g['THETA']; o = ([], [], [], [])
for x, a, c, f_ in zip(ms, nv, cd, fa):
    if x['m'] == 0: o[0].append(x); o[1].append(a); o[2].append(c); o[3].append(f_); continue
    d = eps * (x['m'] ** 2 - 1)
    for s, peso in ((-1, abs(np.cos(x['m'] * th))), (1, abs(np.sin(x['m'] * th)))):
        y = dict(x); y['hz'] = x['hz'] * (1 + s * d / 2); o[0].append(y); o[1].append(a * peso); o[2].append(c); o[3].append(f_)
esc = 0.3 / max(o[1])
med = hp.leer_todo('kultrun')
hp.escribir('kultrun (físico v5)', f'v5: ajustado con la grabación real; σ = {SIG}, T = {T:.0f}, golpe a {r0*100:.0f} cm, contacto {tau*1000:.1f} ms', F11, med['raiz'], o[0], np.array(o[1]) * esc, np.array(o[2]), o[3], med, 'fisico_kultrun_v5.parche', extra=[(ftoc, ctoc, G * esc, 0.0)])
json.dump(dict(sigma=SIG, T=T, r0=r0, tau=tau, L=L, toc=dict(hz=ftoc, caida=ctoc, nivel=G * esc)), open('v5.json', 'w'))
