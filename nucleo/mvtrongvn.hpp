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
#include <cstdint>
#include <vector>
#include "parches.hpp"

namespace mvtrongvn {

constexpr double PI = 3.14159265358979323846;

// Números al azar, siempre los mismos para la misma semilla (xorshift): de -1 a 1.
struct Azar {
  uint32_t s = 2463534242u;
  double operator()() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return static_cast<double>(s) / 2147483648.0 - 1.0;
  }
};

// Un filtro pasa banda (ganancia 1 en el centro), entre `bajo` y `alto` Hz. Pasa dos veces por
// la misma etapa de dos polos: con una sola, lo de fuera de la banda se colaba (en la conga larga,
// el roce de 560 a 1700 Hz dejaba los agudos 20 dB más fuertes que en la grabación).
struct PasaBanda {
  double b0 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0, w1 = 0, w2 = 0;
  void poner(double bajo, double alto, double fm) {
    if (alto > 0.45 * fm) alto = 0.45 * fm;
    if (bajo < 10) bajo = 10;
    if (alto < bajo * 1.05) alto = bajo * 1.05;
    const double f0 = std::sqrt(bajo * alto), q = f0 / (alto - bajo);
    const double w = 2 * PI * f0 / fm, al = std::sin(w) / (2 * q), a0 = 1 + al;
    b0 = al / a0;
    b2 = -al / a0;
    a1 = -2 * std::cos(w) / a0;
    a2 = (1 - al) / a0;
    z1 = z2 = w1 = w2 = 0;
  }
  double operator()(double x) {
    const double y = b0 * x + z1;
    z1 = -a1 * y + z2;
    z2 = b2 * x - a2 * y;
    const double u = b0 * y + w1;
    w1 = -a1 * u + w2;
    w2 = b2 * y - a2 * u;
    return u;
  }
};

// Lo que se puede mover de un golpe. Como se midió: intensidad 1, largo 1, caída 1.
struct Ajustes {
  double volumen = 0.7;     // solo el nivel, no cambia el sonido (con 0,7 el kultrun medido llega a 0,87)
  double intensidad = 1.0;  // 0..1: la fuerza del golpe (PROVISIONAL: falta medir golpes suaves y fuertes).
                            // Más suave suena más bajo y, además, con menos golpe: más redondo.
  double largo = 1.0;       // 1 = la cola medida; 2 = el doble de larga
  double retumbo = -1;      // dB a los tonos del cuerpo sobre el corte; negativo = los del parche
                            // (el kultrun trae 9: a JP le gustó así)
  double caida = 1.0;       // cuánta caída de altura: 1 = la del parche, 0 = sin caída, 2 = el doble
};

class Tambor {
 public:
  explicit Tambor(double fm = 44100.0, const Parche& p = kultrun()) : fm_(fm), p_(&p) {}

  void ponerParche(const Parche& p) { p_ = &p; }

  // Un golpe en una nota MIDI (puede llevar decimales). Un golpe nuevo NO corta al anterior
  // (2026-11-29, JP: «suena muy duro el golpe en el ritmo»): el parche sigue sonando y el golpe se
  // suma encima, como en un tambor de verdad. Solo si se juntan demasiados se apaga el más viejo.
  void golpear(double nota, const Ajustes& a = Ajustes()) {
    int vivas = 0;
    for (const auto& v : voces_)
      if (v.ahogo == 0) vivas++;
    for (auto& v : voces_) {
      if (vivas < MAX_VOCES) break;
      if (v.ahogo == 0) {
        v.ahogo = AHOGO;
        vivas--;
      }
    }
    Voz v;
    v.nota = nota;
    const double k = std::pow(2.0, (nota - p_->raiz) / 12.0);  // el tambor entero, más chico o más grande
    const double ret = std::pow(10.0, (a.retumbo < 0 ? p_->retumbo : a.retumbo) / 20.0);
    const double largo = a.largo > 0.05 ? a.largo : 0.05;
    const double fuerza = a.intensidad < 0 ? 0 : (a.intensidad > 1 ? 1 : a.intensidad);
    // la fuerza baja todo el golpe (0,3 son unos 12 dB menos) y, encima, los tonos del golpe
    // (el volumen se pone a la salida, después de saturar: así no cambia el sonido)
    const double nivelTodo = std::pow(fuerza, 1.2);
    v.volumen = a.volumen;
    v.empuje = std::pow(10.0, p_->saturar / 20.0);
    v.saturar = p_->saturar > 0.01;
    // EL ROCE: un ruido corto filtrado; también crece con la fuerza y se achica con el tambor
    if (p_->ruido.nivel > 0 && fuerza > 0) {
      v.ruido = p_->ruido.nivel * nivelTodo * fuerza;
      v.ruidoBaja = std::exp(-(p_->ruido.caida * k) / (8.685889638 * fm_));
      v.filtro.poner(p_->ruido.bajo * k, p_->ruido.alto * k, fm_);
      v.azar.s = 2463534242u + static_cast<uint32_t>(voces_.size() * 7919 + nota * 104729);
    }
    // (un golpe suave toca el cuero más rato: excita menos los tonos de arriba y parte menos de golpe)
    v.subida = SUBIDA + static_cast<int>((1.0 - fuerza) * 110);
    // LA CAÍDA DE ALTURA: el golpe estira el cuero y todo el parche parte más agudo y baja a su
    // nota. Es de todo el tambor a la vez (todos los tonos suben en la misma proporción) y crece
    // con la fuerza del golpe (PROVISIONAL, como todo lo de la intensidad).
    v.desvio = p_->caidaSt * (a.caida > 0 ? a.caida : 0) * fuerza;
    const double tau = (p_->caidaMs > 0.1 ? p_->caidaMs : 0.1) * 0.001 * fm_ / k;  // en muestras
    v.baja = std::exp(-static_cast<double>(PASO) / tau);
    auto poner = [&](const Tono& t, double nivelMedido, double caida) {
      const double hz = p_->base * t.razon * k;
      const double nivel = nivelMedido * std::pow(fuerza > 1e-6 ? fuerza : 1e-6, 0.6 * std::log2(t.razon > 1 ? t.razon : 1));
      if (hz >= 0.45 * fm_ || nivel <= 0) return;
      Giro g;
      g.w = 2.0 * PI * hz / fm_;
      // al achicar el tambor todo pasa más rápido: la caída sube con la altura
      g.r = std::exp(-(caida * k) / (8.685889638 * fm_));
      g.cr = g.r * std::cos(g.w);
      g.ci = g.r * std::sin(g.w);
      g.x = nivelTodo * nivel * std::cos(t.fase);
      g.y = nivelTodo * nivel * std::sin(t.fase);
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
        // cada PASO muestras, mientras dure la caída, se corrige el giro de cada tono
        if (v.desvio > 0 && v.edad % PASO == 0) {
          const bool sigue = v.desvio > FIN_DESVIO;
          const double f = sigue ? std::pow(2.0, v.desvio / 12.0) : 1.0;
          for (auto& g : v.giros) {
            g.cr = g.r * std::cos(g.w * f);
            g.ci = g.r * std::sin(g.w * f);
          }
          v.desvio = sigue ? v.desvio * v.baja : 0;
        }
        double s = 0;
        for (auto& g : v.giros) {
          s += g.y;
          const double x = g.x * g.cr - g.y * g.ci;
          g.y = g.x * g.ci + g.y * g.cr;
          g.x = x;
        }
        if (v.ruido > 1e-7) {
          s += v.ruido * v.filtro(v.azar());
          v.ruido *= v.ruidoBaja;
        }
        if (v.saturar) s = std::tanh(v.empuje * s) / std::tanh(v.empuje);
        s *= v.volumen;
        // (los primeros 0,4 ms suben de cero, para que no parta con un escalón; más, si el golpe es suave)
        if (v.edad < v.subida) s *= static_cast<double>(v.edad) / v.subida;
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
      if (energia < 1e-12 && v.ruido <= 1e-7) v.muerta = true;  // bajo −120 dB: la voz se libera
    }
    for (size_t i = 0; i < voces_.size();)
      if (voces_[i].muerta) voces_.erase(voces_.begin() + i);
      else i++;
  }

 private:
  struct Giro {
    double x, y, cr, ci, w, r;
  };
  struct Voz {
    double nota = 0;
    long edad = 0;
    int ahogo = 0;
    int subida = SUBIDA;
    double desvio = 0;  // semitonos que va arriba ahora
    double baja = 0;    // por cuánto se multiplica el desvío cada PASO
    bool muerta = false;
    double volumen = 1, empuje = 1;
    bool saturar = false;
    double ruido = 0, ruidoBaja = 0;
    PasaBanda filtro;
    Azar azar;
    std::vector<Giro> giros;
  };
  static constexpr int SUBIDA = 18;   // muestras
  static constexpr int AHOGO = 1323;  // muestras: 30 ms, para que apagar una voz vieja no se oiga
  static constexpr int MAX_VOCES = 8;
  static constexpr int PASO = 16;                // muestras entre correcciones de la caída
  static constexpr double FIN_DESVIO = 0.002;    // semitonos: bajo esto la caída terminó
  double fm_;
  const Parche* p_;
  std::vector<Voz> voces_;
};

}  // namespace mvtrongvn
