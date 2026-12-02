import json, numpy as np
from scipy.special import jv
from modelo import Tambor
from hacer_parche import todos, niveles, caidas, escribir, leer_todo, A, H, SIGMA
g = json.load(open('golpe.json'))
t = Tambor(sigma=SIGMA, h=H, M=7, N=8)
for nombre, T, titulo in [('kultrun', g['T'], 'el kultrun de JP en la afinación buscada'), ('kultrun_estirado', 1035.0, 'muy estirado: solo cambia la tensión'), ('kultrun_aflojado', 212.0, 'aflojado: solo cambia la tensión')]:
    med = leer_todo(nombre)
    ms = todos(t, T)
    f11 = [x for x in ms if x['m'] == 1 and x['n'] == 1][0]['hz']
    nv = niveles(ms, g['r0'], g['tau'], g['p'], f11) * g['esc']
    signo = [np.sign(jv(x['m'], x['j'] * g['r0'] / A)) for x in ms]
    fases = [0.0 if s >= 0 else np.pi for s in signo]
    cd = caidas(ms, g['L'], g.get('B', 0.0), g.get('F0', 400.0))
    # EL AMARRE IRREGULAR: el cuero amarrado con tientos no queda igual de tenso en todo el borde,
    # y cada modo con rayas (m > 0) se parte en dos tonos casi iguales, que baten (la modulación
    # de la cola). Cuánto se parte crece con m (δ = ε·(m² − 1): la nota (1,1) casi no se parte, como en la grabación); el golpe reparte su fuerza entre los
    # dos según el ángulo donde pega (θ).
    eps, th = g.get('EPS', 0.0), g.get('THETA', 0.6)
    if eps > 0:
        ms2, nv2, cd2, fa2 = [], [], [], []
        for x, a, c, fa in zip(ms, nv, cd, fases):
            if x['m'] == 0:
                ms2.append(x); nv2.append(a); cd2.append(c); fa2.append(fa)
                continue
            d = eps * (x['m'] ** 2 - 1)
            for s, peso in ((-1, abs(np.cos(x['m'] * th))), (1, abs(np.sin(x['m'] * th)))):
                y = dict(x); y['hz'] = x['hz'] * (1 + s * d / 2)
                ms2.append(y); nv2.append(a * peso); cd2.append(c); fa2.append(fa)
        ms, nv, cd, fases = ms2, np.array(nv2), np.array(cd2), fa2
    ruta = f'fisico_{nombre}.parche'
    escribir(f'{nombre} (físico)', titulo + f'; T = {T:.0f} N/m, σ = {SIGMA} kg/m², cuenco de {H*100:.1f} cm', f11, med['raiz'], ms, nv, cd, fases, med, ruta, extra=[(g['toc']['hz'], g['toc']['caida'], g['toc']['nivel'], 0.0)])
    print(nombre, 'nota', round(f11, 1), len(ms), 'tonos con los partidos;', 'Hz (medida', med['base'], ')', len(ms), 'tonos')
