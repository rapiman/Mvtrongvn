import time, numpy as np
from modelo import Tambor
t=Tambor(sigma=0.3)
T=1000.0
t0=time.time(); ms=t.modos(T); print('s',time.time()-t0)
f0=None
for x in ms[:20]:
    print(f"({x['m']},{x['n']})  {x['hz']:8.1f} Hz  rad {x['rad']:6.1f} dB/s")
