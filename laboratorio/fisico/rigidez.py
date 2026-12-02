import numpy as np
from modelo import Tambor
from ajuste import leer, cents
def afinar11(t,objetivo,T):
    for _ in range(3):
        ms=t.modos(T); f=[x for x in ms if x['m']==1 and x['n']==1][0]['hz']; T*=(objetivo/f)**2
    return T,t.modos(T)
def puntaje(ms,base,ton):
    pred=[x for x in ms if x['hz']<base*4.5]
    e=[];w=[]
    for f,_,nv in ton:
        p=min(pred,key=lambda x:abs(cents(x['hz'],f))); e.append(cents(p['hz'],f)); w.append(nv)
    e=np.array(e);w=np.array(w); return np.sqrt(np.sum(w*e*e)/np.sum(w)), e
for D in [0.0,0.01,0.03,0.06,0.1]:
    t=Tambor(sigma=0.212,h=0.091,M=7,N=8,D=D)
    r=[]
    for nombre,T0 in [('kultrun',822),('kultrun_estirado',1030),('kultrun_aflojado',212)]:
        base,ton=leer(nombre); T,ms=afinar11(t,base,T0)
        serie=[[x for x in ms if x['m']==m and x['n']==1][0]['hz']/base for m in range(1,6)]
        sc,_=puntaje(ms,base,ton); r.append(f"{nombre[8:] or 'buscada'}: T {T:.0f} serie {[round(x,2) for x in serie]} err {sc:.0f}")
    print(f"D {D}:", " | ".join(r), flush=True)
