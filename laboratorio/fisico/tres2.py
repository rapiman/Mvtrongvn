import numpy as np
from modelo import Tambor
from ajuste import leer, cents
s=0.212; h=0.091
t=Tambor(sigma=s,h=h,M=7,N=10)
def afinar11(objetivo,T):
    for _ in range(3):
        ms=t.modos(T); f=[x for x in ms if x['m']==1 and x['n']==1][0]['hz']; T*=(objetivo/f)**2
    return T,t.modos(T)
for nombre,T0 in [('kultrun',822),('kultrun_estirado',1030),('kultrun_aflojado',220)]:
    base,ton=leer(nombre)
    T,ms=afinar11(base,T0)
    bajos=[x for x in ms if x['hz']<base*3.6 and x['n']<=3]
    print(f"\n== {nombre}: nota {base:.1f} Hz → T {T:.0f} N/m (kultrun buscada: 822)")
    print("  calculados:", "  ".join(f"({x['m']},{x['n']}) {x['hz']/base:.3f}" for x in bajos))
    print("  medidos:   ", "  ".join(f"{f/base:.3f}[{nv:.2f}]" for f,_,nv in ton))
