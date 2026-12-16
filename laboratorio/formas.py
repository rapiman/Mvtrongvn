# LAS FORMAS DE LOS TONOS EN EL CUERO (0.11.0, el lugar del golpe; JP: «aproximada y vamos viendo»).
# A cada tono del cuerpo de cada parche de parches/ le pone su forma en el cuero —el orden de Bessel m
# y el cero z = j_mn— como séptima y octava columna. Es una estimación: el tono va a la forma de la
# membrana ideal cuya altura (j_mn / j_11, con la nota del parche en el (1,1)) le queda más cerca. El
# tono que se transforma (el del aire del cuenco, en el kultrun físico) es siempre el (0,1).
# Los parches no dicen dónde se golpearon: se supone el mismo lugar para todos (`lugar` 0,65 del radio;
# el kultrun físico se calculó golpeado a 13 de 20 cm, 0,65).
# Uso: python3 laboratorio/formas.py   (desde la raíz del repo; reescribe parches/*.parche)
import glob, math
from scipy.special import jn_zeros
J11 = jn_zeros(1, 1)[0]
FORMAS = [(m, z) for m in range(0, 40) for z in jn_zeros(m, 30)]
def forma(r):
    return min(FORMAS, key=lambda c: abs(math.log(r) - math.log(c[1] / J11)))
for ruta in sorted(glob.glob('parches/*.parche')):
    txt = open(ruta).read()
    cab, resto = txt.split('cuerpo\n', 1); cuerpo, golpe = resto.split('golpe\n', 1)
    filas = []
    for l in cuerpo.strip().split('\n'):
        p = l.split()
        r, c, n, f = p[:4]
        su, sm = (p[4], p[5]) if len(p) >= 6 else ('0', '0')
        m, z = (0, jn_zeros(0, 1)[0]) if float(su) != 0 else forma(float(r))
        filas.append(f'{r} {c} {n} {f} {su} {sm} {m} {z:.5f}')
    open(ruta, 'w').write(cab + 'cuerpo\n' + '\n'.join(filas) + '\ngolpe\n' + golpe)
    print(ruta, len(filas))
