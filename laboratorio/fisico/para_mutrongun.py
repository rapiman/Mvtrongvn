# LOS PARCHES DEL KULTRUN FÍSICO PARA MÜTRONGÜN (2026-12-16). Escribe en ../../parches/ los dos
# tambores físicos, uno por vara, cada uno con sus dos afinaciones (el núcleo las mezcla con la
# Tensión, como las del kultrun medido):
#   kultrun_fisico            con lana: la receta con cuerpo (RESORTE_AIRE 0.4, FUGA01 0.55, el (0,1) que se transforma)
#   kultrun_fisico_sin_lana   la vara pelada: el mismo parche con lana, con lo que cambia la vara (pelar(), 0.9.1)
#   ..._estirado              lo mismo con la tensión del estirado (908 N/m)
#   ..._aflojado              la 3l llevada a parche: los modos del aflojado (σ 0.45, LCUERO 150) con la
#                             fuga del modo que bombea ×3; la caída de altura (el estirón) va en
#                             2,4 semitonos y 60 ms: tocado por el núcleo, el (1,1) baja de 84 a 66 Hz
#                             como en el aflojado real (con 4, el de la medición, partía en 100 Hz)
# Uso: python3 para_mutrongun.py   (lee los parches medidos de /tmp/lab/roce, como lana_cuerpo.py)
import os, re
import golpe_medido as GM
from lana_cuerpo import v6, medido, LAB
import lana_cuerpo as LC
DESTINO = os.path.join(LAB, '..', '..', 'parches')
# 2026-12-16 (0.8.0): el aire del cuenco deja el (0,1) en 127 Hz, como en la real (con 0.35 quedaba en
# 120 y batía con el (1,1) de 128: se cancelaban y el grave se apagaba a los 35 ms); escapa menos aire
# (FUGA01 0.55: el amarre casi no deja salir aire, foto de JP) y el grave dura como en la real.
# 0.8.1: FUGA01 0.43 (el grave pierde 38 dB/s): JP, con el ritmo normal-despacio-silencio, «un poco
# menos sostenido» que 0.34 y más que 0.55 (que sonaba «despacio», débil: el cuerpo caía 5 dB de más).
CUERPO = dict(RESORTE_AIRE=0.4, FUGA01=0.43)   # (PERFIL_CUENCO 0.12 y RADQ 0.5 los pone v6() de lana_cuerpo)
# EL TONO QUE SE TRANSFORMA (JP: «el golpe hace un tono grave que se va convirtiendo en otra cosa»).
# En la real el grave parte en ~145 Hz y baja a 128 en ~300 ms. El (0,1) sube más mientras más fuerte
# vibra (va con la amplitud al cuadrado), así que baja en la MITAD de lo que tarda en apagarse: eso
# sale del modelo. Cuánto sube (SUBE01 semitonos) es un ajuste a la real: el modelo no conoce la
# elasticidad del cuero. Medido de oído y en la banda grave: 1,5.
SUBE01 = 1.5
# EL «PAUM» Y NO «TAAN» (0.8.1, JP: «el real suena más paum pum y el modelo taan dan»). Medido por
# bandas contra la real: el cuero real apaga antes sus tonos agudos (sobre 1 kHz seguían sonando 8 a 10 dB
# de más: la «aa»); con lana el golpe tiene menos clic (sobre 1 kHz, 13 dB de más en los primeros 5 ms:
# la «t») y más «u» (250 a 500 Hz, 5 dB de menos), y sube más blando. Con todo eso el error medio por
# banda y tramo bajó de 4,2 a 2,2 dB. JP, de la versión con más cambios: «quedó más opaco»; de esta:
# «está bueno». Son ajustes de oído y de medición, no salen del modelo.
CUERO_AGUDO = 1.6      # por cuánto se multiplica la caída de los tonos del cuerpo sobre 1 kHz (el cuero)
LANA_CLIC_DB = -5      # dB a los tonos del golpe sobre 1 kHz (vara con lana)
LANA_U_DB = 4          # dB a los tonos de 250 a 500 Hz, cuerpo y golpe (vara con lana)
LANA_SUBIDA = 1.5      # la subida del principio, más blanda (vara con lana; línea «subida» del parche)
def paum(txt, lana):
    cab, resto = txt.split('cuerpo\n', 1); cuerpo, golpe = resto.split('golpe\n', 1)
    bf = GM.base(txt)
    def seccion(sec, es_golpe):
        out = []
        for l in sec.strip().split('\n'):
            p = l.split(); hz = float(p[0]) * bf; c = float(p[1]); a = float(p[2])
            if hz >= 1000:
                if not es_golpe: c *= CUERO_AGUDO
                elif lana: a *= 10 ** (LANA_CLIC_DB / 20)
            elif lana and 250 <= hz < 500: a *= 10 ** (LANA_U_DB / 20)
            p[1] = f'{c:.1f}'; p[2] = f'{a:.6f}'; out.append(' '.join(p))
        return '\n'.join(out)
    if lana: cab = cab.rstrip('\n') + f'\nsubida {LANA_SUBIDA:.2f}\n'
    return cab + 'cuerpo\n' + seccion(cuerpo, False) + '\ngolpe\n' + seccion(golpe, True) + '\n'
# LA VARA PELADA (0.9.1). Es EL MISMO tambor (JP: «no debería cambiar el tono del retumbo ni nada de
# eso, sino sonar más seco y más a cuero, versus la lana que regala un golpe grave»): sale del parche con
# lana de la misma afinación, y solo cambia lo que hace la vara:
#   - toca el cuero menos rato (1,6 ms y no 2,5): cuerpo y golpe por lo que deja pasar ese contacto;
#   - sin lo de la lana: sin el «tum» (los tonos del golpe bajo 150 Hz), sin la «u», sin el «menos clic»
#     y sin la subida blanda;
#   - el chasquido de la madera, que se apaga enseguida (JP: con los agudos sonando, «suena a una caja con
#     resortes, ese es un cuero»): los tonos del golpe sobre 500 Hz se apagan el doble de rápido y los de
#     sobre 2 kHz parten 6 dB más fuertes. Contra la grabación sin lana, el error medio por banda y
#     tramo bajó de 6,1 a 3,3 dB. JP: «está súper».
# (El aflojado: su contacto con lana es de 0,8 ms y el pelado, de 0,5 ms.)
# (La receta de antes, con la grabación sin lana tal cual y el cuero a 735 N/m, era otro tambor.)
PELADA_CONTACTO = 0.0016
def pelar(con, lana_ajustada=True, tau_con=0.0025, tau_pelada=PELADA_CONTACTO):
    cab, resto = con.split('cuerpo\n', 1); cuerpo, golpe = resto.split('golpe\n', 1)
    bf = GM.base(con)
    cab = '\n'.join(l for l in cab.split('\n') if not l.startswith('subida')).rstrip('\n') + '\n'
    cab = re.sub(r'^nombre (.*)$', lambda m: 'nombre ' + m.group(1).replace(', con lana', '') .replace('Kultrun físico', 'Kultrun físico, vara pelada', 1), cab, count=1, flags=re.M)
    def seccion(sec, es_golpe):
        out = []
        for l in sec.strip().split('\n'):
            p = l.split(); hz = float(p[0]) * bf; c = float(p[1])
            a = float(p[2]) * LC.contacto(hz, tau_pelada) / LC.contacto(hz, tau_con)
            if es_golpe:
                if hz < 150: continue                                  # el «tum» es de la lana
                if lana_ajustada:
                    if hz >= 1000: a /= 10 ** (LANA_CLIC_DB / 20)
                    elif 250 <= hz < 500: a /= 10 ** (LANA_U_DB / 20)
                if hz >= 500: c *= 2.0                                 # el chasquido se apaga enseguida
                if hz >= 2000: a *= 10 ** (6 / 20)
            p[1] = f'{c:.1f}'; p[2] = f'{a:.6f}'; out.append(' '.join(p))
        return '\n'.join(out)
    return cab + 'cuerpo\n' + seccion(cuerpo, False) + '\ngolpe\n' + seccion(golpe, True) + '\n'
def transformar(txt, sube=SUBE01):
    """Pone la quinta y sexta columna (sube, ms) al (0,1): el tono del cuerpo bajo 1,3 que no va en par."""
    cab, resto = txt.split('cuerpo\n', 1); cuerpo, golpe = resto.split('golpe\n', 1)
    filas = [l.split() for l in cuerpo.strip().split('\n')]; rs = [float(f[0]) for f in filas]
    solo = lambda i: all(abs(rs[i] - rs[j]) > 1e-3 for j in range(len(rs)) if j != i)
    i01 = [i for i in range(len(rs)) if rs[i] < 1.3 and solo(i)][0]
    filas[i01] = filas[i01][:4] + [f'{sube:.3f}', f'{1000 * 8.685889638 / (2 * float(filas[i01][1])):.1f}']
    return cab + 'cuerpo\n' + '\n'.join(' '.join(f) for f in filas) + '\ngolpe\n' + golpe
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
    # normal
    con = v6(0.19, 0.13, 0.0025, CABEZA=0.03, **CUERPO)
    yield 'kultrun_fisico', paum(transformar(poner_cabeza(GM.poner(con, medido('normal'))[0], 'Kultrun físico', 48, nota='Normal con cuerpo, vara con lana.')), True)
    # estirado
    con = v6(0.19, 0.13, 0.0025, CABEZA=0.03, TFIJA=908.4, **CUERPO)
    yield 'kultrun_fisico_estirado', paum(transformar(poner_cabeza(GM.poner(con, medido('estirado'))[0], 'Kultrun físico, con lana, estirado', 50, caida=(1, 45), nota='Estirado (908 N/m), vara con lana.')), True)
    # aflojado
    afl = dict(F11=65.5, LCUERO=150, FUGA01=3)
    con = v6(0.45, 0.15, 0.0008, **afl)
    yield 'kultrun_fisico_aflojado', poner_cabeza(GM.poner(con, medido('aflojado'))[0], 'Kultrun físico, con lana, aflojado', 36, caida=(2.4, 60), nota='Aflojado (la 3l como parche), vara con lana.')
if __name__ == '__main__':
    todos = dict(recetas())
    for nom in ['kultrun_fisico', 'kultrun_fisico_estirado', 'kultrun_fisico_aflojado']:
        todos[nom.replace('kultrun_fisico', 'kultrun_fisico_sin_lana')] = pelar(todos[nom], lana_ajustada=(nom != 'kultrun_fisico_aflojado'),
                                                                                 **({'tau_con': 0.0008, 'tau_pelada': 0.0005} if nom == 'kultrun_fisico_aflojado' else {}))
    for nom, txt in todos.items():
        # EL CUENCO (0.12.0): el golpe en la madera del borde, al final de la perilla Lugar; 1 = vara con lana, 2 = pelada
        cab, resto = txt.split('cuerpo\n', 1)
        txt = cab.rstrip('\n') + f"\nmadera {2 if 'sin_lana' in nom else 1}\n" + 'cuerpo\n' + resto
        open(os.path.join(DESTINO, nom + '.parche'), 'w').write(txt); print(nom, 'base', GM.base(txt))
