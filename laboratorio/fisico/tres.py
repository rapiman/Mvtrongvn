import json, numpy as np
from modelo import Tambor
from ajuste import leer, cents
from comparar import emparejar
s=0.212; h=0.091
t=Tambor(sigma=s,h=h,M=7,N=10)
def mostrar(nombre,T):
    base,ton=leer(nombre)
    pred=[x for x in t.modos(T) if x['hz']<base*4.6]
    print(f"\n== {nombre} (nota medida {base:.1f} Hz), T = {T:.0f} N/m")
    errs=[]
    for f,cd,nv,p in emparejar(pred,ton):
        e=cents(p['hz'],f); errs.append(e)
        print(f"  medido {f:7.1f} Hz ({f/base:5.3f})  nivel {nv:.3f}  →  ({p['m']},{p['n']}) {p['hz']:7.1f} Hz  {e:+5.0f} cents")
    print("  calculados:", ", ".join(f"({x['m']},{x['n']}) {x['hz']:.0f}" for x in pred))
    return errs
import sys
for nombre,T in [('kultrun',822)]:
    mostrar(nombre,T)
# las otras dos: SOLO cambia la tensión. Se busca la T que mejor calza (cents, pesado por nivel)
for nombre in ['kultrun_estirado','kultrun_aflojado']:
    base,ton=leer(nombre)
    mejor=None
    for T in np.geomspace(150,1300,26):
        pred=[x for x in t.modos(T) if x['hz']<base*4.6]
        fil=emparejar(pred,ton)
        w=np.array([nv for _,_,nv,_ in fil]); e=np.array([cents(p['hz'],f) for f,_,_,p in fil])
        sc=np.sqrt(np.sum(w*e*e)/np.sum(w))
        if mejor is None or sc<mejor[0]: mejor=(sc,T)
    print(f"\n{nombre}: mejor T {mejor[1]:.0f} (error pesado {mejor[0]:.0f} cents)",flush=True)
    mostrar(nombre,mejor[1])
