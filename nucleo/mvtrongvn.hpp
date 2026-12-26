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
#include "cuenco.hpp"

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

// Un filtro pasa banda (de dos polos, ganancia 1 en el centro), entre `bajo` y `alto` Hz.
struct PasaBanda {
  double b0 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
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
    z1 = z2 = 0;
  }
  double operator()(double x) {
    const double y = b0 * x + z1;
    z1 = -a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
  }
};

// Lo que se puede mover de un golpe. Como se midió: intensidad 100/127, largo 1, caída 1.
struct Ajustes {
  double volumen = 0.7;     // solo el nivel, no cambia el sonido (con 0,7 el kultrun medido llega a 0,87)
  double intensidad = 100.0 / 127;  // 0..1: la fuerza del golpe, como la velocidad MIDI / 127. 100 (0,787)
                            // es como se midió el parche (JP: «que 100 sea el perfect»); 127 es lo más
                            // fuerte. Ver INTENSIDAD, abajo.
  double largo = 1.0;       // 1 = la cola medida; 2 = el doble de larga
  double retumbo = -1;      // dB a los tonos del cuerpo sobre el corte; negativo = los del parche
                            // (el kultrun trae 9: a JP le gustó así)
  double caida = 1.0;       // cuánta caída de altura: 1 = la del parche, 0 = sin caída, 2 = el doble
  double tension = 0.0;     // -1..1, sin cambiar el tamaño: 0 = como se midió, -1 = aflojado, 1 = muy
                            // estirado. Sale de las tres afinaciones grabadas del kultrun de JP (ver
                            // DISENO.md). No pasa de 1: más estirado sonaría a pelota de plástico.
                            // Se puede mover golpe a golpe (p. ej., bajarla de a poco: el cuero se enfría).
  // LOS FINOS (0.6.0, JP: «y los otros parámetros, los más complejos?» — «todas, carpetas»). Con
  // estos valores de partida el golpe suena exactamente igual que sin ellos.
  double tamano = 1.0;       // el diámetro: 1 = el medido, 1,2 = un 20 % más grande (más grave y lento)
  double caidaTiempo = 1.0;  // por cuánto se multiplica lo que dura la caída de altura
  double golpeDb = 0.0;      // dB a los tonos del golpe (los de arriba del principio)
  double golpeCaida = 1.0;   // por cuánto se multiplica la caída (dB/s) de los tonos del golpe
  double subida = 1.0;       // por cuánto se multiplica la subida del principio (más = más blando)
  double corte = 0.0;        // desde qué razón cuenta el retumbo (0 = la del parche; los medidos traen 99,
                             // o sea sin retumbo: con 1,3 el retumbo mueve todo lo de arriba de la nota)
  double brillo = 0.0;       // dB por octava a los tonos del cuerpo (negativo = más oscuro)
  double inclinacion = 0.0;  // la caída del cuerpo, por octava: 1 = los de arriba se apagan el doble de rápido
  double sensibilidad = 1.0; // cuánto cambia el sonido con la velocidad: 0 = todos como el 100, 2 = el doble
  double saturar = 0.0;      // dB de empuje sumados a los del parche
  double roceDb = 0.0;       // dB al roce (el ruido del principio)
  double roceCaida = 1.0;    // por cuánto se multiplica la caída del roce (más = más corto)
  double roceBanda = 1.0;    // por cuánto se multiplica la banda del roce (más = más agudo)
  // dónde cae la vara (0.11.0): 0 = el centro, 1 = el borde del cuero; negativo = donde se golpeó el parche
  double lugar = -1;
  // la lana de la vara: 1 = con lana (el parche), 0 = la vara pelada (el «_sin_lana» del tambor, si tiene)
  double lana = 1.0;
  // EL CUENCO (0.12.0; solo en los tambores con madera calculada, `madera` en el parche): la boca en cm
  // (también agranda el cuero: 40 = el kultrun de JP), el alto y el fondo plano como parte del diámetro,
  // el grosor de la pared en la boca (cm; engruesa hacia el fondo) y la madera (número, ver
  // `cuenco_datos.hpp`). Con la perilla Lugar sobre 0,9, la vara va pasando del cuero a la madera del borde.
  double diametro = 40.0, alto = 0.43, fondo = 0.43, grosor = 1.5, madera = 0;
};

// Lo que hace la tensión, sacado del kultrun de JP (la buscada queda en 127 Hz):
//   aflojado: 64 Hz (12 semitonos abajo), baja 5 semitonos y más lento. A oído (JP): los graves no
//     suenan porque el cuero no está tenso, queda más corto y apagado, y al final suena más a caja.
//   muy estirado: 145 Hz (2,3 semitonos arriba), baja menos de 1 semitono en 50 ms; aparecen más
//     agudos y los bajos siguen estando, y el golpe suena a cuero duro: más seco, más agudo y más
//     rápido (los tonos del golpe suben y se apagan antes; parte más de golpe).
// LA INTENSIDAD, medida en el kultrun de JP (2026-11-30, diez golpes de despacio a fuerte, en 136 Hz):
//   - el cuerpo sube unos 15 dB desde lo más suave hasta el golpe medio y después casi no sube
//     (unos 3 dB más); lo que sigue subiendo es el golpe de arriba;
//   - los agudos suben con la fuerza: más o menos 1 dB por cada dB que sube el cuerpo, y siguen
//     subiendo cuando el cuerpo ya no;
//   - la caída de la nota: nada en los suaves, 1 semitono en el medio, ~2,4 en los más fuertes;
//   - la cola se apaga igual (35 dB/s) hasta los fuertes; en los más fuertes, hasta 1,6 veces más rápido.
// La toma va de 0,1 a 1 (golpes 1 a 10). El parche medido es como el cuarto (0,4), y queda en la
// velocidad 100; de 100 a 127 caben los golpes del 4 al 10. Todo se cuenta respecto del golpe medido
// (r = golpe / 0,4).
struct Fuerza {
  double r = 1;        // golpe / 0,4 (1 = el medido)
  double cuerpo = 1;   // nivel del cuerpo
  double arriba = 1;   // por cuánto se multiplica el golpe de arriba
  double caida = 1;    // cuánto de la caída de la nota del parche
  double cola = 1;     // por cuánto se multiplica la caída (dB/s) del cuerpo
  double redondo = 0;  // 0..1: los suaves tocan el cuero más rato (la subida del principio es más larga)
  explicit Fuerza(double intensidad, double sensibilidad = 1.0) {
    double v = 127.0 * (intensidad < 0 ? 0 : (intensidad > 1 ? 1 : intensidad));  // velocidad
    // la sensibilidad abre o cierra la velocidad alrededor del 100 (el golpe medido)
    if (sensibilidad != 1.0) {
      v = 100.0 + (v - 100.0) * (sensibilidad > 0 ? sensibilidad : 0);
      v = v < 0 ? 0 : (v > 127 ? 127 : v);
    }
    // de velocidad a golpe de la toma: 0..100 -> 0..0,4 y 100..127 -> 0,4..1
    const double f = v <= 100 ? 0.4 * v / 100.0 : 0.4 + 0.6 * (v - 100.0) / 27.0;
    r = f / 0.4;
    cuerpo = r <= 1 ? std::pow(r, 1.8) : std::min(1.4, 1.0 + 0.4 * (r - 1.0));
    arriba = r;
    caida = r < 0.5 ? 0 : (r <= 1 ? (r - 0.5) / 0.5 : 1.0 + 0.53 * (r - 1.0));
    cola = f > 0.7 ? 1.0 + 2.0 * (f - 0.7) : 1.0;
    redondo = r < 1 ? 1.0 - r : 0;
  }
};

struct Tension {
  double semitonos = 0;  // cuánto se corre la nota
  double caida = 1;      // por cuánto se multiplica la caída de altura
  double tiempo = 1;     // por cuánto se multiplica lo que dura esa caída
  double flojo = 0;      // 0..1: cuánto se pierden los graves y se acorta (aflojado)
  double brillo = 0;     // 0..1: cuánto suben los agudos (estirado)
  explicit Tension(double t) {
    t = t < -1 ? -1 : (t > 1 ? 1 : t);
    if (t < 0) {
      const double a = -t;
      semitonos = -11.9 * a;
      caida = std::pow(5.0, a);
      tiempo = std::pow(1.4, a);
      flojo = a;
    } else {
      semitonos = 2.3 * t;
      caida = std::pow(0.8, t);
      tiempo = std::pow(0.25, t);
      brillo = t;
    }
  }
};

// J_m(x), la función de Bessel (0.11.0, el lugar del golpe): la integral de Bessel por trapecios en
// un período entero (exacta muy rápido para un integrando periódico). Igual en `wam/nucleo.js`.
inline double besselJ(int m, double x) {
  const int N = 128;
  double s = 0;
  for (int i = 0; i < N; i++) {
    const double tau = 2.0 * PI * i / N;
    s += std::cos(m * tau - x * std::sin(tau));
  }
  return s / N;
}
// Cuánto cambia un tono del cuerpo al golpear en `lugar` en vez de en `ref` (con la forma del tono):
// J_m(z·lugar) / J_m(z·ref), entre −60 dB y +6 dB (cerca de una línea sin movimiento no se dispara).
inline double porLugar(const Tono& t, double lugar, double ref) {
  if (t.m < 0 || lugar < 0) return 1.0;
  const double l = lugar > 0.97 ? 0.97 : lugar;
  const double b = std::fabs(besselJ(static_cast<int>(t.m), t.z * ref));
  const double a = std::fabs(besselJ(static_cast<int>(t.m), t.z * l));
  double r = a / (b > 1e-3 ? b : 1e-3);
  return r > 2.0 ? 2.0 : (r < 0.001 ? 0.001 : r);
}

class Tambor {
 public:
  explicit Tambor(double fm = 44100.0, const Parche& p = kultrun()) : fm_(fm), p_(&p) {}

  void ponerParche(const Parche& p) { p_ = &p; }

  // Las otras dos afinaciones MEDIDAS del mismo tambor (pueden faltar): con ellas, la tensión pasa
  // de un parche medido a otro (aflojado <- el parche -> muy estirado) en vez de estimar las puntas.
  // Sin ellas, la tensión se estima (struct Tension). JP, 2026-12-01: los medidos «suenan súper».
  void ponerTensiones(const Parche* flojo, const Parche* estirado) {
    flojo_ = flojo;
    estirado_ = estirado;
  }

  // El mismo tambor tocado con la vara pelada, sin lana (puede faltar), con sus afinaciones.
  void ponerPelado(const Parche* pelado, const Parche* flojo = nullptr, const Parche* estirado = nullptr) {
    pelado_ = pelado;
    peladoFlojo_ = flojo;
    peladoEstirado_ = estirado;
  }

  // Un golpe en una nota MIDI (puede llevar decimales). Un golpe nuevo NO corta al anterior
  // (2026-11-29, JP: «suena muy duro el golpe en el ritmo»): el parche sigue sonando y el golpe se
  // suma encima, como en un tambor de verdad. Solo si se juntan demasiados se apaga el más viejo.
  // LA LANA (0.9.0, JP: «dale con perilla de lana, o vara pelada»): con el juego de la vara pelada
  // (ponerPelado), el golpe es una mezcla de los dos juegos —con lana y pelada—, cada uno en su voz,
  // de la misma potencia (como la tensión). Con lana 1, o sin juego pelado, es el golpe de siempre.
  void golpear(double nota, const Ajustes& a = Ajustes()) {
    const double l = a.lana < 0 ? 0 : (a.lana > 1 ? 1 : a.lana);
    if (!pelado_ || l >= 1) { golpearParche(p_, flojo_, estirado_, nota, a, 1.0); return; }
    const double conLana = std::sin(l * PI / 2), pelada = std::cos(l * PI / 2);
    if (conLana > 1e-6) golpearParche(p_, flojo_, estirado_, nota, a, conLana);
    golpearParche(pelado_, peladoFlojo_, peladoEstirado_, nota, a, pelada);
  }

  // Un golpe de UN juego de parches (el parche y sus afinaciones), con su volumen por `peso`.
  void golpearParche(const Parche* P, const Parche* fl, const Parche* es, double nota, const Ajustes& a, double peso) {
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
    // el tambor entero, más chico o más grande (por la nota y por el tamaño)
    double k = std::pow(2.0, (nota - P->raiz) / 12.0) / (a.tamano > 0.1 ? a.tamano : 0.1);
    // EL CUENCO: el diámetro agranda o achica el tambor entero; sobre Lugar 0,9 el golpe pasa al borde de
    // madera (b: 0 = en el cuero, 1 = en la madera): el cuero sigue sonando, el golpe del cuero y el roce no
    const bool conCuenco = P->madera > 0;
    if (conCuenco) k *= 40.0 / (a.diametro > 5 ? a.diametro : 5);
    const double b = (conCuenco && a.lugar > 0.9) ? (a.lugar >= 1 ? 1.0 : (a.lugar - 0.9) / 0.1) : 0.0;
    std::vector<TonoCuenco> madera;
    double nivelCuero = 1;
    if (b > 0) tonosCuenco(a.diametro, a.alto, a.fondo, a.grosor, a.madera, P->madera, madera, nivelCuero);
    const double enCuero = (1 - b) + b * nivelCuero, enGolpe = 1 - b;
    // LA TENSIÓN. Con la otra afinación medida (q), el golpe es una mezcla de los dos parches, los dos
    // llevados a la misma nota (entre medio de las dos, en semitonos): con 0 es solo el parche, con
    // -1 o 1 solo el medido. Sin ella, se estima (struct Tension).
    const double tt = a.tension < -1 ? -1 : (a.tension > 1 ? 1 : a.tension);
    const Parche* q = tt < 0 ? fl : (tt > 0 ? es : nullptr);
    const double mq = q ? std::fabs(tt) : 0;  // cuánto del medido
    const Tension te(q ? 0.0 : tt);  // el mismo tambor, más flojo o más estirado: solo la altura, no las caídas
    const double kt = std::pow(2.0, te.semitonos / 12.0);
    const double baseT = q ? std::pow(P->base, 1.0 - mq) * std::pow(q->base, mq) : P->base;
    const double pesoP = std::cos(mq * PI / 2), pesoQ = std::sin(mq * PI / 2);  // (misma potencia)
    const double ret = std::pow(10.0, (a.retumbo < 0 ? P->retumbo : a.retumbo) / 20.0);
    const double largo = a.largo > 0.05 ? a.largo : 0.05;
    const Fuerza fz(a.intensidad, a.sensibilidad);
    const double fuerza = fz.r;  // 1 = el golpe medido
    // la fuerza mueve el nivel del cuerpo y, encima, los tonos del golpe
    // (el volumen se pone a la salida, después de saturar: así no cambia el sonido)
    const double nivelTodo = fz.cuerpo;
    v.volumen = a.volumen * peso;
    const double saturar = P->saturar + a.saturar;
    v.empuje = std::pow(10.0, saturar / 20.0);
    v.saturar = saturar > 0.01;
    // EL ROCE: un ruido corto filtrado; también crece con la fuerza y se achica con el tambor
    if (P->ruido.nivel > 0 && fuerza > 0) {
      v.ruido = P->ruido.nivel * nivelTodo * fuerza * pesoP;
      if (a.roceDb != 0) v.ruido *= std::pow(10.0, a.roceDb / 20.0);
      v.ruidoBaja = std::exp(-(P->ruido.caida * a.roceCaida * k) / (8.685889638 * fm_));
      v.filtro.poner(P->ruido.bajo * a.roceBanda * k, P->ruido.alto * a.roceBanda * k, fm_);
      v.azar.s = 2463534242u + static_cast<uint32_t>(voces_.size() * 7919 + nota * 104729);
      v.ruido *= enGolpe;
    }
    // (un golpe suave toca el cuero más rato: excita menos los tonos de arriba y parte menos de golpe)
    v.subida = SUBIDA + static_cast<int>(fz.redondo * 110);
    {  // la del parche (la lana deja la subida más blanda), mezclada con la de la otra afinación
      const double ps = q ? (1 - mq) * P->subida + mq * q->subida : P->subida;
      if (ps != 1.0) v.subida = static_cast<int>(v.subida * ps + 1e-9);  // (+1e-9: 0,7·1,5 + 0,3·1,5 no da 1,5 justo)
    }
    // LA CAÍDA DE ALTURA: el golpe estira el cuero y todo el parche parte más agudo y baja a su
    // nota. Es de todo el tambor a la vez (todos los tonos suben en la misma proporción) y crece
    // con la fuerza del golpe (medido: nada en los suaves, ~2,4 veces la del golpe medio en los fuertes).
    const double caidaSt = q ? (1 - mq) * P->caidaSt + mq * q->caidaSt : P->caidaSt;
    const double caidaMs = q ? (1 - mq) * P->caidaMs + mq * q->caidaMs : P->caidaMs;
    v.desvio = caidaSt * te.caida * (a.caida > 0 ? a.caida : 0) * fz.caida;
    const double tau = (caidaMs > 0.1 ? caidaMs : 0.1) * te.tiempo * (a.caidaTiempo > 0.05 ? a.caidaTiempo : 0.05) * 0.001 * fm_ / k;  // en muestras
    v.baja = std::exp(-static_cast<double>(PASO) / tau);
    double refLugar = P->lugar;  // dónde se golpeó el parche que se está poniendo
    auto poner = [&](const Tono& t, double nivelMedido, double caida, bool esGolpe) {
      const double hz = baseT * t.razon * k * kt;
      const double octavas = std::log2(t.razon > 1 ? t.razon : 1);
      // más fuerte, más agudos (0,4 por octava; medido: ~1 dB por cada dB de cuerpo)
      double nivel = nivelMedido * std::pow(fuerza > 1e-6 ? fuerza : 1e-6, 0.4 * octavas);
      // flojo: los graves (bajo 1,6 veces la nota) se pierden hasta 14 dB, los de arriba bajan 4 dB
      // por octava y todo se apaga antes: queda corto, más a caja
      if (te.flojo > 0 && !esGolpe) {
        const double l = std::log2(t.razon > 0.1 ? t.razon : 0.1), techo = std::log2(1.6);
        double grave = (techo - l) / techo;
        grave = grave < 0 ? 0 : (grave > 1.5 ? 1.5 : grave);
        nivel *= std::pow(10.0, -(14.0 * grave + 4.0 * octavas) * te.flojo / 20.0);
        caida *= 1.0 + 1.2 * te.flojo;
      }
      // estirado: los de arriba suben 3 dB por octava (hasta 12 dB); los bajos quedan
      if (te.brillo > 0 && !esGolpe) {
        const double db = 3.0 * te.brillo * octavas;
        nivel *= std::pow(10.0, (db > 12 ? 12 : db) / 20.0);
      }
      // los finos: el brillo y la inclinación al cuerpo, el nivel y la caída al golpe
      if (!esGolpe) {
        if (a.brillo != 0) nivel *= std::pow(10.0, a.brillo * octavas / 20.0);
        if (a.inclinacion != 0) caida *= std::pow(2.0, a.inclinacion * octavas);
      } else {
        if (a.golpeDb != 0) nivel *= std::pow(10.0, a.golpeDb / 20.0);
        if (a.golpeCaida != 1.0) caida *= a.golpeCaida;
      }
      if (!esGolpe) nivel *= porLugar(t, a.lugar, refLugar);
      nivel *= esGolpe ? enGolpe : enCuero;
      if (hz >= 0.45 * fm_ || nivel <= 0) return;
      Giro g{};
      g.w = 2.0 * PI * hz / fm_;
      // al achicar el tambor todo pasa más rápido: la caída sube con la altura
      g.r = std::exp(-(caida * k) / (8.685889638 * fm_));
      g.cr = g.r * std::cos(g.w);
      g.ci = g.r * std::sin(g.w);
      // el tono que se transforma: crece con la fuerza como la caída del parche, y es más rápido en
      // un tambor más chico
      if (t.subeSt != 0 && !esGolpe) {
        g.sube = t.subeSt * (a.caida > 0 ? a.caida : 0) * fz.caida;
        const double ts = (t.subeMs > 0.1 ? t.subeMs : 0.1) * 0.001 * fm_ / k;  // en muestras
        g.subeBaja = std::exp(-static_cast<double>(PASO) / ts);
        if (g.sube != 0) v.transforma = true;
      }
      g.x = nivelTodo * nivel * std::cos(t.fase);
      g.y = nivelTodo * nivel * std::sin(t.fase);
      v.giros.push_back(g);
    };
    for (const auto& t : P->cuerpo) poner(t, pesoP * t.nivel * (t.razon >= (a.corte > 0 ? a.corte : P->corte) ? ret : 1.0), t.caida * fz.cola / largo, false);
    if (q && pesoQ > 1e-6) {
      const double retQ = std::pow(10.0, (a.retumbo < 0 ? q->retumbo : a.retumbo) / 20.0);
      refLugar = q->lugar;
      for (const auto& t : q->cuerpo) poner(t, pesoQ * t.nivel * (t.razon >= (a.corte > 0 ? a.corte : q->corte) ? retQ : 1.0), t.caida * fz.cola / largo, false);
      for (const auto& t : q->golpe) poner(t, pesoQ * t.nivel * fz.arriba, t.caida, true);
    }
    // EL GOLPE, lejos de la tensión medida, suena a cuero duro (JP: «una caja de zapatos, pero de
    // cuero»), no a cartón: más fuerte arriba (hasta 3 dB por octava, 9 dB como mucho), más corto y
    // con la subida del principio más rápida. Vale para el aflojado y para el estirado.
    const double duro = te.flojo + te.brillo;  // (solo uno de los dos no es cero)
    for (const auto& t : P->golpe) {
      double nivel = pesoP * t.nivel * fz.arriba, caida = t.caida;
      if (duro > 0) {
        const double db = 2.0 * duro + 3.0 * duro * std::log2(t.razon > 1 ? t.razon : 1);
        nivel *= std::pow(10.0, (db > 9 ? 9 : db) / 20.0);
        caida *= 1.0 + duro;
      }
      poner(t, nivel, caida, true);
    }
    // LA MADERA DEL BORDE: sus tonos no cambian con la tensión ni con la caída de altura del cuero
    for (const auto& t : madera) {
      if (t.hz >= 0.45 * fm_ || t.nivel <= 0) continue;
      Giro g{};
      g.w = 2.0 * PI * t.hz / fm_;
      g.r = std::exp(-t.caida / (8.685889638 * fm_));
      g.cr = g.r * std::cos(g.w);
      g.ci = g.r * std::sin(g.w);
      g.fijo = true;
      g.x = nivelTodo * b * t.nivel * std::cos(t.fase);
      g.y = nivelTodo * b * t.nivel * std::sin(t.fase);
      v.giros.push_back(g);
    }
    if (duro > 0) v.subida = static_cast<int>(v.subida * (1.0 - 0.6 * duro)) + 2;
    if (a.subida != 1.0) {
      v.subida = static_cast<int>(v.subida * (a.subida > 0 ? a.subida : 0));
      if (v.subida < 1) v.subida = 1;
    }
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
        if ((v.desvio > 0 || v.transforma) && v.edad % PASO == 0) {
          const bool sigue = v.desvio > FIN_DESVIO;
          const double d = sigue ? v.desvio : 0.0;
          bool quedan = false;
          for (auto& g : v.giros) {
            if (g.fijo) continue;
            const double s = std::fabs(g.sube) > FIN_DESVIO ? g.sube : 0.0;
            const double f = (d != 0 || s != 0) ? std::pow(2.0, (d + s) / 12.0) : 1.0;
            g.cr = g.r * std::cos(g.w * f);
            g.ci = g.r * std::sin(g.w * f);
            if (s != 0) { g.sube *= g.subeBaja; quedan = true; }
            else g.sube = 0;
          }
          v.desvio = sigue ? v.desvio * v.baja : 0;
          v.transforma = quedan;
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
    double sube = 0, subeBaja = 1;  // el tono que se transforma: semitonos que va arriba ahora
    bool fijo = false;              // la madera: no sigue la caída de altura del cuero
  };
  struct Voz {
    double nota = 0;
    long edad = 0;
    int ahogo = 0;
    int subida = SUBIDA;
    double desvio = 0;  // semitonos que va arriba ahora
    double baja = 0;    // por cuánto se multiplica el desvío cada PASO
    bool transforma = false;  // algún tono todavía se está transformando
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
  const Parche* flojo_ = nullptr;
  const Parche* estirado_ = nullptr;
  const Parche* pelado_ = nullptr;
  const Parche* peladoFlojo_ = nullptr;
  const Parche* peladoEstirado_ = nullptr;
  std::vector<Voz> voces_;
};

}  // namespace mvtrongvn
