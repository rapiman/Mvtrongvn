# Del modelo físico a un .parche, para tocarlo con `bin/tocar` y compararlo de oído con el medido.
#
# Lo que pone la física: la altura de cada tono, cuánto se apaga por el aire, y cuánto lo excita el
# golpe según el LUGAR del palo (la forma del modo en ese punto) y lo que DURA el contacto (un
# contacto corto excita más arriba). Lo que se ajusta con el kultrun en la afinación buscada (una
# vez, y queda igual para las otras): las pérdidas del cuero y el amarre, el lugar del golpe, el
# contacto y la inclinación del micrófono. Lo que todavía se toma del parche medido: la caída de
# altura del principio (el estirón del golpe).
import sys, json, numpy as np
from scipy.special import jv, jn_zeros
from scipy.optimize import minimize
from modelo import Tambor, RHO
from ajuste import leer, cents

A, H, SIGMA = 0.2, 0.091, 0.212
MAXHZ = 5000


def modos_altos(T, desde_hz):
    # sobre lo que resuelve el modelo completo, la membrana con el aire como masa agregada
    # (afuera y adentro, ρ/k cada uno): arriba el aire casi no pesa
    sal = []
    for m in range(0, 40):
        for n, j in enumerate(jn_zeros(m, 40), 1):
            k = j / A
            ma = RHO / k * (1 + 1 / np.tanh(k * H))
            hz = np.sqrt(T * k * k / (SIGMA + ma)) / (2 * np.pi)
            if hz > MAXHZ:
                break
            if hz > desde_hz:
                sal.append(dict(m=m, n=n, hz=hz, rad=0.0, k=k, j=j, frac=SIGMA / (SIGMA + ma)))
    return sal


def todos(t, T):
    bajos = t.modos(T)
    tope = max(x['hz'] for x in bajos if x['n'] <= 3)
    for x in bajos:
        x['j'] = jn_zeros(x['m'], x['n'])[-1]
    bajos = [x for x in bajos if x['hz'] <= tope]
    return bajos + modos_altos(T, tope)


def niveles(ms, r0, tau, p, f0):
    # excitación: la forma del modo donde pega el palo (normalizada) × el espectro del contacto ×
    # una inclinación (lo que oye el micrófono); los modos con m > 0 se reparten entre seno y
    # coseno: se cuentan una vez (el par suena junto)
    out = []
    for x in ms:
        m, j = x['m'], x['j']
        forma = jv(m, j * r0 / A) / abs(jv(m + 1, j)) / np.sqrt(np.pi * (2 if m == 0 else 1))
        w = 2 * np.pi * x['hz']
        # el contacto no es un medio seno exacto (el cuero cede distinto según cuánto se hunde):
        # se promedia su espectro con contactos de ±25 %, lo que rellena los huecos de uno exacto
        cs = []
        for tt in tau * np.linspace(0.75, 1.25, 9):
            u = w * tt / np.pi
            cs.append(abs(np.cos(w * tt / 2) / (1 - u * u)) if abs(1 - u * u) > 1e-6 else np.pi / 4)
        contacto = float(np.sqrt(np.mean(np.square(cs))))
        out.append(abs(forma) * contacto * (x['hz'] / f0) ** p)
    return np.array(out)


def caidas(ms, L, B=0.0, F0=400.0):
    # lo que se lleva el aire (calculado) + lo que pierde el cuero y el amarre (L dB/s, en la parte
    # de la energía que está en el cuero) + el roce interno del cuero, que crece con la altura
    # desde F0 (B · √(f − F0) dB/s; ajustado a los agudos medidos con `medir --agudos`)
    return np.array([x['rad'] + L * x['frac'] + B * np.sqrt(max(0.0, x['hz'] - F0)) for x in ms])


def contacto_directo(tau):
    # EL «TOC» DEL PALO: la fuerza misma mientras el palo toca el cuero (medio seno de τ). No es un
    # tono del cuero: es el empujón. Se escribe como un tono que sube y se apaga igual que ese
    # medio seno (se ajusta numéricamente a su forma): altura y caída salen de τ.
    from scipy.optimize import minimize as mini
    t = np.linspace(0, 4 * tau, 800)
    pulso = np.where(t < tau, np.sin(np.pi * t / tau), 0.0)
    def err(v):
        a, al, f = v
        return np.sum((pulso - a * np.exp(-al * t) * np.sin(2 * np.pi * f * t)) ** 2)
    o = mini(err, [1.5, 1 / tau, 1 / (2 * tau)], method='Nelder-Mead')
    a, al, f = o.x
    return f, al * 8.6859


def escribir(nombre, titulo, base, raiz, ms, nv, cd, fases, medido, ruta, extra=()):
    # el parche: los tonos bajo 3,6 veces la nota en el cuerpo; los de arriba, en el golpe
    with open(ruta, 'w') as f:
        f.write(f"# Mütrongün — parche CALCULADO con el modelo físico del laboratorio (laboratorio/fisico): {titulo}\n")
        f.write(f"nombre {nombre}\nbase {base:.4f}\nraiz {raiz:.2f}\ncorte 99.000\n")
        f.write(f"caida {medido['caidaSt']:.3f} {medido['caidaMs']:.2f}\nretumbo 0.00\nsaturar 0.00\nruido 0.000000 1000.0 200.0 2000.0\ncuerpo\n")
        cuerpo = [(x, a, c, fa) for x, a, c, fa in zip(ms, nv, cd, fases) if x['hz'] < base * 3.6]
        golpe = [(x, a, c, fa) for x, a, c, fa in zip(ms, nv, cd, fases) if x['hz'] >= base * 3.6]
        for x, a, c, fa in cuerpo:
            f.write(f"{x['hz'] / base:.5f} {c:.1f} {a:.6f} {fa:.4f}\n")
        f.write("golpe\n")
        for hz, c, a, fa in extra:  # el toc del palo
            f.write(f"{hz / base:.5f} {c:.1f} {a:.6f} {fa:.4f}\n")
        for x, a, c, fa in golpe:
            if a > 1e-4:
                f.write(f"{x['hz'] / base:.5f} {c:.1f} {a:.6f} {fa:.4f}\n")


def leer_todo(nombre):
    d = dict(cuerpo=[], golpe=[])
    parte = None
    for l in open(f'../../parches/{nombre}.parche'):
        p = l.split()
        if not p or l.startswith('#'):
            continue
        if p[0] in ('cuerpo', 'golpe'):
            parte = p[0]
            continue
        if parte:
            d[parte].append(tuple(map(float, p)))
        elif p[0] == 'caida':
            d['caidaSt'], d['caidaMs'] = float(p[1]), float(p[2])
        elif p[0] in ('base', 'raiz'):
            d[p[0]] = float(p[1])
    return d
