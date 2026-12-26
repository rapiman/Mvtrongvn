# Niveles del golpe en el borde para el núcleo: cuánto del cuero (Gc), del cuenco (Gw) y de los agudos (Gh),
# en la escala del modelo, comparando con las tomas de hoy (todas con la misma ganancia: el borde contra el cuero).
import numpy as np, subprocess, json
from scipy.io import wavfile
from scipy.signal import resample_poly
sr = 48000
G = '/mnt/user-data/uploads/grabaciones/'
def crudo(p):
    s, x = wavfile.read(p); x = x.astype(float) / 2 ** 31
    if x.ndim > 1: x = x[:, 0]
    return x
def onsets(x, min_gap=0.2):
    h = 128; n = 256; e = np.array([np.sum(x[i:i + n] ** 2) for i in range(0, len(x) - n, h)])
    le = 10 * np.log10(e + 1e-20); r = np.r_[0, np.diff(le)]; thr = np.percentile(le, 99) - 30; on = []
    for i in range(1, len(le)):
        if r[i] > 6 and le[i] > thr and (not on or (i - on[-1]) * h / sr > min_gap): on.append(i)
    out = []
    for i in on:
        a = max(0, i * h - 512); seg = np.abs(x[a:a + 1536]); p = seg.max(); out.append(a + int(np.argmax(seg > 0.1 * p)))
    o = np.array(out)
    return [a for j, a in enumerate(o) if (j + 1 == len(o) or (o[j + 1] - a) / sr >= 0.4) and a + int(.4 * sr) < len(x)]
N = 1 << 15; fN = np.fft.rfftfreq(N, 1 / sr)
fc = 125 * 2 ** (np.arange(0, 19) / 3)
def pot(s): return np.abs(np.fft.rfft(s * np.hanning(len(s)), N)) ** 2
def tercios(P): return np.array([10 * np.log10(np.mean(P[(fN >= c / 2 ** (1 / 6)) & (fN < c * 2 ** (1 / 6))]) + 1e-30) for c in fc])
VENT = [(0, .03), (.03, .15), (.15, .4)]
def real_t(x, L): return [tercios(np.mean([pot(x[o + int(a * sr):o + int(b * sr)]) for o in L], 0)) for a, b in VENT]
def mod_t(y): return [tercios(pot(y[int(a * sr):int(b * sr)])) for a, b in VENT]
def tocar(lana, lugar, finos='', nota=50.82, dur=0.8):
    out = '/tmp/borde/cal.wav'
    f = f'lana={lana},lugar={lugar}' + (',' + finos if finos else '')
    subprocess.run(['/tmp/gh_mvt/bin/tocar', out, f'{nota}@0', '--parche', 'kultrun_fisico', '--fino', f, '--dur', str(dur)], check=True, capture_output=True, cwd='/tmp/gh_mvt')
    s, x = wavfile.read(out); x = x.astype(float) / 32767
    if s != sr: x = resample_poly(x, sr, s)
    return x
# --- el cuenco y los agudos, con las mismas cuentas que el núcleo ---
def leer_tabla(p='/tmp/gh_mvt/parches/cuenco.tabla'):
    formas = {}; agudos = {}
    for l in open(p):
        t = l.split()
        if not t or t[0].startswith('#'): continue
        if t[0] == 'forma':
            a, fo, g, n = float(t[1]), float(t[2]), float(t[3]), int(t[4]); v = np.array(t[5:5 + 3 * n], float).reshape(n, 3); formas[(a, fo, g)] = v
        elif t[0] == 'agudos':
            n = int(t[2]); agudos[t[1]] = np.array(t[3:3 + 4 * n], float).reshape(n, 4)
    return formas, agudos
FORMAS, AGUDOS = leer_tabla()
CONTACTO = {'lana': 0.001, 'pelada': 0.0003}
ETA = 0.013
def contacto(f, T):
    x = f * T; d = 1 - 4 * x * x
    return np.where(np.abs(d) > 1e-6, np.abs(np.cos(np.pi * x) / np.where(np.abs(d) > 1e-6, d, 1)), np.pi / 4)
def sintesis(tonos, dur=0.8):
    t = np.arange(int(dur * sr)) / sr; y = np.zeros_like(t)
    for hz, niv, cai, fa in tonos:
        y += niv * np.sin(2 * np.pi * hz * t + fa) * 10 ** (-cai * t / 20)
    return y
def cuenco_tonos(v, D=0.40, forma=(0.43, 0.43, 0.015), fmad=1.0):
    F = FORMAS[forma]; esc = (0.40 / D) * fmad
    return [(f * esc, A * contacto(f * esc, CONTACTO[v]), 27.3 * ETA * f * esc, ph) for f, A, ph in F]
def agudos_tonos(v, D=0.40):
    return [(h * (0.40 / D), n, c, ph) for h, n, c, ph in AGUDOS[v]]
if __name__ == '__main__':
    res = {}
    for v, lana, cue, bor in [('lana', 1, 'kultrun_lana_toma1', 'kultrun_borde_lana_toma1'), ('pelada', 0, 'kultrun_pelada_toma1', 'kultrun_borde_pelada_toma1')]:
        xc = crudo(G + cue + '.wav'); xb = crudo(G + bor + '.wav'); Lc = onsets(xc); Lb = onsets(xb)
        Rc = real_t(xc, Lc); Rb = real_t(xb, Lb)
        Mc = mod_t(tocar(lana, 0.65))
        # escala del modelo: el golpe al cuero del modelo contra el real (promedio de las bandas 125 Hz–4 kHz, 0–150 ms)
        sel = slice(0, 16)
        K = np.mean(np.r_[Mc[0][sel] - Rc[0][sel], Mc[1][sel] - Rc[1][sel]])
        T = [r + K for r in Rb]  # el borde real, en la escala del modelo
        C = tocar(lana, 0.97, 'golpeDb=-120,roceDb=-120'); W = sintesis(cuenco_tonos(v)); H = sintesis(agudos_tonos(v))
        def err(gc, gw, gh):
            y = 10 ** (gc / 20) * C + 10 ** (gw / 20) * W + 10 ** (gh / 20) * H
            M = mod_t(y); return np.sqrt(np.mean([np.mean((t - m) ** 2) for t, m in zip(T, M)])), [m - t for t, m in zip(T, M)]
        gc, gw, gh = -15.0, -10.0, -25.0
        for vuelta in range(3):
            gc = min(np.arange(-40, 1, 1.0), key=lambda x: err(x, gw, gh)[0])
            gw = min(np.arange(-40, 12, 1.0), key=lambda x: err(gc, x, gh)[0])
            gh = min(np.arange(-60, 0, 1.0), key=lambda x: err(gc, gw, x)[0])
        e, d = err(gc, gw, gh); best = (e, gc, gw, gh, d)
        e, gc, gw, gh, d = best
        res[v] = dict(Gc=float(gc), Gw=float(gw), Gh=float(gh), K=float(K), error=float(e))
        print(f'{v}: K {K:+.1f} dB; cuero {gc:+.0f} dB, cuenco {gw:+.0f} dB, agudos {gh:+.0f} dB; error {e:.1f} dB')
        for (a, b), dd in zip(VENT, d): print(f'   {int(a*1000):3d}-{int(b*1000):3d}ms ' + ' '.join(f'{x:4.0f}' for x in dd))
    json.dump(res, open('/tmp/borde/calibre.json', 'w'), indent=1)
