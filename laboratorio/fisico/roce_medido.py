# EL ROCE COMO EN EL MODELO MEDIDO (laboratorio, 2026-12-02; JP: «lo que falta es simular bien el golpe
# [...] el sonido que se provoca al tocar el cuero [...] ve cómo lo hacíamos en el otro modelo»).
# En el modelo medido (`medir`, paso 8) el roce es lo que sobra de la grabación cuando se le sacan los
# tonos: un ruido que parte con el golpe, cae en línea recta en dB (caída en dB/s) y vive en una banda
# (la que junta del 10 al 90 % de esa energía en los primeros 60 ms). Aquí se mide igual en cada
# grabación real y se le pone al parche físico con la MISMA proporción de energía roce/tonos que tiene
# el parche medido de esa grabación (el parche medido trae los tonos a la escala de la grabación).
import re, subprocess, wave, numpy as np
TOCAR = '/home/claude/mvtrongvn/bin/tocar'
def leer_ruido(ruta):
    for l in open(ruta):
        if l.startswith('ruido'):
            return [float(x) for x in l.split()[1:5]]
def con_ruido(txt, nivel, caida, bajo, alto):
    return re.sub(r'^ruido .*$', f'ruido {nivel:.6f} {caida:.1f} {bajo:.1f} {alto:.1f}', txt, count=1, flags=re.M)
def tocar_txt(txt, dur=1.5, normalizar=False, nom='/tmp/_roce'):
    open(nom + '.parche', 'w').write(txt)
    a = [TOCAR, nom + '.wav', '--parche', nom + '.parche', '--dur', str(dur)] + (['--normalizar'] if normalizar else [])
    subprocess.run(a, check=True, capture_output=True)
    w = wave.open(nom + '.wav'); return np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(float)
def proporcion(medido):
    """Energía del roce / energía de los tonos, en el parche medido (0–1,5 s)."""
    txt = open(medido).read(); n, c, lo, hi = leer_ruido(medido)
    t = tocar_txt(con_ruido(txt, 0, c, lo, hi)); a = tocar_txt(txt)
    return float(np.sum((a - t) ** 2) / np.sum(t ** 2)), (c, lo, hi)
def poner(fisico_txt, medido):
    """El parche físico con el roce de la grabación, a la misma proporción roce/tonos."""
    R, (c, lo, hi) = proporcion(medido)
    t = tocar_txt(con_ruido(fisico_txt, 0, c, lo, hi)); u = tocar_txt(con_ruido(fisico_txt, 1.0, c, lo, hi))
    nivel = float(np.sqrt(R * np.sum(t ** 2) / np.sum((u - t) ** 2)))
    return con_ruido(fisico_txt, nivel, c, lo, hi), dict(proporcion_db=10 * np.log10(R), nivel=nivel, caida=c, bajo=lo, alto=hi)
