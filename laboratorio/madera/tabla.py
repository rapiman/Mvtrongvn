# Tabla de tonos del cuenco para Mütrongün: formas a diámetro de referencia 40 cm (los demás diámetros salen escalando).
import sys, os, time, json, itertools
sys.path.insert(0, '/tmp/borde')
import numpy as np, cuenco, excitar
EL = 9e9; rho = 450.0
Cm = cuenco.C_madera(EL=EL, ER=0.10*EL, ET=0.05*EL, GLR=0.075*EL, GLT=0.06*EL, GRT=0.006*EL, veta='xr')
D = 0.40
ALTOS = [0.30, 0.43, 0.60]
FONDOS = [0.25, 0.43, 0.60]
GROSORES = [0.005, 0.010, 0.015, 0.030]   # en la boca; a media altura x4/3 y en el fondo x2, como el kultrun medido
out = '/tmp/borde/tabla'; os.makedirs(out, exist_ok=True)
for a, fo, g in itertools.product(ALTOS, FONDOS, GROSORES):
    nombre = f'{out}/a{a:.2f}_f{fo:.2f}_g{g*1000:.0f}.npz'
    if os.path.exists(nombre): continue
    t0 = time.time()
    try:
        m, ib, f, V = cuenco.modos_orto_resorte(Cm, k_borde=3e7, D=D, d=fo*D, H=a*D, e=g*4/3, eb=g*2, e_boca=g, rho=rho, k=44)
        n = cuenco.orden_circular(m, ib, V, D/2)
        A, _, _ = excitar.amplitudes(m, ib, f, V, H=a*D, R=D/2)
        np.savez(nombre, f=f, n=np.array(n), A=A, alto=a, fondo=fo, grosor=g)
        print(f'listo {os.path.basename(nombre)}: {time.time()-t0:.0f} s, primeros {np.round(f[:4]).tolist()}', flush=True)
    except Exception as ex:
        print(f'FALLÓ {os.path.basename(nombre)}: {ex}', flush=True)
print('TABLA COMPLETA', flush=True)
