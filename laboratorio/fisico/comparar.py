import sys, json, numpy as np
from modelo import Tambor
from ajuste import leer, afinar, cents
def todos(t,T): return [x for x in t.modos(T) if x['hz']<1200]
def emparejar(pred, medidos):
    # cada tono medido con el tono calculado más cercano (en cents)
    filas=[]
    for f,cd,nv in medidos:
        p=min(pred,key=lambda x: abs(cents(x['hz'],f)))
        filas.append((f,cd,nv,p))
    return filas
if __name__=='__main__':
    h=0.091
    base,ton=leer('kultrun')
    obj=[ton[i][0] for i in (0,3,5,8,10)]
    mejor=None
    for s in [0.19,0.205,0.22,0.235]:
        t=Tambor(sigma=s,h=h,M=6); T,ms=afinar(t,base)
        serie=[[x for x in ms if x['m']==m and x['n']==1][0]['hz'] for m in range(1,6)]
        err=[cents(a,b) for a,b in zip(serie,obj)]; rms=np.sqrt(np.mean(np.square(err)))
        print(f"σ {s:.3f} T {T:6.0f} error {[round(e) for e in err]} rms {rms:.0f}",flush=True)
        if mejor is None or rms<mejor[0]: mejor=(rms,s,T)
    rms,s,T=mejor
    json.dump(dict(sigma=s,h=h,T=T),open('mejor.json','w'))
    print('== mejor σ',s,'T',round(T))
