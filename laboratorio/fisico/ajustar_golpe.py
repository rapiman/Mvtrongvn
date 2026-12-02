import json, numpy as np
from scipy.optimize import minimize
from scipy.special import jv
from modelo import Tambor
from ajuste import cents
from hacer_parche import todos, niveles, caidas, leer_todo, A, H, SIGMA
t = Tambor(sigma=SIGMA, h=H, M=7, N=8)
med = leer_todo('kultrun'); base = med['base']
T = 822.0
ms = todos(t, T)
json.dump([{k: float(v) for k, v in x.items() if k in ('m','n','hz','rad','j','frac')} for x in ms], open('modos_kultrun.json', 'w'))
# --- caídas: los tonos del cuerpo medidos con su modo más cercano (si está a menos de 60 cents)
par = []
for r, cd, nv, fa in med['cuerpo']:
    f = base * r
    x = min(ms, key=lambda y: abs(cents(y['hz'], f)))
    if abs(cents(x['hz'], f)) < 60:
        par.append((x, cd, nv))
y = np.array([cd - x['rad'] for x, cd, _ in par]); fr = np.array([x['frac'] for x, _, _ in par]); w = np.array([nv for _, _, nv in par])
L = float(np.sum(w * fr * y) / np.sum(w * fr * fr))
print(f"pérdida del cuero: {L:.1f} dB/s (en la parte de la energía que está en el cuero)")
for x, cd, nv in par:
    print(f"  ({x['m']},{x['n']}) {x['hz']:6.1f} Hz  cuero {x['frac']:.2f}  medido {cd:5.1f}  calculado {x['rad']+L*x['frac']:5.1f} dB/s (aire {x['rad']:.1f})")
# --- el golpe: energía por media octava, la medida contra la calculada
bandas = 100 * 2 ** (np.arange(0, 11) / 2)
def energia(fs, ns, cds):
    E = np.zeros(len(bandas) - 1)
    for f, a, c in zip(fs, ns, cds):
        i = np.searchsorted(bandas, f) - 1
        if 0 <= i < len(E): E[i] += a * a / max(c, 1) 
    return E
mf = [base * r for r, *_ in med['cuerpo'] + med['golpe']]
mn = [nv for _, _, nv, _ in med['cuerpo'] + med['golpe']]
mc = [cd for _, cd, _, _ in med['cuerpo'] + med['golpe']]
Em = energia(mf, mn, mc)
fs = [x['hz'] for x in ms]; cds = caidas(ms, L, 3.6, 325.0)
def error(v):
    r0, tau, p = v
    if not (0.0 < r0 < A and 1e-5 < tau < 0.01 and -3 < p < 3): return 1e9
    nv = niveles(ms, r0, tau, p, base)
    Ec = energia(fs, nv, cds)
    esc = np.sum(Em) / max(np.sum(Ec), 1e-30)
    d = 10 * np.log10((Ec * esc + 1e-12) / (Em + 1e-12))
    return float(np.mean(d[Em > 0] ** 2))
mejor = None
for r0 in [0.03, 0.06, 0.1, 0.14]:
    for tau in [0.0005, 0.001, 0.002]:
        for p in [-1, 0, 1]:
            o = minimize(error, [r0, tau, p], method='Nelder-Mead', options=dict(maxiter=400))
            if mejor is None or o.fun < mejor.fun: mejor = o
r0, tau, p = mejor.x
nv = niveles(ms, r0, tau, p, base); Ec = energia(fs, nv, cds); esc = np.sqrt(np.sum(Em) / np.sum(Ec))
print(f"golpe: a {r0*100:.1f} cm del centro, contacto {tau*1000:.2f} ms, inclinación {p:.2f}; error por banda {np.sqrt(mejor.fun):.1f} dB")
print("  bandas (Hz):", [int(b) for b in bandas[:-1]])
print("  medida dB:  ", [round(10*np.log10(e+1e-12),1) for e in Em])
print("  calculada dB:", [round(10*np.log10(e*esc*esc+1e-12),1) for e in Ec])
json.dump(dict(T=T, L=L, r0=r0, tau=tau, p=p, esc=float(esc)), open('golpe.json', 'w'))
