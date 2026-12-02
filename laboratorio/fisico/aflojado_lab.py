# Ayudas del laboratorio del aflojado (2026-12-02), para no perderlas cuando el kernel se reinicia.
# La receta 3l: estirón (β = 50/S0) + roce del cuero arrugado (ruido 200–1000 Hz que sigue al estiramiento,
# nivel 0.6) + fuga de aire por el amarre (pérdida del modo (0,1) ×3), pérdidas ×0.8, contacto 0.8 ms.
import sys, json, wave, subprocess, numpy as np
LAB = '/home/claude/mvtrongvn/laboratorio/fisico'
sys.path.insert(0, LAB)
import labutil as L, estiron
from scipy.signal import butter, sosfiltfilt, sosfilt, hilbert
FS = 44100
OCT = [(50, 100), (100, 200), (200, 400), (400, 800), (800, 1600), (1600, 3200), (3200, 6400)]
TS = [0.005, 0.05, 0.15, 0.3, 0.5, 0.8]
def env_db(x, fs=FS):
    """Nivel de cada octava en los tiempos TS, en dB respecto del golpe más fuerte (piso -80)."""
    o = []
    for lo, hi in OCT:
        z = sosfiltfilt(butter(3, [lo, hi], 'band', fs=fs, output='sos'), x)
        e = sosfiltfilt(butter(2, 20, fs=fs, output='sos'), np.abs(hilbert(z)))
        o.append([20 * np.log10(max(np.mean(e[int(t * fs):int(t * fs) + 441]), 1e-12)) for t in TS])
    E = np.array(o); return np.maximum(E - E[:, 0].max(), -80)
XA = L.leer_inicio('/tmp/lab/real_m1_66.wav'); ER = env_db(XA)
M0 = estiron.cargar('/tmp/lab/ms_aflojado.json')
S0 = json.load(open(f'{LAB}/estiron_aflojado.json'))['S0']
S01 = (M0['m'] == 0) & (M0['n'] == 1)
RUIDO = np.random.default_rng(7).standard_normal(int(1.5 * FS) + 10)
def armar_3l(tau=0.0008, fuga=3.0, perdida=0.8, roce=(200, 1000, 0.6), r0=0.15):
    M = {k: v.copy() for k, v in M0.items()}; M['cd'] = M['cd'].astype(float); M['cd'][S01] *= fuga
    y0, est, f = estiron.tocar(M, 50 / S0, r0=r0, tau=tau, dur=1.5, perdida=perdida)
    lo, hi, G = roce
    rb = sosfilt(butter(2, [lo, hi], 'band', fs=f, output='sos'), RUIDO[:len(y0)]); rb /= np.abs(rb).max()
    y = y0 / np.abs(y0).max() + G * rb * est / est.max(); return y / np.abs(y).max()
OD = '/tmp/lab/kultrun_tres_afinaciones'
def mp3(y, nom):
    w = f'/tmp/{nom}.wav'; z = (y * 0.9 * 32767).astype(np.int16)
    with wave.open(w, 'wb') as f:
        f.setnchannels(1); f.setsampwidth(2); f.setframerate(FS); f.writeframes(z.tobytes())
    subprocess.run(['ffmpeg', '-nostdin', '-y', '-loglevel', 'error', '-i', w, '-b:a', '192k', f'{OD}/{nom}.mp3'], check=True)
