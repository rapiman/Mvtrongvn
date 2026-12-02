# EL ESTIRÓN DEL CUERO (laboratorio, 2026-12-02; JP sobre el aflojado: «1 dale»).
# El golpe en el tiempo, modo por modo, con la tensión que sube cuando el cuero se mueve mucho:
#   M_i (q_i'' + 2 γ_i q_i' + ω_i² (1 + β Σ_j k_j² q_j²) q_i) = f_i(t)
# Σ k_j² q_j² es cuánto se estira el cuero (el área de más que tiene al deformarse, con las formas
# normalizadas); β, cuánto sube la tensión por estirarse (cuero suelto: β grande). Con β = 0 es el
# modelo lineal de siempre. Las caídas, masas y lo que se oye de cada modo vienen del modelo
# (ms_*.json, que guarda v6.py).
import json, numpy as np
from scipy.special import jv
A = 0.2
def cargar(ruta, hasta=2500.0):
    MS = [x for x in json.load(open(ruta)) if x['hz'] < hasta]
    g = lambda k: np.array([x[k] for x in MS], float)
    return dict(m=g('m').astype(int), n=g('n').astype(int), hz=g('hz'), j=g('j'), frac=g('frac'), R=g('R'), cd=g('cd'))
def tocar(M, beta, r0=0.13, tau=0.0012, b=0.0, F0=1.0, dur=1.0, fs=88200, sigma=0.45, perdida=1.0, perdida_alta=None, corte_alto=200.0, traba=None, traba_exp=0.0):
    # traba: el roce seco de los pliegues (cuero suelto). Cada modo pierde una cantidad FIJA de velocidad
    # por segundo (no un porcentaje), así que se detiene del todo: con roce seco a_c, la velocidad pico
    # baja (2/π)·a_c por segundo y se para en T = π·V0/(2·a_c). traba = T en segundos para el (1,1);
    # los demás modos se paran en T·(hz11/hz)^traba_exp (0: todos a la vez). V0 de cada modo se mide al
    # terminar el contacto. None: sin roce seco (lo de antes).
    if traba is not None:
        _, _, _, V0 = _contacto(M, beta, r0, tau, b, F0, fs, sigma, perdida, perdida_alta, corte_alto)
        hz11 = M['hz'][(M['m'] == 1) & (M['n'] == 1)][0]
        Ti = traba * (hz11 / M['hz']) ** traba_exp
        ac = (np.pi * V0 / (2 * Ti), 0.02 * V0 + 1e-30)  # (roce, ancho del suavizado)
    else:
        ac = None
    return _sim(M, beta, r0, tau, b, F0, dur, fs, sigma, perdida, perdida_alta, corte_alto, ac)
def _contacto(M, beta, r0, tau, b, F0, fs, sigma, perdida, perdida_alta, corte_alto):
    return _sim(M, beta, r0, tau, b, F0, tau * 1.05 + 4 / fs, fs, sigma, perdida, perdida_alta, corte_alto, None, medir=True)
def _sim(M, beta, r0, tau, b, F0, dur, fs, sigma, perdida, perdida_alta, corte_alto, ac, medir=False):
    m, j = M['m'], M['j']
    k = j / A
    w0 = 2 * np.pi * M['hz']; gam = perdida * M['cd'] / 8.6859
    if perdida_alta is not None:  # otra escala para la pérdida de los tonos de arriba
        gam = np.where(M['hz'] > corte_alto, perdida_alta * M['cd'] / 8.6859, gam)
    phi = jv(m, j * r0 / A) / (A * np.abs(jv(m + 1, j)) * np.sqrt(np.pi * np.where(m == 0, 1.0, 0.5)))
    kb = k * b; disco = np.where(kb > 1e-6, 2 * jv(1, kb) / np.where(kb > 1e-6, kb, 1), 1.0)
    masa = sigma / M['frac']
    fi = phi * disco / masa
    salida = np.sqrt(M['R'])
    dt = 1 / fs; n = int(dur * fs); nt = int(tau * fs)
    q = np.zeros_like(w0); v = np.zeros_like(w0)
    y = np.empty(n); est = np.empty(n)
    k2 = k * k * M.get('pesoS', 1.0)  # pesoS: lo usa arrugas.py para que las copias de un modo estiren como uno
    vmax = np.zeros_like(w0)
    if ac is not None: ac, vs = ac
    for t in range(n):
        F = F0 * np.sin(np.pi * t / nt) if t < nt else 0.0
        S = beta * np.dot(k2, q * q)
        a = F * fi - 2 * gam * v - w0 * w0 * (1 + S) * q
        if ac is not None:  # roce seco, suavizado cerca de velocidad cero para que no tirite
            a -= ac * np.tanh(v / vs)
        v += a * dt; q += v * dt
        y[t] = np.dot(salida, v); est[t] = S
        if medir: vmax = np.maximum(vmax, np.abs(v))
    if medir:
        return y, est, fs, vmax
    return y[::2], est[::2], fs // 2
def nota(y, fs, a, b, lo=55, hi=95):
    s = y[int(a * fs):int(b * fs)] * np.hanning(int(b * fs) - int(a * fs))
    S = np.abs(np.fft.rfft(s, 1 << 18)); f = np.fft.rfftfreq(1 << 18, 1 / fs); mm = (f > lo) & (f < hi)
    return f[mm][np.argmax(S[mm])]
