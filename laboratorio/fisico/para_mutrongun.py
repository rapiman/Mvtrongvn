# LOS PARCHES DEL KULTRUN FÍSICO PARA MÜTRONGÜN (2026-12-16). Escribe en ../../parches/ los dos
# tambores físicos, uno por vara, cada uno con sus dos afinaciones (el núcleo las mezcla con la
# Tensión, como las del kultrun medido):
#   kultrun_fisico            con lana: la receta con cuerpo (RESORTE_AIRE 0.35, FUGA01 2)
#   kultrun_fisico_sin_lana   sin lana: el mismo cuero, la vara sin lana y su golpe medido
#   ..._estirado              lo mismo con la tensión del estirado (908 N/m)
#   ..._aflojado              la 3l llevada a parche: los modos del aflojado (σ 0.45, LCUERO 150) con la
#                             fuga del modo que bombea ×3; la caída de altura (el estirón) va en
#                             2,4 semitonos y 60 ms: tocado por el núcleo, el (1,1) baja de 84 a 66 Hz
#                             como en el aflojado real (con 4, el de la medición, partía en 100 Hz)
# Uso: python3 para_mutrongun.py   (lee los parches medidos de /tmp/lab/roce, como lana_cuerpo.py)
import os, re
import golpe_medido as GM
from lana_cuerpo import v6, medido, LAB
DESTINO = os.path.join(LAB, '..', '..', 'parches')
CUERPO = dict(RESORTE_AIRE=0.35, FUGA01=2)   # (PERFIL_CUENCO 0.12 y RADQ 0.5 los pone v6() de lana_cuerpo)
def sin_bajos(mt):
    """El golpe medido sin sus tonos bajo 150 Hz: ese «tum» lo hace el cuero con cuerpo."""
    cab, g = GM.partes(mt); b = GM.base(mt)
    return GM.armar(cab, [t for t in GM.filas_de(g) if t[0] * b >= 150])
def poner_cabeza(txt, nombre, raiz, caida=None, nota=''):
    txt = re.sub(r'^nombre .*$', f'nombre {nombre}', txt, count=1, flags=re.M)
    txt = re.sub(r'^raiz .*$', f'raiz {raiz:.2f}', txt, count=1, flags=re.M)
    if caida: txt = re.sub(r'^caida .*$', f'caida {caida[0]:.3f} {caida[1]:.2f}', txt, count=1, flags=re.M)
    return f'# Mütrongün — kultrun FÍSICO (laboratorio/fisico/para_mutrongun.py). {nota}\n' + txt.split('\n', 1)[1]
def corrido(mt, base_nueva):
    """El golpe sin lana medido (nota 125 Hz) corrido a la nota de otro cuero."""
    return GM.base(mt) * base_nueva / 125.0
def recetas():
    sl = medido('sinlana')
    # normal
    con = v6(0.19, 0.13, 0.0025, CABEZA=0.03, **CUERPO)
    yield 'kultrun_fisico', poner_cabeza(GM.poner(con, sin_bajos(medido('normal')))[0], 'Kultrun físico, con lana', 48, nota='Normal con cuerpo, vara con lana.')
    sin = v6(0.19, 0.13, 0.0016, CABEZA=0.0, TFIJA=735, **CUERPO)
    yield 'kultrun_fisico_sin_lana', poner_cabeza(GM.poner(sin, sl, corrido(sl, GM.base(sin)))[0], 'Kultrun físico, sin lana', 48, nota='Normal con cuerpo, vara sin lana.')
    # estirado
    con = v6(0.19, 0.13, 0.0025, CABEZA=0.03, TFIJA=908.4, **CUERPO)
    yield 'kultrun_fisico_estirado', poner_cabeza(GM.poner(con, sin_bajos(medido('estirado')))[0], 'Kultrun físico, con lana, estirado', 50, caida=(1, 45), nota='Estirado (908 N/m), vara con lana.')
    sin = v6(0.19, 0.13, 0.0016, CABEZA=0.0, TFIJA=908.4, **CUERPO)
    yield 'kultrun_fisico_sin_lana_estirado', poner_cabeza(GM.poner(sin, sl, corrido(sl, GM.base(sin)))[0], 'Kultrun físico, sin lana, estirado', 50, caida=(1, 45), nota='Estirado (908 N/m), vara sin lana.')
    # aflojado
    afl = dict(F11=65.5, LCUERO=150, FUGA01=3)
    con = v6(0.45, 0.15, 0.0008, **afl)
    yield 'kultrun_fisico_aflojado', poner_cabeza(GM.poner(con, medido('aflojado'))[0], 'Kultrun físico, con lana, aflojado', 36, caida=(2.4, 60), nota='Aflojado (la 3l como parche), vara con lana.')
    sin = v6(0.45, 0.15, 0.0005, **afl)
    yield 'kultrun_fisico_sin_lana_aflojado', poner_cabeza(GM.poner(sin, sl, corrido(sl, GM.base(sin)))[0], 'Kultrun físico, sin lana, aflojado', 36, caida=(2.4, 60), nota='Aflojado (la 3l como parche), vara sin lana.')
if __name__ == '__main__':
    for nom, txt in recetas():
        open(os.path.join(DESTINO, nom + '.parche'), 'w').write(txt); print(nom, 'base', GM.base(txt))
