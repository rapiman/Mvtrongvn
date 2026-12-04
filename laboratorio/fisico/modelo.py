# LABORATORIO: EL KULTRUN COMO MODELO FÍSICO (2026-12-01, JP: «haz un laboratorio y si llegas a
# los mismos resultados lo pasamos»).
#
# Un cuero redondo (radio a, masa por área σ, tensión T) amarrado sobre un cuenco cerrado. Se
# calculan sus tonos con la física, sin mirar la grabación:
#   - la membrana: sus modos en el vacío, J_m(j_mn r / a);
#   - el aire de adentro: el cuenco como un cilindro del mismo volumen (alto h), paredes rígidas.
#     Empuja (los modos que cambian el volumen, m = 0) y pesa (todos);
#   - el aire de afuera: un medio espacio (como si el cuero estuviera en un plano); pesa y se lleva
#     energía (de ahí sale parte de cuánto se apaga cada tono);
#   - las pérdidas del cuero y del amarre: un factor de pérdida, que se ajusta.
# Por cada orden m (cuántas rayas tiene el modo, como un trozo de pizza) se resuelve el sistema
# acoplado K q = ω² M(ω) q, con M que depende de la frecuencia (se itera).
#
# Solo numpy y scipy. Esto es un laboratorio: si llega a lo medido, se pasa al C++.
import numpy as np
from scipy.special import jv, jvp, jn_zeros, jnp_zeros
from scipy.integrate import quad

RHO = 1.2  # aire, kg/m³
import os as _os
RESORTE_AIRE = float(_os.environ.get('RESORTE_AIRE', '1'))
C = 343.0  # m/s


def ceros_j(m, n):
    return jn_zeros(m, n)


def ceros_jp(m, n):
    # ceros de J_m' (las formas del aire de adentro con paredes rígidas); para m = 0, el primero es 0
    if m == 0:
        return np.concatenate([[0.0], jnp_zeros(0, n - 1)])
    return jnp_zeros(m, n)


def proy(m, a, alfa, beta):
    # ∫0^a J_m(α r) J_m(β r) r dr  (Lommel)
    if abs(alfa - beta) < 1e-9 * max(1, alfa):
        x = alfa * a
        if x == 0:
            return a * a / 2 if m == 0 else 0.0
        return a * a / 2 * (jvp(m, x) ** 2 + (1 - m * m / (x * x)) * jv(m, x) ** 2)
    return a * (beta * jv(m, alfa * a) * jvp(m, beta * a) - alfa * jv(m, beta * a) * jvp(m, alfa * a)) / (alfa**2 - beta**2)


def proy_vec(m, a, alfa, betas):
    # lo mismo, para muchas β (α es un cero: J_m(α a) = 0)
    b = np.asarray(betas, float)
    sal = np.empty_like(b)
    cerca = np.abs(b - alfa) < 1e-6 * alfa
    bb = b[~cerca]
    sal[~cerca] = a * (bb * jv(m, alfa * a) * jvp(m, bb * a) - alfa * jv(m, bb * a) * jvp(m, alfa * a)) / (alfa**2 - bb**2)
    sal[cerca] = proy(m, a, alfa, alfa)
    return sal


class Tambor:
    def __init__(self, a=0.2, h=0.091, sigma=0.3, N=10, NA=14, M=7, D=0.0, perfil=None):
        # perfil: la profundidad del interior bajo cada radio del cuero (una función de r). Sin
        # perfil, un cilindro de alto h. Con perfil, cada modo siente la profundidad de donde se
        # mueve (promedio pesado por su forma) y el resorte del aire usa el volumen de verdad.
        self.a, self.h, self.sigma, self.D, self.perfil = a, h, sigma, D, perfil
        if perfil is not None:
            r = np.linspace(0, a, 4001)
            self.h = float(np.trapezoid(2 * np.pi * r * perfil(r), r) / (np.pi * a * a))  # alto equivalente (volumen)
        self.N, self.NA, self.M = N, NA, M

    def _matrices(self, m, T):
        a, N = self.a, self.N
        j = ceros_j(m, N)
        k = j / a
        norm = np.array([proy(m, a, kk, kk) for kk in k])
        K = np.diag((T * k**2 + self.D * k**4) * norm)  # tensión + rigidez del cuero (D, N·m)
        Ms = np.diag(self.sigma * norm)
        # adentro
        al = ceros_jp(m, self.NA) / a
        Nal = np.array([proy(m, a, x, x) if x > 0 else a * a / 2 for x in al])
        Cia = np.array([[proy(m, a, k[i], al[s]) if al[s] > 0 else 0.0 for s in range(len(al))] for i in range(N)])
        # la profundidad que siente cada modo
        if self.perfil is not None:
            r = np.linspace(0, a, 2001)
            hm = np.array([np.trapezoid(self.perfil(r) * jv(m, kk * r) ** 2 * r, r) / np.trapezoid(jv(m, kk * r) ** 2 * r, r) for kk in k])
        else:
            hm = np.full(N, self.h)
        self._hm = hm
        if m == 0:
            # α = 0: la forma pareja (cambia el volumen): ∫ J_0(k r) r dr = a J_1(k a) / k
            Cia[:, 0] = a * jv(1, j) / k
        return j, k, norm, K, Ms, al, Nal, Cia

    def _masa_aire(self, m, w, k, al, Nal, Cia):
        # adentro: Z_α = coth(κ h)/κ, κ = sqrt(α² − k²)
        ka = w / C
        Min = np.zeros((self.N, self.N), complex)
        for s, x in enumerate(al):
            if x == 0:
                # la forma pareja: el resorte del aire (va en K, ver `resorte`) más lo que pesa:
                # −cot(kh)/k + 1/(k²h) ≈ h/3
                kh = ka * self.h
                Z = (1 / kh - 1 / np.tan(kh)) / ka if kh > 1e-6 else self.h / 3
                Min += Z * np.outer(Cia[:, s], Cia[:, s]) / Nal[s]
            else:
                kap = np.sqrt(complex(x * x - ka * ka))
                hij = np.sqrt(np.outer(self._hm, self._hm))  # la profundidad de cada par de modos
                Z = np.cosh(kap * hij) / (kap * np.sinh(kap * hij))
                Min += Z * np.outer(Cia[:, s], Cia[:, s]) / Nal[s]
        Min *= RHO
        # afuera: ∫ H_i H_j κ dκ / sqrt(κ² − k²), H = transformada de Hankel de cada forma
        Mout = self._masa_afuera(m, ka, k)
        return Min, Mout

    def _H(self, m, kk, kap):
        return proy(m, self.a, kk, kap) if abs(kap) > 1e-12 else (self.a**2 / 2 if m == 0 and kk == 0 else (self.a * jv(1, kk * self.a) / kk if m == 0 else 0.0))

    def _masa_afuera(self, m, ka, k):
        N, a = self.N, self.a
        # se integra en κ con una malla fina; cerca de κ = k_aire, cambio de variable
        kmax = 60 * k[-1]
        xs = np.concatenate([np.linspace(0, ka * 0.999, 200) if ka > 0 else [], np.linspace(ka * 1.001, kmax, 3000)])
        H = np.array([proy_vec(m, a, kk, xs) for kk in k])
        den = np.sqrt((xs**2 - ka**2).astype(complex))
        # salida que se va: 1/sqrt(κ² − k²) con la rama que da pérdida
        den = np.where(xs < ka, 1j * np.sqrt(np.abs(ka**2 - xs**2)), den)
        f = xs / den
        Mout = np.zeros((N, N), complex)
        for i in range(N):
            for jj in range(i, N):
                v = np.trapezoid(H[i] * H[jj] * f, xs)
                Mout[i, jj] = Mout[jj, i] = v
        return RHO * Mout

    def modos(self, T, perdida=0.0, iteraciones=6):
        # todos los tonos: [(m, n, hz, dB/s, forma)]
        sal = []
        for m in range(self.M):
            j, k, norm, K, Ms, al, Nal, Cia = self._matrices(m, T)
            if m == 0:
                # el resorte del aire encerrado: lo que cambia el volumen sube la presión
                # RESORTE_AIRE < 1: el cuenco no cierra del todo (el amarre de cuero deja pasar aire, la
                # madera cede) y el aire encerrado empuja menos: baja el modo que bombea, el (0,1)
                K = K + RESORTE_AIRE * RHO * C * C / self.h * np.outer(Cia[:, 0], Cia[:, 0]) / Nal[0]
            # arranque: en el vacío
            w0 = np.sqrt(T / self.sigma) * k
            for n in range(min(self.N, 6)):
                w = w0[n] * 0.8
                for _ in range(iteraciones):
                    Min, Mout = self._masa_aire(m, w.real if np.iscomplexobj(w) else w, k, al, Nal, Cia)
                    Mt = Ms + Min + Mout
                    ev, vec = np.linalg.eig(np.linalg.solve(Mt, K))
                    ws = np.sqrt(ev.astype(complex))
                    ws = np.where(ws.real < 0, -ws, ws)
                    orden = np.argsort(ws.real)
                    ws, vec = ws[orden], vec[:, orden]
                    w_n = ws[n]
                    w = abs(w_n.real)
                q = vec[:, n]
                # qué parte de la energía de movimiento está en el cuero (el resto, en el aire)
                frac = float(np.real(np.conj(q) @ Ms @ q) / np.real(np.conj(q) @ Mt.real @ q))
                hz = w_n.real / (2 * np.pi)
                # decaimiento por el aire (la parte imaginaria) más el del cuero
                rad = abs(w_n.imag) * 8.6859
                cuero = perdida * w_n.real / 2 * 8.6859
                sal.append(dict(m=m, n=n + 1, hz=hz, db_s=rad + cuero, rad=rad, q=q, k=k, frac=frac))
        sal.sort(key=lambda x: x['hz'])
        return sal
