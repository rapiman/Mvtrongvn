# Tonos propios del cuenco del kultrun: pared de madera con forma de plato, por elementos finitos (scikit-fem, Hex2).
# Medidas: boca D (diámetro exterior), fondo d (diámetro exterior de la parte plana), alto H (por fuera), grosor e.
import numpy as np, scipy.sparse.linalg as sla
from skfem import MeshHex, Basis, ElementVector, ElementHex2, asm
from skfem.models.elasticity import linear_elasticity, lame_parameters
from skfem.helpers import dot

def malla(D=0.40, d=0.17, H=0.17, e=0.02, ns_base=5, ns_pared=16, nt=36, r_eje=0.01, eb=None, e_boca=None):
    # perfil exterior: fondo plano z=0 de r_eje a d/2; pared en cuarto de elipse hasta (D/2, H), que llega vertical a la boca
    nb, nw_ = ns_base, ns_pared
    s = np.linspace(0, 1, nb + nw_ + 1)
    xs = s; ys = np.linspace(0, 1, 2); zs = np.linspace(0, 1, nt + 1)
    m = MeshHex.init_tensor(xs, ys, zs)
    S, W, T = m.p
    sb = nb / (nb + nw_)
    def exterior(s):
        r = np.where(s <= sb, r_eje + (d / 2 - r_eje) * s / sb, 0)
        z = np.zeros_like(s)
        u = np.clip((s - sb) / (1 - sb), 0, 1); ph = u * np.pi / 2
        rw = d / 2 + (D / 2 - d / 2) * np.sin(ph); zw = H * (1 - np.cos(ph))
        r = np.where(s <= sb, r, rw); z = np.where(s <= sb, z, zw)
        # normal hacia adentro (perpendicular al perfil)
        dr = np.where(s <= sb, 1.0, (D / 2 - d / 2) * np.cos(ph)); dz = np.where(s <= sb, 0.0, H * np.sin(ph))
        nrm = np.hypot(dr, dz); nr, nz = -dz / nrm, dr / nrm
        return r, z, nr, nz
    r0, z0, nr, nz = exterior(S)
    eb_ = e if eb is None else eb
    u = np.clip((S - sb) / (1 - sb), 0, 1)
    esp = np.where(S <= sb, eb_, e + (eb_ - e) * np.clip(1 - u / 0.3, 0, 1))
    if e_boca is not None:
        esp = np.where(S <= sb, esp, esp + (e_boca - e) * np.clip((u - 0.5) / 0.5, 0, 1))
    r = r0 + esp * W * nr; z = z0 + esp * W * nz
    th = 2 * np.pi * T
    p = np.vstack([r * np.cos(th), r * np.sin(th), z])
    # unir la costura theta=0 y theta=2*pi
    tol = 1e-9; key = {}
    idx = np.arange(p.shape[1]); keep = []
    remap = np.empty(p.shape[1], dtype=np.int64)
    for i in range(p.shape[1]):
        k = tuple(np.round(p[:, i] / 1e-7).astype(np.int64))
        if k in key: remap[i] = key[k]
        else: key[k] = len(keep); remap[i] = len(keep); keep.append(i)
    return MeshHex(p[:, keep], remap[m.t])

def modos(D=0.40, d=0.17, H=0.17, e=0.02, E=10e9, nu=0.3, rho=600.0, k=40, **kw):
    m = malla(D, d, H, e, **kw)
    ib = Basis(m, ElementVector(ElementHex2()))
    lam, mu = lame_parameters(E, nu)
    K = asm(linear_elasticity(lam, mu), ib)
    from skfem import BilinearForm
    @BilinearForm
    def masa(u, v, w): return rho * dot(u, v)
    M = asm(masa, ib)
    w2, V = sla.eigsh(K, k=k + 6, M=M, sigma=-(2 * np.pi * 20) ** 2, which='LM')
    f = np.sqrt(np.abs(w2)) / (2 * np.pi)
    o = np.argsort(f); f = f[o]; V = V[:, o]
    return m, ib, f[6:], V[:, 6:]

def orden_circular(m, ib, V, rr):
    # número de diámetros nodales n: armónico dominante del desplazamiento normal en la boca
    x = ib.doflocs; nodos = np.where(np.isclose(np.hypot(x[0], x[1]), rr, atol=2e-3) & (x[2] > x[2].max() - 1e-3))[0]
    out = []
    for j in range(V.shape[1]):
        u = V[:, j]
        ux, uy = u[ib.nodal_dofs[0]], u[ib.nodal_dofs[1]]
        pts = m.p[:, :]
        sel = np.where(np.isclose(np.hypot(pts[0], pts[1]), rr, atol=2e-3) & (pts[2] > pts[2].max() - 1e-3))[0]
        th = np.arctan2(pts[1, sel], pts[0, sel]); ur = ux[sel] * np.cos(th) + uy[sel] * np.sin(th)
        o = np.argsort(th); th = th[o]; ur = ur[o]
        c = [abs(np.sum(ur * np.exp(-1j * n * th))) for n in range(0, 9)]
        out.append(int(np.argmax(c)))
    return out

# madera ortótropa: ejes L (veta), R, T alineados con x, y, z según 'veta' ('x' = veta horizontal, de lado a lado; 'z' = veta vertical)
def C_madera(EL=12e9, ER=1.2e9, ET=0.6e9, GLR=0.9e9, GLT=0.7e9, GRT=0.1e9, nLR=0.37, nLT=0.42, nRT=0.47, veta='x'):
    S = np.zeros((6, 6))
    S[0,0]=1/EL; S[1,1]=1/ER; S[2,2]=1/ET
    S[0,1]=S[1,0]=-nLR/EL; S[0,2]=S[2,0]=-nLT/EL; S[1,2]=S[2,1]=-nRT/ER
    S[3,3]=1/GRT; S[4,4]=1/GLT; S[5,5]=1/GLR   # Voigt: 23,13,12 con 1=L,2=R,3=T
    C = np.linalg.inv(S)
    # permutar ejes (L,R,T) -> (x,y,z)
    if veta == 'x': perm = [0, 1, 2]        # L=x, R=y, T=z
    elif veta == 'z': perm = [2, 1, 0]      # L=z, R=y, T=x
    elif veta == 'xr': perm = [0, 2, 1]     # L=x, R=z (de la boca al fondo), T=y: medio tronco partido
    else: raise ValueError
    # reordenar índices de Voigt
    par = {(0,0):0,(1,1):1,(2,2):2,(1,2):3,(0,2):4,(0,1):5}
    inv = {v:k for k,v in par.items()}
    Cn = np.zeros((6,6))
    for I in range(6):
        for J in range(6):
            a,b = inv[I]; c,d = inv[J]
            pa,pb,pc,pd = perm.index(a), perm.index(b), perm.index(c), perm.index(d)
            Cn[I,J] = C[par[tuple(sorted((pa,pb)))], par[tuple(sorted((pc,pd)))]]
    return Cn

def modos_orto(Cm, D=0.40, d=0.17, H=0.17, e=0.02, rho=600.0, k=30, **kw):
    from skfem import BilinearForm
    m = malla(D, d, H, e, **kw)
    ib = Basis(m, ElementVector(ElementHex2()))
    @BilinearForm
    def rig(u, v, w):
        eu = u.grad; ev = v.grad
        def voigt(g):
            return [g[0,0], g[1,1], g[2,2], g[1,2]+g[2,1], g[0,2]+g[2,0], g[0,1]+g[1,0]]
        a = voigt(eu); b = voigt(ev); s = 0
        for I in range(6):
            for J in range(6):
                if Cm[I,J] != 0: s = s + Cm[I,J] * a[J] * b[I]
        return s
    @BilinearForm
    def masa(u, v, w): return rho * dot(u, v)
    K = asm(rig, ib); M = asm(masa, ib)
    w2, V = sla.eigsh(K, k=k + 6, M=M, sigma=-(2 * np.pi * 20) ** 2, which='LM')
    f = np.sqrt(np.abs(w2)) / (2 * np.pi); o = np.argsort(f)
    return m, ib, f[o][6:], V[:, o][:, 6:]


def modos_orto_resorte(Cm, k_borde=0.0, D=0.40, d=0.17, H=0.17, e=0.02, rho=450.0, k=16, **kw):
    # resorte radial repartido en la cara de la boca (el cuero tenso que no deja ovalarse al borde), en N/m^3
    from skfem import BilinearForm, FacetBasis
    m = malla(D, d, H, e, **kw)
    ib = Basis(m, ElementVector(ElementHex2()))
    @BilinearForm
    def rig(u, v, w):
        def voigt(g): return [g[0,0], g[1,1], g[2,2], g[1,2]+g[2,1], g[0,2]+g[2,0], g[0,1]+g[1,0]]
        a = voigt(u.grad); b = voigt(v.grad); s = 0
        for I in range(6):
            for J in range(6):
                if Cm[I,J] != 0: s = s + Cm[I,J] * a[J] * b[I]
        return s
    @BilinearForm
    def masa(u, v, w): return rho * dot(u, v)
    K = asm(rig, ib); M = asm(masa, ib)
    if k_borde > 0:
        zmax = m.p[2].max()
        tope = m.facets_satisfying(lambda x: x[2] > zmax - 1e-6)
        fb = FacetBasis(m, ElementVector(ElementHex2()), facets=tope)
        @BilinearForm
        def resorte(u, v, w):
            x = w.x; r = np.sqrt(x[0]**2 + x[1]**2); er0 = x[0]/r; er1 = x[1]/r
            return k_borde * (u[0]*er0 + u[1]*er1) * (v[0]*er0 + v[1]*er1)
        K = K + asm(resorte, fb)
    w2, V = sla.eigsh(K, k=k + 6, M=M, sigma=-(2 * np.pi * 20) ** 2, which='LM')
    f = np.sqrt(np.abs(w2)) / (2 * np.pi); o = np.argsort(f)
    return m, ib, f[o][6:], V[:, o][:, 6:]
