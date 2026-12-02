# CUÁNTO SE OYE CADA MODO: la potencia que irradia al aire por unidad de movimiento (cuero en un
# plano, campo lejano promediado en todas direcciones). Con κ = k·sen φ:
#   R = ∫0^{π/2} |H(k sen φ)|² k² sen φ dφ / norma,   H = transformada de Hankel de la forma
import numpy as np
from scipy.special import jv, jn_zeros
from modelo import proy_vec, proy
C = 343.0
def R(m, n, hz, a=0.2):
    j = jn_zeros(m, n)[-1]; kk = j / a; k = 2 * np.pi * hz / C
    ph = np.linspace(1e-4, np.pi / 2, 400)
    H = proy_vec(m, a, kk, k * np.sin(ph))
    return float(np.trapezoid(H * H * k * k * np.sin(ph), ph) / proy(m, a, kk, kk))
if __name__ == '__main__':
    for mn, hz in [((1,1),129.8),((0,1),177.4),((2,1),200.8),((3,1),263.7),((1,2),285.7),((4,1),323.7),((5,1),382)]:
        print(mn, f"{10*np.log10(R(*mn,hz)/R(1,1,129.8)):6.1f} dB")


def R_chico(m, n, hz, a=0.2):
    # FUENTE CHICA (el kultrun es chico comparado con el largo de onda): lo que se oye es el
    # momento del orden m del cuero (m = 0 cuánto aire empuja en total, m = 1 hacia un lado y el
    # otro, …). Los modos con anillos se anulan por dentro. Tope: lo que daría el cálculo en un plano.
    from math import factorial
    j = jn_zeros(m, n)[-1]; kk = j / a; k = 2 * np.pi * hz / C
    r = np.linspace(0, a, 2000)
    Q = np.trapezoid(jv(m, kk * r) * r ** m * r, r) / np.sqrt(proy(m, a, kk, kk))
    lead = (Q * (k / 2) ** m / factorial(m)) ** 2 * k * k * (2.0 / (2 * m + 1))
    return float(min(lead, R(m, n, hz, a)))
