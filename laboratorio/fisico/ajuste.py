import sys, json, numpy as np
from modelo import Tambor
def leer(nombre):
    c=False; base=None; tonos=[]
    for l in open(f'../../parches/{nombre}.parche'):
        if l.startswith('base'): base=float(l.split()[1])
        if l.strip()=='cuerpo': c=True; continue
        if l.strip()=='golpe': c=False
        if c and l.strip() and not l.startswith('#'):
            r,cd,nv,fa=map(float,l.split()); tonos.append((base*r,cd,nv))
    return base,tonos
def afinar(t, objetivo, T=1000.0):
    for _ in range(3):
        ms=t.modos(T); f11=[x for x in ms if x['m']==1 and x['n']==1][0]['hz']
        T*= (objetivo/f11)**2
    return T, t.modos(T)
def cents(a,b): return 1200*np.log2(a/b)
if __name__=='__main__':
    base,tonos=leer('kultrun')
    medidos=[f for f,_,_ in tonos]
    res=[]
    for h in [0.07,0.091,0.115]:
        for s in [0.12,0.18,0.25,0.33,0.45,0.6]:
            t=Tambor(sigma=s,h=h,M=6)
            T,ms=afinar(t,base)
            serie=[ [x for x in ms if x['m']==m and x['n']==1][0]['hz'] for m in range(1,6)]
            obj=[medidos[0],medidos[3],medidos[5],medidos[8],medidos[10]]
            err=[cents(a,b) for a,b in zip(serie,obj)]
            rms=float(np.sqrt(np.mean(np.square(err))))
            res.append((rms,h,s,T,err))
            print(f"h {h:.3f} σ {s:.2f} T {T:7.1f}  serie {[round(x/base,3) for x in serie]}  error {[round(e) for e in err]} rms {rms:.0f}", flush=True)
    res.sort()
    print('mejor', res[0][:4])
