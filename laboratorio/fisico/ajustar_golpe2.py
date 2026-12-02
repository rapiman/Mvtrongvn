import json, numpy as np
from scipy.special import jv
from scipy.optimize import minimize
from modelo import Tambor
from ajuste import cents
from hacer_parche import todos, niveles, caidas, leer_todo, contacto_directo, A, H, SIGMA
g = json.load(open('golpe.json'))
t = Tambor(sigma=SIGMA, h=H, M=7, N=8)
med = leer_todo('kultrun'); base = med['base']
ms = todos(t, g['T'])
# 1) caídas: los tonos del cuerpo (con su modo) y los agudos del golpe (una caída por octava,
#    las que midió `medir --agudos`; fuera los tres tonos rápidos especiales: 1800, 1000 y 60)
puntos = []
for r, cd, nv, fa in med['cuerpo']:
    f = base * r; x = min(ms, key=lambda y: abs(cents(y['hz'], f)))
    if abs(cents(x['hz'], f)) < 60: puntos.append((x['hz'], x['frac'], x['rad'], cd, 1.0))
grupos = {}
for r, cd, nv, fa in med['golpe']:
    if cd in (1800.0, 1000.0, 60.0, 200.0): continue
    grupos.setdefault(cd, []).append(base * r)
for cd, fs in grupos.items():
    f = float(np.median(fs)); puntos.append((f, 0.95, 0.0, cd, 1.0))
F = np.array([p[0] for p in puntos]); FR = np.array([p[1] for p in puntos]); RAD = np.array([p[2] for p in puntos]); CD = np.array([p[3] for p in puntos])
bajos = F < 450; altos = ~bajos
L = float(np.sum(FR[bajos] * (CD - RAD)[bajos]) / np.sum(FR[bajos] ** 2))
mejor = None
for F0 in np.arange(200, 900, 25):
    q = np.sqrt(np.maximum(0, F[altos] - F0)); y = (CD - RAD - L * FR)[altos]
    B = float(np.sum(q * y) / np.sum(q * q)); r = np.sum((y - B * q) ** 2)
    if mejor is None or r < mejor[0]: mejor = (r, B, float(F0))
_, B, F0 = mejor
print(f"pérdidas: cuero {L:.1f} dB/s (en su parte de la energía) + {B:.2f}·√(f − {F0:.0f} Hz) dB/s")
for f, fr, rad, cd, _ in sorted(puntos):
    print(f"  {f:7.0f} Hz  medido {cd:6.1f}  calculado {rad + L*fr + B*np.sqrt(max(0, f - F0)):6.1f} dB/s")
# 2) el nivel del toc: que los primeros 10 ms, de 100 a 500 Hz, tengan la energía de lo medido
ftoc, ctoc = contacto_directo(g['tau'])
fm = 44100; tt = np.arange(int(0.012 * fm)) / fm
def sonar(fs, ns, cds, fases):
    y = np.zeros_like(tt)
    for f, a, c, fa in zip(fs, ns, cds, fases):
        y += a * np.exp(-c / 8.6859 * tt) * np.sin(2 * np.pi * f * tt + fa)
    return y
from scipy.signal import butter, sosfiltfilt
sos = butter(4, [100, 500], 'band', fs=fm, output='sos')
mt = med['cuerpo'] + med['golpe']
ym = sonar([base*r for r,*_ in mt], [nv for _,_,nv,_ in mt], [cd for _,cd,_,_ in mt], [fa for *_,fa in mt])
f11 = [x for x in ms if x['m']==1 and x['n']==1][0]['hz']
nv = niveles(ms, g['r0'], g['tau'], g['p'], f11) * g['esc']
fases = [0.0 if np.sign(jv(x['m'], x['j']*g['r0']/A)) >= 0 else np.pi for x in ms]
cds = caidas(ms, L, B, F0)
yc = sonar([x['hz'] for x in ms], nv, cds, fases)
ytoc = sonar([ftoc], [1.0], [ctoc], [0.0])
em = np.sum(sosfiltfilt(sos, ym)**2)
def e(G): return np.sum(sosfiltfilt(sos, yc + G*ytoc)**2)
Gs = np.linspace(0, 2, 201); G = float(Gs[np.argmin([abs(e(x) - em) for x in Gs])])
print(f"toc: {ftoc:.0f} Hz, {ctoc:.0f} dB/s, nivel {G:.3f}  (el (1,1) calculado: {nv[0]:.3f})")
g.update(L=float(L), B=float(B), F0=F0, toc=dict(hz=float(ftoc), caida=float(ctoc), nivel=G))
json.dump(g, open('golpe.json', 'w'))
