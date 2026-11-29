// LOS PARCHES MEDIDOS. Cada parche es una tabla de tonos sacada de una grabación: la grabación no
// va en el repositorio, solo lo medido.
//
// Un tono: su altura respecto de la nota del parche (`razon`), cuánto cae por segundo (`caida`, en
// dB/s, medido a la altura original), con qué fuerza parte (`nivel`, lineal) y en qué punto de su
// vuelta parte (`fase`, en radianes). Suena como  nivel · e^(−t·caída/8,686) · sen(2π·Hz·t + fase).
#pragma once
#include <vector>

namespace mvtrongvn {

struct Tono {
  double razon, caida, nivel, fase;
};

struct Parche {
  const char* nombre;
  double base;    // Hz de la nota que queda sonando en la grabación
  double raiz;    // nota MIDI en la que el parche suena como se grabó
  double corte;   // desde esta razón hacia arriba, los tonos del cuerpo son «el retumbo»
  std::vector<Tono> cuerpo;  // los tonos que se oyen como la nota y su retumbo
  std::vector<Tono> golpe;   // los que arman el golpe: casi todos se apagan o corrigen en 60 ms
};

// KULTRUN (2026-11-29): un golpe de la grabación «MP_kultrumsolitario2» de JP, 2 s. Doce tonos
// del cuerpo ajustados por mínimos cuadrados sobre los primeros 500 ms (altura y caída medidas del
// espectro) y cuarenta del golpe, ajuste voraz sobre lo que quedaba en los primeros 250 ms.
// Al principio manda el tono de 136 Hz (razón 1,154) y queda el de 117,7 Hz: el relevo es lo que
// se oye como «la nota viaja».
inline const Parche& kultrun() {
  static const Parche p = {
    "Kultrun", 117.7, 46.0, 1.70,
    {
      {1.0000, 20, 0.14700, -0.7495},
      {1.1538, 170, 0.67166, -1.5150},
      {1.2549, 120, 0.10062, 2.6541},
      {1.4019, 55, 0.06287, -1.6321},
      {1.7799, 85, 0.06768, 1.6687},
      {1.9711, 45, 0.01533, 1.8542},
      {2.1665, 60, 0.01500, 1.2078},
      {2.4469, 65, 0.05281, 0.7099},
      {2.5472, 80, 0.02645, 0.3897},
      {2.6890, 85, 0.02659, -2.0202},
      {3.0977, 100, 0.00622, -1.2073},
      {3.9635, 110, 0.03212, 1.2843},
    },
    {
      {0.5779, 1000, 0.07162, 2.2745},
      {0.9038, 3000, 0.24869, 2.1836},
      {0.9775, 350, 0.06599, -0.8542},
      {1.0524, 60, 0.01214, -1.0900},
      {1.1382, 60, 0.02454, 0.3190},
      {1.2411, 60, 0.00676, 1.9357},
      {1.2550, 60, 0.02257, -0.0225},
      {1.3030, 120, 0.01527, 2.5366},
      {1.3716, 600, 0.09483, 2.7003},
      {1.4069, 60, 0.02084, -1.3552},
      {1.7156, 600, 0.02222, 2.5666},
      {1.7263, 120, 0.05725, 1.1434},
      {1.7490, 60, 0.01018, 0.5572},
      {1.7813, 60, 0.01369, -2.4079},
      {1.7985, 60, 0.03877, 2.6713},
      {1.8556, 1000, 0.08636, 0.1005},
      {1.8757, 200, 0.01135, 0.9403},
      {1.9635, 60, 0.00483, -1.9440},
      {1.9785, 60, 0.01291, 3.0132},
      {2.3440, 200, 0.01263, -0.9398},
      {2.7447, 600, 0.02951, 2.4534},
      {2.7733, 120, 0.03401, -2.9786},
      {2.7962, 3000, 0.28331, 0.8777},
      {2.9105, 350, 0.01904, 0.6609},
      {3.0697, 1800, 0.11277, -2.6604},
      {3.1183, 120, 0.01610, 2.6634},
      {3.5108, 60, 0.01124, -2.9159},
      {3.6423, 200, 0.00543, -0.6477},
      {3.7335, 200, 0.02868, -3.1247},
      {3.9364, 60, 0.00564, -0.8489},
      {4.0081, 120, 0.01766, 2.6362},
      {4.2278, 60, 0.00331, -1.1699},
      {4.6314, 200, 0.01567, 0.2802},
      {4.9396, 60, 0.00650, 0.6380},
      {5.3913, 200, 0.01509, 2.3081},
      {5.6891, 3000, 0.05190, 0.7057},
      {5.6948, 200, 0.01571, -1.5118},
      {5.8145, 3000, 0.04276, 2.9750},
      {5.8882, 120, 0.00471, 0.9743},
      {6.4578, 350, 0.00832, -2.4872},
    },
  };
  return p;
}

}  // namespace mvtrongvn
