# EL GOLPE COMO EN EL MODELO MEDIDO (laboratorio, 2026-12-02). El roce medido solo (un ruido) sonaba «como
# un ruido nomás». En el modelo medido el sonido de tocar el cuero no es ese ruido: es el GOLPE (paso 7 de
# `medir`): tonos cortos sacados uno por uno de lo que sobra en los primeros 250 ms (el primero, en el
# kultrun normal, un golpe sordo cerca de la nota que cae 3000 dB/s) y los «agudos» (--agudos 20): por
# cada octava, tonos fijos con la energía y la caída que tiene esa octava al partir. Siempre suena igual.
# Aquí se le pone al parche físico el golpe del parche medido de la misma grabación (en Hz absolutos),
# en lugar del golpe físico (el toc y los modos altos), con la misma proporción de energía golpe/cuerpo
# que tiene el parche medido. Sin el ruido.
import re, numpy as np
from roce_medido import tocar_txt, con_ruido
def partes(txt):
    i = txt.index('\ngolpe\n'); return txt[:i + 7], [l for l in txt[i + 7:].splitlines() if l.strip() and l[0] in '0123456789-']
def base(txt): return float(re.search(r'^base ([\d.]+)', txt, re.M).group(1))
def armar(cab, filas, esc=1.0):
    return cab + ''.join(f'{r:.5f} {c:.1f} {a * esc:.6f} {f:.4f}\n' for r, c, a, f in filas)
def filas_de(lineas): return [tuple(float(x) for x in l.split()[:4]) for l in lineas]
def proporcion(medido_txt):
    t = con_ruido(medido_txt, 0, 1000, 200, 2000); cab, g = partes(t)
    cuerpo = tocar_txt(armar(cab, [])); todo = tocar_txt(t)
    return float(np.sum((todo - cuerpo) ** 2) / np.sum(cuerpo ** 2))
def poner(fisico_txt, medido_txt, bmed=None):
    """bmed: la nota con que se pasan las razones del golpe medido a Hz (por omisión, la del medido);
    para otro tambor (46 cm) se pasa la base del físico y el golpe sube o baja con la nota."""
    R = proporcion(medido_txt)
    cabf, _ = partes(fisico_txt); bf = base(fisico_txt)
    bm = base(medido_txt) if bmed is None else bmed
    gm = [(r * bm / bf, c, a, f) for r, c, a, f in filas_de(partes(con_ruido(medido_txt, 0, 1000, 200, 2000))[1])]
    cuerpo = tocar_txt(armar(cabf, [])); uno = tocar_txt(armar(cabf, gm))
    esc = float(np.sqrt(R * np.sum(cuerpo ** 2) / np.sum((uno - cuerpo) ** 2)))
    return armar(cabf, gm, esc), dict(proporcion_db=10 * np.log10(R), escala=esc, tonos=len(gm))
