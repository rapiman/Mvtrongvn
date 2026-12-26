# Cuánto suena cada tono del cuenco con un golpe vertical en el borde: excitación en el punto del golpe y radiación (integral de la superficie exterior).
import numpy as np
from skfem import FacetBasis, ElementVector, ElementHex2, LinearForm, asm
from skfem.helpers import dot

def amplitudes(m, ib, f, V, H=0.17, R=0.20, dirs=None, c_aire=343.0):
    x = ib.doflocs
    # punto del golpe: arriba, en el borde exterior, en theta=0
    nodos = np.arange(m.p.shape[1])
    d0 = np.hypot(m.p[0] - R, m.p[1]) + abs(m.p[2] - m.p[2].max())
    j = nodos[np.argmin(d0)]
    phi_z = V[ib.nodal_dofs[2][j], :]  # desplazamiento vertical del modo en el punto del golpe
    # superficie exterior: facetas de borde cuya normal sale lejos del centro de la cavidad
    c = np.array([0, 0, 0.6 * H])
    bf = m.boundary_facets()
    mid = m.p[:, m.facets[:, bf]].mean(axis=1)
    fb_all = FacetBasis(m, ElementVector(ElementHex2()), facets=bf)
    if dirs is None:
        dirs = [np.array(v, float) / np.linalg.norm(v) for v in [(0, 0, 1), (1, 0, 0.3), (0, 1, 0.3), (-1, 0, 0.3), (0, -1, 0.3), (0.7, 0.7, 0)]]
    S = np.zeros((len(dirs), V.shape[1]))
    for di, rd in enumerate(dirs):
        for kk in range(V.shape[1]):
            k = 2 * np.pi * f[kk] / c_aire
            u = fb_all.interpolate(V[:, kk])
            def integrando(xq, nq, uq):
                exterior = (np.einsum('i...,i...->...', xq - c[:, None, None], nq) > 0)
                un = np.einsum('i...,i...->...', uq, nq)
                fase = np.exp(1j * k * np.einsum('i,i...->...', rd, xq))
                return exterior * un * fase
            xq = fb_all.global_coordinates().value; nq = fb_all.normals.value
            val = integrando(xq, nq, u.value)
            S[di, kk] = abs(np.sum(val * fb_all.dx))
    Srms = np.sqrt(np.mean(S ** 2, axis=0))
    A = 2 * np.pi * f * np.abs(phi_z) * Srms
    return A / A.max(), phi_z, Srms
