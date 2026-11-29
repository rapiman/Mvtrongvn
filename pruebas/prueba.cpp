// Pruebas del núcleo. `make prueba`. Cada línea dice «bien» o «FALLA»; al final, el resumen.
#include <cmath>
#include <cstdio>
#include <vector>
#include "../nucleo/mvtrongvn.hpp"

using namespace mvtrongvn;

static int fallas = 0;
static void ver(const char* que, double x, double espera, double tol) {
  const bool ok = std::fabs(x - espera) <= tol;
  if (!ok) fallas++;
  std::printf("%s  %s: %.4f (se espera %.4f ± %.4f)\n", ok ? "bien " : "FALLA", que, x, espera, tol);
}
static const double FM = 44100.0;
static std::vector<float> tocar(double nota, const Ajustes& a, double seg, Tambor* fuera = nullptr, const Parche* par = nullptr) {
  Tambor propio(FM, par ? *par : kultrun());
  Tambor& t = fuera ? *fuera : propio;
  std::vector<float> x(static_cast<size_t>(seg * FM), 0.0f);
  t.golpear(nota, a);
  for (size_t i = 0; i < x.size(); i += 128) t.procesar(x.data() + i, static_cast<int>(std::min<size_t>(128, x.size() - i)));
  return x;
}
static double hz(const std::vector<float>& x, double s0, double s1) {
  int cruces = 0;
  const size_t a = static_cast<size_t>(s0 * FM), b = static_cast<size_t>(s1 * FM);
  for (size_t i = a + 1; i < b; i++) if (x[i - 1] < 0 && x[i] >= 0) cruces++;
  return cruces / (s1 - s0);
}
static double rms(const std::vector<float>& x, double s0, double s1) {
  double e = 0;
  const size_t a = static_cast<size_t>(s0 * FM), b = static_cast<size_t>(s1 * FM);
  for (size_t i = a; i < b; i++) e += x[i] * x[i];
  return 20 * std::log10(std::sqrt(e / (b - a)) + 1e-12);
}
static double pico(const std::vector<float>& x, double s0, double s1) {
  double m = 0;
  for (size_t i = static_cast<size_t>(s0 * FM); i < static_cast<size_t>(s1 * FM); i++) m = std::max(m, static_cast<double>(std::fabs(x[i])));
  return m;
}

int main() {
  const Parche& p = kultrun();
  Ajustes a;
  auto x = tocar(p.raiz, a, 3.0);
  ver("el kultrun, en su nota, queda sonando en 117,7 Hz (cola, 0,8-1,6 s)", hz(x, 0.8, 1.6), 117.7, 1.5);
  ver("al principio manda el tono de arriba: los primeros ciclos van sobre 125 Hz", hz(x, 0.0, 0.06) > 125 ? 1 : 0, 1, 0);
  ver("parte fuerte: el pico esta en los primeros 12 ms", pico(x, 0, 0.012) >= pico(x, 0.012, 3.0) ? 1 : 0, 1, 0);
  ver("no parte con un escalon (primera muestra)", std::fabs(x[0]), 0, 1e-6);
  ver("la cola baja en curva pareja: de 0,5 a 1,5 s cae unos 20 dB", rms(x, 0.45, 0.55) - rms(x, 1.45, 1.55), 20, 3);
  Tambor t(FM);
  auto y = tocar(p.raiz, a, 12.0, &t);
  ver("se apaga sola y la voz se libera", t.cuantasVoces(), 0, 0);

  auto arriba = tocar(p.raiz + 12, a, 3.0);
  ver("una octava arriba, la cola suena al doble (Hz)", hz(arriba, 0.4, 0.8), 235.4, 3);
  ver("... y dura la mitad: a 0,75 s esta como la original a 1,5 s (dB)", rms(arriba, 0.70, 0.80) - rms(x, 1.45, 1.55), 0, 3);

  Ajustes largo = a;
  largo.largo = 2;
  auto l = tocar(p.raiz, largo, 3.0);
  ver("con largo 2 la cola cae la mitad de rapido (dB de 0,5 a 1,5 s)", rms(l, 0.45, 0.55) - rms(l, 1.45, 1.55), 10, 2);

  Ajustes sinRet = a;
  sinRet.retumbo = 0;
  auto s = tocar(p.raiz, sinRet, 1.0);
  // (lo que cambia entre uno y otro son solo los tonos del retumbo: todos van sobre 200 Hz)
  std::vector<float> dif(s.size());
  for (size_t i = 0; i < s.size(); i++) dif[i] = x[i] - s[i];
  ver("el retumbo suma solo tonos de arriba: lo que agrega va sobre 200 Hz", hz(dif, 0.05, 0.4) > 200 ? 1 : 0, 1, 0);
  ver("... y se oye: lo agregado esta a menos de 25 dB del total (0,1-0,4 s)", rms(x, 0.1, 0.4) - rms(dif, 0.1, 0.4) < 25 ? 1 : 0, 1, 0);

  // la caída de altura: todo el parche parte arriba y baja a su nota
  Ajustes sinCaida = a;
  sinCaida.caida = 0;
  auto sc = tocar(p.raiz, sinCaida, 1.0);
  std::vector<float> dc(sc.size());
  for (size_t i = 0; i < sc.size(); i++) dc[i] = x[i] - sc[i];
  ver("en el kultrun la caida es tenue: cambia el principio (dB bajo el total, 0-40 ms)", rms(x, 0, 0.04) - rms(dc, 0, 0.04) < 40 ? 1 : 0, 1, 0);
  ver("... y despues queda la misma nota y el mismo nivel (dB de diferencia, 0,5-1,0 s)", rms(x, 0.5, 1.0) - rms(sc, 0.5, 1.0), 0, 0.3);
  ver("... en 117,7 Hz", hz(sc, 0.5, 1.0), 117.7, 1.5);
  const Parche& b = bombo808();
  auto bo = tocar(b.raiz, a, 3.0, nullptr, &b);
  size_t medio = 0;  // la primera media vuelta: del arranque al primer cruce hacia abajo
  for (size_t i = 1; i < bo.size(); i++)
    if (bo[i - 1] > 0 && bo[i] <= 0) {
      medio = i;
      break;
    }
  ver("el bombo 808 parte arriba: la primera media vuelta va sobre 100 Hz", FM / (2.0 * medio) > 100 ? 1 : 0, 1, 0);
  ver("... y cae a su nota, Do 2 (Hz, 0,2-1,0 s)", hz(bo, 0.2, 1.0), 65.4, 1.5);
  Ajustes bs = a;
  bs.caida = 0;
  auto bq = tocar(b.raiz, bs, 0.3, nullptr, &b);
  ver("... y sin caida es un tono fijo desde el principio (Hz, 0-0,2 s)", hz(bq, 0.0, 0.2), 65.4, 5);
  ver("el bombo no satura (pico)", pico(bo, 0, 3.0) < 1 ? 1 : 0, 1, 0);

  // la intensidad (provisional): más suave es más bajo y con menos golpe
  Ajustes suave = a;
  suave.intensidad = 0.3;
  auto sv = tocar(p.raiz, suave, 1.0);
  ver("un golpe suave (0,3) suena unos 12,5 dB mas bajo en la cola (0,8-1,0 s)", rms(x, 0.8, 1.0) - rms(sv, 0.8, 1.0), 12.55, 0.3);
  ver("... y lleva menos golpe: los primeros 30 ms bajan mas que la cola (dB de mas)", (rms(x, 0, 0.03) - rms(sv, 0, 0.03)) - (rms(x, 0.8, 1.0) - rms(sv, 0.8, 1.0)) > 0.8 ? 1 : 0, 1, 0);
  Ajustes nada = a;
  nada.intensidad = 0;
  ver("sin intensidad no suena", pico(tocar(p.raiz, nada, 0.5), 0, 0.5), 0, 1e-9);

  Ajustes mitad = a;
  mitad.volumen = a.volumen * 0.5;
  auto m = tocar(p.raiz, mitad, 1.0);
  ver("el volumen solo cambia el nivel: la mitad son 6 dB menos", rms(x, 0, 1.0) - rms(m, 0, 1.0), 6.02, 0.05);

  // un golpe nuevo no corta al anterior: se suma
  Tambor dos(FM);
  std::vector<float> z(static_cast<size_t>(FM), 0.0f);
  dos.golpear(p.raiz, a);
  dos.procesar(z.data(), 22050);
  dos.golpear(p.raiz, a);
  dos.procesar(z.data() + 22050, 22050);
  ver("un golpe nuevo no corta al anterior: quedan las dos voces", dos.cuantasVoces(), 2, 0);
  double salto = 0;
  for (size_t i = 22040; i < 22050; i++) salto = std::max(salto, static_cast<double>(std::fabs(z[i] - z[i - 1])));
  ver("... y la cola del primero sigue hasta el segundo, sin corte (salto entre muestras)", salto < 0.01 ? 1 : 0, 1, 0);
  Tambor muchos(FM);
  std::vector<float> w(static_cast<size_t>(FM * 2), 0.0f);
  for (int k = 0; k < 20; k++) {
    muchos.golpear(p.raiz, a);
    muchos.procesar(w.data() + k * 2205, 2205);
  }
  muchos.procesar(w.data() + 20 * 2205, 2205);
  ver("con veinte golpes seguidos no se juntan mas de ocho voces", muchos.cuantasVoces() <= 8 ? 1 : 0, 1, 0);
  bool finito = true;
  for (float v : w) if (!std::isfinite(v) || std::fabs(v) > 8) finito = false;
  ver("... y nada se dispara", finito ? 1 : 0, 1, 0);

  std::printf("\n%s\n", fallas ? "HAY FALLAS" : "todo bien");
  return fallas ? 1 : 0;
}
