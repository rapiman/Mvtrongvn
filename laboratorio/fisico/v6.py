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
import os as _os
F11 = float(_os.environ.get('F11', F11))
hp.SIGMA = SIG
import os
# DIAM: diámetro del cuero en metros (0.40 el kultrun de siempre). Con otro diámetro el cuenco se agranda en
# la misma proporción. TFIJA: tensión fija en N/m (sin ajustarla a F11; la nota sale de la física).
DIAM = float(os.environ.get('DIAM', '0.40')); AR = DIAM / 2; ESC = AR / 0.2
hp.A = AR
PROF = float(os.environ.get('PERFIL_CUENCO', '0'))  # profundidad interior del cuenco (m); 0 = cilindro de antes
if PROF > 0:
    def _perfil(r, H=PROF * ESC, RF=0.085 * ESC, A=AR):
        r = np.asarray(r, float); x = np.clip((r - RF) / (A - RF), 0, 1); return np.where(r <= RF, H, H * np.sqrt(1 - x * x))
    t = Tambor(a=AR, sigma=SIG, M=7, N=8, perfil=_perfil); hp.H = t.h
    print(f'cuenco de {PROF*100:.0f} cm por dentro: alto equivalente {t.h*100:.1f} cm')
else:
    t = Tambor(a=AR, sigma=SIG, h=hp.H * ESC, M=7, N=8)
T = 822.0 * SIG / 0.212
if os.environ.get('TFIJA'):
    T = float(os.environ['TFIJA'])
else:
    for _ in range(3):
        ms = t.modos(T); f = [x for x in ms if x['m'] == 1 and x['n'] == 1][0]['hz']; T *= (F11 / f) ** 2
ms = hp.todos(t, T)
F11 = [x for x in ms if x['m'] == 1 and x['n'] == 1][0]['hz']
for x in ms: x['R'] = R(x['m'], x['n'], x['hz'], a=AR)
# v10: los modos que más empujan aire (los que el aire apaga, «rad» > 30 dB/s) irradian menos que en
# un plano infinito (el cuenco de madera cede): se baja su radiación, lo que se oye y lo que se lleva
RADQ = float(os.environ.get('RADQ', '1'))
CABEZA = float(os.environ.get('CABEZA', '0'))
for x in ms:
    if x['rad'] > 30:
        x['rad'] *= RADQ; x['R'] *= RADQ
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
# v6: la cola la manda la nota (1,1): la pérdida del cuero se pone para que dure como en el real
x11 = [x for x in ms if x['m'] == 1 and x['n'] == 1][0]
L = float((real_cd[(1, 1)] - x11['rad']) / x11['frac'])
cd = hp.caidas(ms, L, g['B'], g['F0'])
# v6: los modos con anillos (n ≥ 2) se apagan más rápido en el real (medido: (1,2) 149 y (1,3) 143 dB/s
# contra 50–70 de la serie principal). Todavía sin explicación física: un factor ajustado.
obj = {(1, 2): 148.8, (1, 3): 143.4}
sel2 = [x for x in ms if (x['m'], x['n']) in obj]
KN = float(np.mean([(obj[(x['m'], x['n'])] - x['rad']) / (L * x['frac']) for x in sel2]))
cd = np.array([c + (KN - 1) * L * x['frac'] if x['n'] >= 2 else c for x, c in zip(ms, cd)])
if os.environ.get('LCUERO'):
    # otra afinación (el aflojado, cuero sin calentar): la pérdida del cuero se da de afuera
    L2 = float(os.environ['LCUERO']); cd = hp.caidas(ms, L2, g['B'], g['F0'])
    cd = np.array([c + (KN - 1) * L2 * x['frac'] if x['n'] >= 2 else c for x, c in zip(ms, cd)]); L = L2
# FUGA01: la misma fuga de aire por el amarre apaga más rápido el modo que bombea, el (0,1)
FUGA01 = float(os.environ.get('FUGA01', '1'))
cd = np.array([c * FUGA01 if (x['m'], x['n']) == (0, 1) else c for x, c in zip(ms, cd)])
print(f"pérdida del cuero {L:.0f} dB/s; modos con anillos ×{KN:.2f}")
def niveles(r0, tau):
    out = []
    for x in ms:
        m, j = x['m'], x['j']
        forma = abs(jv(m, j * r0 / hp.A) / abs(jv(m + 1, j)) / np.sqrt(np.pi * (2 if m == 0 else 1)))
        w_ = 2 * np.pi * x['hz']; cs = []
        for tt in tau * np.linspace(0.75, 1.25, 9):
            u = w_ * tt / np.pi; cs.append(abs(np.cos(w_ * tt / 2) / (1 - u * u)) if abs(1 - u * u) > 1e-6 else np.pi / 4)
        # v11: la cabeza del palo no es un punto: apoya un disco de radio b; cada modo recibe el
        # promedio de su forma en ese disco, 2·J1(k·b)/(k·b) (los modos de ondas cortas se anulan)
        kb = x['j'] / hp.A * CABEZA
        disco = 2 * jv(1, kb) / kb if kb > 1e-6 else 1.0
        out.append(forma * abs(disco) * np.sqrt(np.mean(np.square(cs))) * np.sqrt(x['R'] * x['frac']))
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
for r0 in ([float(sys.argv[2])] if len(sys.argv) > 2 else [0.07, 0.08, 0.09, 0.10, 0.12, 0.13, 0.14]):
    for tau in ([float(sys.argv[3])] if len(sys.argv) > 3 else [0.0015, 0.002, 0.0025, 0.0035]):
        nv = niveles(r0, tau); y = sonar(nv, fases(r0)); B = bandas(np.concatenate([y, np.zeros(FM)]))
        e = float(np.sqrt(np.mean((B[:, :5] - Br[:, :5]) ** 2)))
        print(f"  r0 {r0*100:.0f} cm  contacto {tau*1000:.1f} ms  error {e:.1f} dB", flush=True)
        if mejor is None or e < mejor[0]: mejor = (e, r0, tau)
_, r0, tau = mejor
json.dump([dict(m=x['m'], n=x['n'], hz=x['hz'], j=float(x['j']), frac=x['frac'], R=x['R'], rad=x['rad'], cd=float(c)) for x, c in zip(ms, cd)], open('ms6.json', 'w'))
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
hp.escribir('kultrun (físico v6)', f'v6: ajustado con la grabación real; σ = {SIG}, T = {T:.0f}, golpe a {r0*100:.0f} cm, contacto {tau*1000:.1f} ms', F11, med['raiz'], o[0], np.array(o[1]) * esc, np.array(o[2]), o[3], med, 'fisico_kultrun_v6.parche', extra=[(ftoc, ctoc, G * esc, 0.0)])
json.dump(dict(sigma=SIG, T=T, r0=r0, tau=tau, L=L, toc=dict(hz=ftoc, caida=ctoc, nivel=G * esc)), open('v6.json', 'w'))
