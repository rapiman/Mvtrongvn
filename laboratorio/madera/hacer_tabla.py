# Escribe parches/cuenco.tabla: los tonos del cuenco (por forma) y los agudos medidos del borde (con lana y pelada).
# Formato (texto; lo leen `wam/hacer_cuenco.mjs`):
#   formas A F G          (las listas de alto, fondo y grosor de la tabla)
#   forma a f g n  f1 A1 fase1  f2 A2 fase2 ...   (a diámetro 40 cm, madera de referencia)
#   agudos lana|pelada n  hz nivel caida fase ...  (de la grabación del borde, a 40 cm)
import numpy as np, json, glob, os, itertools, sys
T = '/tmp/borde/tabla'
ALTOS = [0.30, 0.43, 0.60]; FONDOS = [0.25, 0.43, 0.60]; GROSORES = [0.005, 0.010, 0.015, 0.030]
def cargar(a, fo, g):
    p = f'{T}/a{a:.2f}_f{fo:.2f}_g{g*1000:.0f}.npz'
    return np.load(p) if os.path.exists(p) else None
def par(f, n, A):
    A = A.copy()
    for i in range(len(f) - 1):
        if n[i] == n[i + 1] and n[i] > 0 and f[i + 1] / f[i] < 1.25:
            A[i] = A[i + 1] = max(A[i], A[i + 1])
    return A
rng = np.random.default_rng(11)
lineas = ['# Mütrongün: tonos del cuenco del kultrun (laboratorio/madera). Generado; no editar a mano.',
          'formas ' + ' '.join(f'{x:g}' for x in ALTOS) + ' | ' + ' '.join(f'{x:g}' for x in FONDOS) + ' | ' + ' '.join(f'{x:g}' for x in GROSORES)]
N = 44
for a, fo, g in itertools.product(ALTOS, FONDOS, GROSORES):
    z = cargar(a, fo, g)
    nota = ''
    if z is None:
        # forma que no se pudo calcular (pared muy gruesa con fondo ancho): la de 1,5 cm, escalada como cambia
        # esa misma forma de 1,5 a 3 cm en el alto del medio
        z15 = cargar(a, fo, 0.015); r15 = cargar(0.43, fo, 0.015); r30 = cargar(0.43, fo, 0.030)
        f = z15['f'][:N] * (r30['f'][:N] / r15['f'][:N]); A = par(z15['f'], z15['n'], z15['A'])[:N]
        lineas.append(f'# la forma {a:g} {fo:g} {g:g} no se pudo calcular: estimada desde la de 1,5 cm')
    else:
        f = z['f'][:N]; A = par(z['f'], z['n'], z['A'])[:N]
    fases = rng.uniform(0, 2 * np.pi, N)
    lineas.append(f'forma {a:g} {fo:g} {g:g} {N} ' + ' '.join(f'{fi:.2f} {ai:.5f} {ph:.4f}' for fi, ai, ph in zip(f, A, fases)))
rng = np.random.default_rng(7)
for v in ('lana', 'pelada'):
    B = json.load(open(f'/tmp/borde/bandas_modelo_{v}.json')); tonos = []
    for c, lv, r, p in B:
        if c < 2000: continue
        fs = rng.uniform(c / 2 ** (1 / 6), c * 2 ** (1 / 6), 24); ph = rng.uniform(0, 2 * np.pi, 24); a = 10 ** (lv / 20) / np.sqrt(24)
        for f0, p0 in zip(fs, ph): tonos.append((f0, a, -r * rng.uniform(0.8, 1.25), p0))
    lineas.append(f'agudos {v} {len(tonos)} ' + ' '.join(f'{h:.2f} {n:.6f} {c:.1f} {p:.4f}' for h, n, c, p in tonos))
C = json.load(open('/tmp/borde/calibre.json'))
CONT = {'lana': 0.001, 'pelada': 0.0003}
lineas.append('# vara: nivel del cuero, del cuenco y de los agudos en el borde (dB) y lo que dura el contacto (s); de calibrar.py')
for v in ('lana', 'pelada'):
    lineas.append(f"vara {v} {C[v]['Gc']:g} {C[v]['Gw']:g} {C[v]['Gh']:g} {CONT[v]:g}")
lineas.append('# la pérdida de la madera (de las caídas medidas en el borde): cada tono cae 27,3·pérdida·Hz dB/s')
lineas.append('perdida 0.013')
lineas.append('# las maderas: cuánto corren los tonos (raíz de rigidez/densidad, respecto de la de referencia). ESTIMADOS.')
for n, f in [('Álamo', 1.00), ('Pino', 1.02), ('Avellano', 0.95), ('Canelo', 0.97), ('Laurel', 1.02), ('Tepa', 1.00), ('Lingue', 0.96)]:
    lineas.append(f'madera {n} {f:.2f}')
open(sys.argv[1], 'w').write('\n'.join(lineas) + '\n')
print('escrito', sys.argv[1], len(lineas), 'líneas')
