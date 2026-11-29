// MÜTRONGÜN — tambor de parche calculado. El núcleo: solo cuentas, sin nada del sistema ni del
// anfitrión, para que sirva igual en un programa de consola, un plugin o un módulo.
//
// Cómo suena: un golpe hace partir un banco de tonos fijos (los del parche), cada uno con su
// altura respecto de la nota, su fuerza y su caída. No hay audio grabado: los tonos se miden de
// una grabación y se guardan como tabla (`parches.hpp`).
//
// Cada tono se calcula girando un punto: en cada muestra se multiplica por un número de largo
// r < 1 (la caída) y ángulo w (la altura). Es exacto y barato: dos multiplicaciones por tono.
#pragma once
#include <cmath>
#include <vector>
#include "parches.hpp"

namespace mvtrongvn {

constexpr double PI = 3.14159265358979323846;

// Lo que se puede mover de un golpe. Lo medido es: intensidad 1, largo 1, retumbo 0.
struct Ajustes {
  double volumen = 0.7;     // solo el nivel, no cambia el sonido (con 0,7 el kultrun medido llega a 0,87)
  double intensidad = 1.0;  // 0..1: cuánto golpe lleva (PROVISIONAL: falta medir golpes suaves y fuertes)
  double largo = 1.0;       // 1 = la cola medida; 2 = el doble de larga
  double retumbo = 9.0;     // dB que se suman a los tonos del cuerpo sobre el corte (a JP le gustó con 9)
};

class Tambor {
 public:
  explicit Tambor(double fm = 44100.0, const Parche& p = kultrun()) : fm_(fm), p_(&p) {}

  void ponerParche(const Parche& p) { p_ = &p; }

  // Un golpe en una nota MIDI (puede llevar decimales). La misma nota ahoga a la que sonaba.
  void golpear(double nota, const Ajustes& a = Ajustes()) {
    for (auto& v : voces_)
      if (v.nota == nota && v.ahogo == 0) v.ahogo = AHOGO;
    Voz v;
    v.nota = nota;
    const double k = std::pow(2.0, (nota - p_->raiz) / 12.0);  // el tambor entero, más chico o más grande
    const double ret = std::pow(10.0, a.retumbo / 20.0);
    const double largo = a.largo > 0.05 ? a.largo : 0.05;
    const double fuerza = a.intensidad < 0 ? 0 : (a.intensidad > 1 ? 1 : a.intensidad);
    auto poner = [&](const Tono& t, double nivel, double caida) {
      const double hz = p_->base * t.razon * k;
      if (hz >= 0.45 * fm_ || nivel <= 0) return;
      Giro g;
      const double w = 2.0 * PI * hz / fm_;
      // al achicar el tambor todo pasa más rápido: la caída sube con la altura
      const double r = std::exp(-(caida * k) / (8.685889638 * fm_));
      g.cr = r * std::cos(w);
      g.ci = r * std::sin(w);
      g.x = a.volumen * nivel * std::cos(t.fase);
      g.y = a.volumen * nivel * std::sin(t.fase);
      v.giros.push_back(g);
    };
    for (const auto& t : p_->cuerpo) poner(t, t.nivel * (t.razon >= p_->corte ? ret : 1.0), t.caida / largo);
    for (const auto& t : p_->golpe) poner(t, t.nivel * fuerza, t.caida);
    voces_.push_back(std::move(v));
  }

  void callar() { voces_.clear(); }
  int cuantasVoces() const { return static_cast<int>(voces_.size()); }

  // Suma `n` muestras a `salida` (mono).
  void procesar(float* salida, int n) {
    for (auto& v : voces_) {
      double energia = 0;
      for (int i = 0; i < n; i++) {
        double s = 0;
        for (auto& g : v.giros) {
          s += g.y;
          const double x = g.x * g.cr - g.y * g.ci;
          g.y = g.x * g.ci + g.y * g.cr;
          g.x = x;
        }
        // (los primeros 0,4 ms suben de cero, para que no parta con un escalón)
        if (v.edad < SUBIDA) s *= static_cast<double>(v.edad) / SUBIDA;
        v.edad++;
        if (v.ahogo) {
          s *= static_cast<double>(v.ahogo) / AHOGO;
          if (--v.ahogo == 0) {
            v.muerta = true;
            salida[i] += static_cast<float>(s);
            break;
          }
        }
        salida[i] += static_cast<float>(s);
      }
      for (const auto& g : v.giros) energia += g.x * g.x + g.y * g.y;
      if (energia < 1e-12) v.muerta = true;  // bajo −120 dB: la voz se libera
    }
    for (size_t i = 0; i < voces_.size();)
      if (voces_[i].muerta) voces_.erase(voces_.begin() + i);
      else i++;
  }

 private:
  struct Giro {
    double x, y, cr, ci;
  };
  struct Voz {
    double nota = 0;
    long edad = 0;
    int ahogo = 0;
    bool muerta = false;
    std::vector<Giro> giros;
  };
  static constexpr int SUBIDA = 18;   // muestras
  static constexpr int AHOGO = 220;   // muestras: 5 ms
  double fm_;
  const Parche* p_;
  std::vector<Voz> voces_;
};

}  // namespace mvtrongvn
