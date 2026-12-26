// EL CUENCO DEL KULTRUN (0.12.0, JP: «el kultrun tiene que salir de medidas que se puedan escribir»).
//
// El golpe en la madera del borde: los tonos propios del cuenco, calculados por elementos finitos
// (`laboratorio/madera/`) para un cuenco de madera con forma de plato, sacado de medio tronco (la veta
// de lado a lado, los anillos de la boca al fondo), con la pared que engruesa hacia el fondo y la boca
// amarrada por el cuero tenso. La tabla (`cuenco_datos.hpp`, de `parches/cuenco.tabla`) tiene las formas
// a 40 cm de boca; otro diámetro escala todos los tonos (un cuenco igual pero más grande es más grave
// en la misma proporción) y otra madera los corre por la raíz de su rigidez sobre su densidad.
//
// Cuánto suena cada tono salió del cálculo (dónde cae el golpe y cuánto aire mueve), por el contacto de
// la vara (más corto con la vara pelada, más agudo) y se apaga con la pérdida de la madera medida en el
// borde del kultrun de JP. Los agudos sobre 2 kHz todavía son los medidos en ese borde (el cuenco solo
// no los da: vienen del cuero agudo y quizá de las semillas de adentro).
#pragma once
#include <cmath>
#include <vector>
#include "cuenco_datos.hpp"

namespace mvtrongvn {

struct TonoCuenco {
  double hz, nivel, caida, fase;  // caída en dB/s; suena como nivel · e^(−t·caída/8,686) · sen(2π·Hz·t + fase)
};

namespace cuenco {
// dónde cae `x` en la grilla `g`: entre g[i] y g[i+1], a `t` (0..1); afuera, en la punta
inline void ubicar(const double* g, int n, double x, int& i, double& t) {
  if (x <= g[0]) { i = 0; t = 0; return; }
  if (x >= g[n - 1]) { i = n - 2; t = 1; return; }
  i = 0;
  while (x > g[i + 1]) i++;
  t = (x - g[i]) / (g[i + 1] - g[i]);
}
// cuánto deja pasar el contacto de la vara (un medio seno de `T` s) a `f` Hz (1 en 0 Hz)
inline double contacto(double f, double T) {
  const double x = f * T, d = 1 - 4 * x * x;
  return std::fabs(d) > 1e-6 ? std::fabs(std::cos(3.14159265358979323846 * x) / d) : 3.14159265358979323846 / 4;
}
}  // namespace cuenco

// Los tonos del golpe en el borde para un cuenco de `diametro` cm de boca, `alto` y `fondo` (partes del
// diámetro), `grosor` cm de pared en la boca y la madera número `madera`; `vara` 1 = con lana, 2 = pelada.
// Los niveles ya vienen en la escala del parche (el golpe en el cuero), sin el del cuero (`nivelCuero`).
inline void tonosCuenco(double diametro, double alto, double fondo, double grosor, double madera, int vara,
                        std::vector<TonoCuenco>& salida, double& nivelCuero) {
  namespace D = cuenco_datos;
  salida.clear();
  const int vi = vara == 2 ? 1 : 0;
  nivelCuero = std::pow(10.0, D::VARAS[vi][0] / 20.0);
  const double gw = std::pow(10.0, D::VARAS[vi][1] / 20.0), gh = std::pow(10.0, D::VARAS[vi][2] / 20.0);
  const double T = D::VARAS[vi][3];
  int m = static_cast<int>(madera + 0.5);
  m = m < 0 ? 0 : (m >= D::N_MADERAS ? D::N_MADERAS - 1 : m);
  const double d = diametro > 5 ? diametro : 5;
  const double escala = (40.0 / d) * D::MADERAS[m];
  int ia, jf, kg;
  double ta, tf, tg;
  cuenco::ubicar(D::ALTOS, D::NA, alto, ia, ta);
  cuenco::ubicar(D::FONDOS, D::NF, fondo, jf, tf);
  cuenco::ubicar(D::GROSORES, D::NG, grosor / 100.0, kg, tg);
  for (int n = 0; n < D::NT; n++) {
    double hz = 0, a = 0;
    for (int c = 0; c < 8; c++) {
      const int da = c & 1, df = (c >> 1) & 1, dg = (c >> 2) & 1;
      const double p = (da ? ta : 1 - ta) * (df ? tf : 1 - tf) * (dg ? tg : 1 - tg);
      const double* t = D::FORMAS[ia + da][jf + df][kg + dg][n];
      hz += p * t[0];
      a += p * t[1];
    }
    hz *= escala;
    if (a <= 0) continue;
    salida.push_back({hz, gw * a * cuenco::contacto(hz, T), 27.3 * D::PERDIDA * hz, D::FORMAS[ia][jf][kg][n][2]});
  }
  const int na = vi ? D::N_AGUDOS_PELADA : D::N_AGUDOS_LANA;
  for (int n = 0; n < na; n++) {
    const double* t = vi ? D::AGUDOS_PELADA[n] : D::AGUDOS_LANA[n];
    salida.push_back({t[0] * 40.0 / d, gh * t[1], t[2], t[3]});
  }
}

}  // namespace mvtrongvn
