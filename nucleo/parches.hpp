// LOS PARCHES. Cada parche es una tabla de tonos sacada de una grabación: la grabación no
// va en el repositorio, solo lo medido.
//
// Un tono: su altura respecto de la nota del parche (`razon`), cuánto cae por segundo (`caida`, en
// dB/s, medido a la altura original), con qué fuerza parte (`nivel`, lineal) y en qué punto de su
// vuelta parte (`fase`, en radianes). Suena como  nivel · e^(−t·caída/8,686) · sen(2π·Hz·t + fase).
#pragma once
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace mvtrongvn {

struct Tono {
  double razon, caida, nivel, fase;
  // EL TONO QUE SE TRANSFORMA (2026-12-16, JP: «el golpe hace un tono grave que se va convirtiendo
  // en otra cosa según la forma del cuenco»): parte `subeSt` semitonos más arriba y baja a su altura
  // en `subeMs` ms (constante de tiempo), aparte de la caída de todo el parche. 0 = un tono fijo.
  // En el archivo van como quinta y sexta columna, solo si el tono las usa.
  double subeSt = 0, subeMs = 0;
  // LA FORMA DEL TONO EN EL CUERO (0.11.0, el lugar del golpe): el orden de Bessel `m` (cuántas
  // líneas que pasan por el centro) y el cero `z` (j_mn). Con ellas, cuánto suena el tono depende de
  // dónde cae la vara: J_m(z·r). En el archivo, séptima y octava columna (las del tono que se
  // transforma van antes, en 0 si no se usan). m < 0 = no se sabe: el lugar no lo cambia.
  double m = -1, z = 0;
};

// El roce del golpe: un ruido corto, filtrado entre `bajo` y `alto` Hz, que parte con `nivel` y
// cae `caida` dB por segundo. Nivel 0: sin ruido.
struct Ruido {
  double nivel = 0, caida = 1000, bajo = 200, alto = 2000;
};

struct Parche {
  std::string nombre;
  double base;    // Hz de la nota que queda sonando en la grabación
  double raiz;    // nota MIDI en la que el parche suena como se grabó
  double corte;   // desde esta razón hacia arriba, los tonos del cuerpo son «el retumbo»
  double caidaSt; // la caída de altura: cuántos semitonos arriba parte todo el parche...
  double caidaMs; // ...y en cuánto baja (constante de tiempo: a los 3×caidaMs ya casi llegó)
  std::vector<Tono> cuerpo;  // los tonos que se oyen como la nota y su retumbo
  std::vector<Tono> golpe;   // los que arman el golpe: casi todos se apagan o corrigen en 60 ms
  double retumbo = 0;  // dB que se suman, por defecto, a los tonos del cuerpo sobre el corte
  Ruido ruido;         // el roce del golpe
  double saturar = 0;  // dB de empuje antes de saturar (como una distorsión suave); 0 = limpio
  double subida = 1;   // por cuánto se multiplica la subida del principio (la lana: más blanda); 1 = la de siempre
  double lugar = 0.65; // dónde se golpeó (o calculó) el parche: 0 = el centro, 1 = el borde del cuero
  // EL CUENCO (0.12.0): el tambor tiene la madera calculada (`cuenco.hpp`) y el final de la perilla Lugar
  // es el golpe en la madera del borde. 0 = no; 1 = con la vara con lana; 2 = con la vara pelada.
  int madera = 0;
};

// KULTRUN (2026-11-29): un golpe de la grabación «MP_kultrumsolitario2» de JP, 2 s. Doce tonos
// del cuerpo ajustados por mínimos cuadrados sobre los primeros 500 ms (altura y caída medidas del
// espectro) y cuarenta del golpe, ajuste voraz sobre lo que quedaba en los primeros 250 ms.
// Al principio manda el tono de 136 Hz (razón 1,154) y queda el de 117,7 Hz: el relevo es lo que
// se oye como «la nota viaja».
// La caída de altura es tenue: probando caídas de 0 a 6 semitonos sobre la grabación, la que mejor
// calza es un cuarto de semitono en unos 20 ms (y mejora el ajuste apenas 0,3 dB); con 1 semitono
// o más el ajuste empeora. En este golpe el cuero casi no se estira.
inline const Parche& kultrun() {
  static const Parche p = {
    "Kultrun viejo", 117.7, 46.0, 1.70, 0.25, 20.0,
    {
      {1.0000, 20, 0.14672, -0.9244},
      {1.1538, 170, 0.68655, -1.6588},
      {1.2549, 120, 0.07476, 2.3484},
      {1.4019, 55, 0.06730, -1.8515},
      {1.7799, 85, 0.06894, 1.4997},
      {1.9711, 45, 0.01844, 1.6249},
      {2.1665, 60, 0.01697, 1.1050},
      {2.4469, 65, 0.05449, 0.3724},
      {2.5472, 80, 0.02852, 0.2249},
      {2.6890, 85, 0.02443, -2.6061},
      {3.0977, 100, 0.00289, -2.9108},
      {3.9635, 110, 0.03228, 0.9532},
    },
    {
      {0.4407, 600, 0.02880, 2.4979},
      {0.6179, 600, 0.05270, 2.1240},
      {0.9038, 600, 0.11062, 0.6588},
      {1.0377, 60, 0.00591, -0.3814},
      {1.1173, 60, 0.00859, 1.9605},
      {1.2352, 60, 0.01174, 2.1874},
      {1.2640, 60, 0.00875, -0.8856},
      {1.3040, 200, 0.02203, -2.9491},
      {1.3097, 120, 0.00705, 1.9670},
      {1.3890, 60, 0.01727, 0.4334},
      {1.4148, 60, 0.01067, -2.6751},
      {1.4489, 200, 0.03591, 1.7596},
      {1.6804, 350, 0.00927, 1.1648},
      {1.7235, 200, 0.08879, 0.9989},
      {1.8039, 60, 0.03884, 2.1744},
      {2.0637, 60, 0.00899, 1.9915},
      {2.7161, 200, 0.01201, 2.7517},
      {2.7676, 120, 0.03336, 3.0873},
      {2.7905, 3000, 0.29201, 0.7393},
      {2.8530, 120, 0.01278, 1.0356},
      {3.0582, 350, 0.01632, -2.5503},
      {3.1101, 60, 0.01011, 2.8548},
      {3.3622, 120, 0.00736, 1.1113},
      {3.5099, 60, 0.01051, 2.8878},
      {3.6023, 120, 0.01001, -0.2800},
      {3.7137, 120, 0.01406, -2.9747},
      {3.7421, 60, 0.00435, 2.3079},
      {3.8129, 3000, 0.22814, 2.3710},
      {3.9736, 60, 0.01126, -2.2549},
      {4.0107, 60, 0.00493, 2.2340},
      {4.2131, 200, 0.01150, -1.5347},
      {4.5969, 120, 0.00571, 0.3737},
      {4.6371, 200, 0.01168, -0.6653},
      {4.6876, 3000, 0.02740, -2.8278},
      {4.9339, 120, 0.00956, -0.0266},
      {5.3828, 200, 0.01708, 1.6863},
      {5.6891, 200, 0.01285, -2.0846},
      {5.8229, 200, 0.00687, 1.5338},
      {6.5343, 3000, 0.03897, -2.7297},
      {6.5514, 200, 0.00465, 0.6987},
    },
    9.0,  // (a JP le gustó con los tonos de arriba 9 dB sobre lo medido)
    {0, 1000, 200, 2000},
    0.0,
  };
  return p;
}

// BOMBO TIPO 808 (2026-11-29, JP: «me interesa más que el 808 tenga esa caída y que el kultrun la
// maneje de la misma manera aunque sea tenue»). No está medido de ninguna grabación: es la receta
// conocida, un solo tono casi puro que parte una octava arriba y cae a la nota. Suena en Do 2.
inline const Parche& bombo808() {
  static const Parche p = {
    "Bombo tipo 808", 65.406, 36.0, 99.0, 12.0, 15.0,
    {
      {1.0000, 28, 0.90000, 0.0000},
    },
    {},
    0.0,
    {0, 1000, 200, 2000},
    0.0,
  };
  return p;
}

// BOMBO TIPO 909 (2026-11-29). Tampoco está medido: la receta conocida. Más corto y más duro que
// el 808: un tono con algo de sus impares (como un triángulo) que cae dos octavas, un chasquido de
// ruido brillante muy corto y saturación.
inline const Parche& bombo909() {
  static const Parche p = {
    "Bombo tipo 909", 55.0, 33.0, 99.0, 24.0, 18.0,
    {
      {1.0000, 200, 0.80000, 0.0000},
      {3.0000, 260, 0.08000, 0.0000},
      {5.0000, 320, 0.03000, 0.0000},
    },
    {},
    0.0,
    {0.30, 4500, 1500, 7000},
    8.0,
  };
  return p;
}

// Un parche por su nombre corto (para las herramientas). Si no existe, nullptr.
inline const Parche* parchePorNombre(const char* n) {
  const std::string s = n ? n : "";
  if (s == "kultrun_viejo") return &kultrun();  // (el kultrun a secas es el de JP, en parches/kultrun.parche)
  if (s == "bombo808") return &bombo808();
  if (s == "bombo909") return &bombo909();
  return nullptr;
}

// UN PARCHE EN UN ARCHIVO DE TEXTO (`.parche`), para no tener que recompilar: lo escribe `medir` y
// lo leen `tocar` y el plugin. Una línea por dato; lo que va después de `#` no cuenta.
//
//   nombre Sesto
//   base 205.03            (Hz)
//   raiz 56                (nota MIDI en la que suena como se grabó)
//   corte 99               (razón desde la que empieza el retumbo)
//   caida 0.25 20          (semitonos y ms de la caída de altura)
//   retumbo 0              (dB)
//   saturar 0              (dB)
//   subida 1.5             (opcional: la subida del principio, más blanda con lana)
//   madera 1               (opcional: con el cuenco calculado; 1 = vara con lana, 2 = pelada)
//   ruido 0.01 900 300 2500   (nivel, dB/s, Hz bajo, Hz alto)
//   cuerpo
//   1.0000 120 0.80000 -1.2300   (razón, caída dB/s, nivel, fase) — uno por línea
//   0.9885 48.7 0.30000 0 1.5 89  (además, si el tono se transforma: sube en semitonos y su tiempo en ms)
//   1.5360 33.1 0.01400 0 0 0 2 5.13562  (además, su forma en el cuero: m y z, para el lugar del golpe)
//   golpe
//   ...
inline bool escribirParche(const Parche& p, const std::string& ruta, const std::string& comentario = "") {
  FILE* f = std::fopen(ruta.c_str(), "w");
  if (!f) return false;
  std::fprintf(f, "# Mütrongün — parche%s%s\n", comentario.empty() ? "" : ": ", comentario.c_str());
  std::fprintf(f, "nombre %s\nbase %.4f\nraiz %.2f\ncorte %.3f\ncaida %.3f %.2f\nretumbo %.2f\nsaturar %.2f\n", p.nombre.c_str(), p.base, p.raiz,
               p.corte, p.caidaSt, p.caidaMs, p.retumbo, p.saturar);
  if (p.subida != 1) std::fprintf(f, "subida %.2f\n", p.subida);
  if (p.lugar != 0.65) std::fprintf(f, "lugar %.3f\n", p.lugar);
  if (p.madera != 0) std::fprintf(f, "madera %d\n", p.madera);
  std::fprintf(f, "ruido %.6f %.1f %.1f %.1f\n", p.ruido.nivel, p.ruido.caida, p.ruido.bajo, p.ruido.alto);
  std::fprintf(f, "cuerpo\n");
  for (const auto& t : p.cuerpo) {
    std::fprintf(f, "%.5f %.1f %.6f %.4f", t.razon, t.caida, t.nivel, t.fase);
    if (t.subeSt != 0 || t.m >= 0) std::fprintf(f, " %.3f %.1f", t.subeSt, t.subeMs);
    if (t.m >= 0) std::fprintf(f, " %.0f %.5f", t.m, t.z);
    std::fprintf(f, "\n");
  }
  std::fprintf(f, "golpe\n");
  for (const auto& t : p.golpe) std::fprintf(f, "%.5f %.1f %.6f %.4f\n", t.razon, t.caida, t.nivel, t.fase);
  return std::fclose(f) == 0;
}

inline bool leerParche(const std::string& ruta, Parche& p, std::string& error) {
  FILE* f = std::fopen(ruta.c_str(), "r");
  if (!f) {
    error = "no se pudo abrir " + ruta;
    return false;
  }
  p = Parche{"", 0, 60, 99, 0, 10, {}, {}, 0, {0, 1000, 200, 2000}, 0};
  int seccion = 0;  // 0 datos, 1 cuerpo, 2 golpe
  char linea[512];
  int n = 0;
  bool ok = true;
  while (ok && std::fgets(linea, sizeof linea, f)) {
    n++;
    if (char* c = std::strchr(linea, '#')) *c = 0;
    char clave[64] = {0};
    if (std::sscanf(linea, "%63s", clave) != 1) continue;
    const std::string k = clave;
    const char* resto = linea + (std::strstr(linea, clave) - linea) + k.size();
    if (k == "cuerpo") { seccion = 1; continue; }
    if (k == "golpe") { seccion = 2; continue; }
    if (seccion) {
      Tono t;
      const int leidos = std::sscanf(linea, "%lf %lf %lf %lf %lf %lf %lf %lf", &t.razon, &t.caida, &t.nivel, &t.fase, &t.subeSt, &t.subeMs, &t.m, &t.z);
      if (leidos != 4 && leidos != 6 && leidos != 8) ok = false;
      else (seccion == 1 ? p.cuerpo : p.golpe).push_back(t);
    } else if (k == "nombre") {
      std::string v = resto;
      while (!v.empty() && (v[0] == ' ' || v[0] == '\t')) v.erase(0, 1);
      while (!v.empty() && (v.back() == '\n' || v.back() == '\r' || v.back() == ' ')) v.pop_back();
      p.nombre = v;
    } else if (k == "base") ok = std::sscanf(resto, "%lf", &p.base) == 1;
    else if (k == "raiz") ok = std::sscanf(resto, "%lf", &p.raiz) == 1;
    else if (k == "corte") ok = std::sscanf(resto, "%lf", &p.corte) == 1;
    else if (k == "caida") ok = std::sscanf(resto, "%lf %lf", &p.caidaSt, &p.caidaMs) == 2;
    else if (k == "retumbo") ok = std::sscanf(resto, "%lf", &p.retumbo) == 1;
    else if (k == "saturar") ok = std::sscanf(resto, "%lf", &p.saturar) == 1;
    else if (k == "subida") ok = std::sscanf(resto, "%lf", &p.subida) == 1;
    else if (k == "lugar") ok = std::sscanf(resto, "%lf", &p.lugar) == 1;
    else if (k == "madera") ok = std::sscanf(resto, "%d", &p.madera) == 1;
    else if (k == "ruido") ok = std::sscanf(resto, "%lf %lf %lf %lf", &p.ruido.nivel, &p.ruido.caida, &p.ruido.bajo, &p.ruido.alto) == 4;
    else ok = false;
  }
  std::fclose(f);
  if (!ok) {
    error = ruta + ": no se entiende la línea " + std::to_string(n);
    return false;
  }
  if (p.base <= 0 || p.cuerpo.empty()) {
    error = ruta + ": le falta la base o los tonos del cuerpo";
    return false;
  }
  return true;
}

}  // namespace mvtrongvn
