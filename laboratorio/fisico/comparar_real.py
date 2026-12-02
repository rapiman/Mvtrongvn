# Comparar un golpe tocado con la grabación real del kultrun: energía por tercio de octava en tres ventanas
import numpy as np, wave
FM = 44100
CEN = np.array([100,125,160,200,250,315,400,500,630,800,1000,1250,1600,2000]); LO, HI = CEN/2**(1/6), CEN*2**(1/6)
VEN = [(0,0.03),(0.03,0.15),(0.15,0.6)]
def leer_inicio(fn):
    z = np.frombuffer(wave.open(fn).readframes(10**7), np.int16).astype(float); e = np.convolve(z*z, np.ones(64), 'same')
    return z[int(np.argmax(e > 0.05*e.max())):] / np.abs(z).max()
def bandas_senal(x):
    out = []
    for a, b in VEN:
        s = x[int(a*FM):int(b*FM)]; S = np.abs(np.fft.rfft(s, 1 << 16))**2; f = np.fft.rfftfreq(1 << 16, 1/FM)
        out.append([S[(f >= l) & (f < h)].sum() for l, h in zip(LO, HI)])
    E = np.array(out); return 10*np.log10(E / E[0, :3].sum() + 1e-15)
Breal = bandas_senal(leer_inicio('/tmp/lab/kultrun_grabacion_real.wav'))
