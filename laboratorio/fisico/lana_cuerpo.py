# LA LANA, EL CUERPO Y LOS RITMOS (laboratorio, 2026-12-03/04). Recetas para rehacer los parches de
# parches/ que no salen directo de v6.py. Uso: python3 lana_cuerpo.py <receta> (sin argumento, todas).
#   normal_sinlana_mismo_cuero: la vara sin lana sobre el MISMO cuero que la con lana (735 N/m, golpe a 13 cm)
#   normal_mas_lana / normal_menos_lana: otra cantidad de lana (cabeza y contacto) y el golpe medido filtrado
#   normal_cuerpo: el modo que bombea (0,1) bajo la nota y apagado (RESORTE_AIRE 0.35, FUGA01 2), el golpe medido
#                  sin sus tonos bajo 150 Hz. El micrófono a 30 cm (proximidad()) se aplica al sonido, no al parche.
# El sin lana del aflojado no es un parche (sale de estiron.py): aflojado_sinlana().
import os, sys, subprocess, numpy as np
LAB = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, LAB)
import golpe_medido as GM
from roce_medido import con_ruido
MEDIDO = '/tmp/lab/roce'   # parches medidos de las grabaciones (copias en parches/medido_*.parche)
def v6(sigma, r0, tau, **env):
    e = dict(os.environ, PYTHONPATH=LAB, PERFIL_CUENCO='0.12', RADQ='0.5', **{k: str(v) for k, v in env.items()})
    e.pop('PYTHONSAFEPATH', None)
    r = subprocess.run(['python3', 'v6.py', str(sigma), str(r0), str(tau)], cwd=LAB, capture_output=True, text=True, env=e)
    if r.returncode: raise RuntimeError(r.stderr[-600:])
    return open(f'{LAB}/fisico_kultrun_v6.parche').read()
def contacto(f, tau):
    """Lo que deja pasar el contacto de medio seno de τ (promediado ±25 %), como niveles() de v6.py."""
    w = 2 * np.pi * f; cs = []
    for tt in tau * np.linspace(0.75, 1.25, 9):
        u = w * tt / np.pi; cs.append(abs(np.cos(w * tt / 2) / (1 - u * u)) if abs(1 - u * u) > 1e-6 else np.pi / 4)
    return np.sqrt(np.mean(np.square(cs)))
def medido(nom): return open(f'{MEDIDO}/{nom}.parche').read()
def otra_lana(cabeza, tau, tau_medido=0.0025):
    ft = v6(0.19, 0.13, tau, CABEZA=cabeza)
    txt, _ = GM.poner(ft, medido('normal')); bf = GM.base(ft)
    cab, g = GM.partes(txt)
    return GM.armar(cab, [(r, c, a * contacto(r * bf, tau) / contacto(r * bf, tau_medido), f) for r, c, a, f in GM.filas_de(g)])
def normal_sinlana_mismo_cuero():
    ft = v6(0.19, 0.13, 0.0016, CABEZA=0.0, TFIJA=735)
    mt = medido('sinlana')
    return GM.poner(ft, mt, GM.base(mt) * GM.base(ft) / 125.0)[0]   # el golpe sin lana, de 125 Hz a la nota de este cuero
def normal_cuerpo():
    ft = v6(0.19, 0.13, 0.0025, CABEZA=0.03, RESORTE_AIRE=0.35, FUGA01=2)
    mt = medido('normal'); cab, g = GM.partes(mt); b = GM.base(mt)
    return GM.poner(ft, GM.armar(cab, [t for t in GM.filas_de(g) if t[0] * b >= 150]))[0]
def proximidad(x, fs=44100, r=0.3):
    """Micrófono cardioide a r metros (supuesto): |H| = sqrt(1 + 1/(2kr)²)."""
    X = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / fs); k = 2 * np.pi * np.maximum(f, 1) / 343
    return np.fft.irfft(X * np.sqrt(1 + 1 / (2 * k * r) ** 2), len(x))
def aflojado_sinlana():
    """Tonos del aflojado 3l con contacto 0,5 ms + el golpe medido sin lana corrido a 65,5 Hz."""
    import aflojado_lab as A, estiron
    mt = medido('sinlana'); R = GM.proporcion(mt); g = GM.filas_de(GM.partes(con_ruido(mt, 0, 1000, 200, 2000))[1])
    M = {k: v.copy() for k, v in A.M0.items()}; M['cd'] = M['cd'].astype(float); M['cd'][A.S01] *= 3.0
    y0, est, fs = estiron.tocar(M, 50 / A.S0, r0=0.15, tau=0.0005, dur=1.5, perdida=0.8)
    t = np.arange(len(y0)) / fs; bm = GM.base(mt) * 65.5 / 125.0
    yg = sum(a * np.exp(-c / 8.6859 * t) * np.sin(2 * np.pi * r * bm * t + f) for r, c, a, f in g)
    y = y0 + np.sqrt(R * np.sum(y0 ** 2) / np.sum(yg ** 2)) * yg; return y / np.abs(y).max(), fs
def ritmo(golpes, patron, paso=0.36, fs=44100):
    """patron: letras de golpes (dict letra -> señal) y X para silencio. Los golpes se suman."""
    L = max(len(v) for v in golpes.values()); n = int(paso * fs); y = np.zeros(n * len(patron) + L)
    for i, c in enumerate(patron):
        if c in golpes: y[i * n:i * n + len(golpes[c])] += golpes[c]
    return y / np.abs(y).max()
RECETAS = dict(normal_sinlana_mismo_cuero=normal_sinlana_mismo_cuero, normal_cuerpo=normal_cuerpo,
               normal_mas_lana=lambda: otra_lana(0.045, 0.0035), normal_menos_lana=lambda: otra_lana(0.015, 0.0019))
if __name__ == '__main__':
    for nom in (sys.argv[1:] or RECETAS):
        open(f'{LAB}/parches/fisico_{nom}.parche', 'w').write(RECETAS[nom]()); print('parches/fisico_' + nom + '.parche')
