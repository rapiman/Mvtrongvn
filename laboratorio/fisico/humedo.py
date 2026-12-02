import numpy as np
from modelo import Tambor
from ajuste import leer, cents
base, ton = leer('kultrun_aflojado')
def afinar(t, objetivo, T):
    for _ in range(3):
        ms = t.modos(T); f = [x for x in ms if x['m'] == 1 and x['n'] == 1][0]['hz']; T *= (objetivo / f) ** 2
    return T, t.modos(T)
for s in [0.212, 0.3, 0.45, 0.65, 0.9, 1.3]:
    t = Tambor(sigma=s, h=0.091, M=7, N=8)
    T, ms = afinar(t, base, 212 * s / 0.212)
    bajos = [x for x in ms if x['hz'] < base * 4.4 and x['n'] <= 3]
    e = []; w = []
    for f, cd, nv in ton:
        p = min(bajos, key=lambda x: abs(cents(x['hz'], f))); e.append(cents(p['hz'], f)); w.append(nv)
    e = np.array(e); w = np.array(w)
    print(f"σ {s:4.2f} kg/m²  T {T:5.0f} N/m  error pesado {np.sqrt(np.sum(w*e*e)/np.sum(w)):4.0f} cents  serie (m,1): {[round([x for x in ms if x['m']==m and x['n']==1][0]['hz']/base,2) for m in range(1,6)]}", flush=True)
print('medido:', [round(f / base, 3) for f, _, _ in ton])
