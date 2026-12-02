# EL CUERO ARRUGADO (laboratorio, 2026-12-02; JP sobre el aflojado: «le falta que deje de vibrar el cuero
# y se convierta en un golpe a algo que no vibra»).
# Medido: en el 3k la octava 100–200 Hz es un tono limpio (80–93 % de su energía en picos angostos);
# en el real no (31–37 %). Un cuero suelto y arrugado no tiene la tensión pareja: cada zona tira distinto,
# así que cada modo no es UNA frecuencia sino un racimo de frecuencias vecinas. El racimo suena un
# instante como golpe y después se desordena (las copias se desfasan) en vez de quedar cantando.
# Aquí cada modo bajo `hasta` se reparte en K copias con la frecuencia corrida al azar en ±ε (gaussiana),
# con la masa K veces mayor (cada copia se mueve 1/K y juntas suman el modo) y el estirón
# compensado para que sea el mismo.
import numpy as np
def arrugar(M, eps, K=7, hasta=400.0, semilla=3):
    rng = np.random.default_rng(semilla)
    sel = M['hz'] < hasta
    out = {}
    for c in M:
        a = M[c]
        out[c] = np.concatenate([np.repeat(a[sel], K), a[~sel]])
    n = sel.sum()
    corr = 1 + eps * rng.standard_normal(n * K)
    out['hz'] = out['hz'].astype(float).copy(); out['hz'][:n * K] *= corr
    # masa = sigma/frac → frac/K da masa ×K, así cada copia se mueve 1/K y las K suman lo mismo que el modo
    out['frac'] = out['frac'].astype(float).copy(); out['frac'][:n * K] /= K
    # el estirón suma k²·q²: K copias de q/K suman 1/K de lo que sumaba el modo; pesoS = K lo devuelve
    out['pesoS'] = np.concatenate([np.full(n * K, float(K)), np.ones((~sel).sum())])
    return out
