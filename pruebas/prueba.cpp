// Pruebas del núcleo. `make prueba`. Cada línea dice «bien» o «FALLA»; al final, el resumen.
#include <cmath>
#include <cstdio>
#include <vector>
#include "../herramientas/medicion.hpp"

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

  // la intensidad (medida en 0.4.1; la velocidad 100 es el golpe medido): más suave es más bajo y con menos golpe
  Ajustes suave = a;
  suave.intensidad = 25.0 / 127;  // velocidad 25: como el golpe 0,1 de la toma
  auto sv = tocar(p.raiz, suave, 1.0);
  ver("un golpe suave (velocidad 25) suena unos 21,7 dB mas bajo en la cola (0,8-1,0 s)", rms(x, 0.8, 1.0) - rms(sv, 0.8, 1.0), 21.67, 0.3);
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

  // el retumbo por defecto es el del parche (el kultrun trae 9)
  Ajustes nueve = a;
  nueve.retumbo = 9;
  auto r9 = tocar(p.raiz, nueve, 0.5);
  double dif9 = 0;
  for (size_t i = 0; i < r9.size(); i++) dif9 = std::max(dif9, static_cast<double>(std::fabs(r9[i] - x[i])));
  ver("sin decir el retumbo, el kultrun usa sus 9 dB", dif9, 0, 1e-6);

  // un parche escrito en un archivo y leído de vuelta suena igual
  const char* ruta = "/tmp/mvtrongvn_prueba.parche";
  ver("el kultrun se escribe en un archivo", escribirParche(p, ruta) ? 1 : 0, 1, 0);
  Parche leido;
  std::string error;
  ver("... y se lee de vuelta", leerParche(ruta, leido, error) ? 1 : 0, 1, 0);
  ver("... con sus 52 tonos", static_cast<double>(leido.cuerpo.size() + leido.golpe.size()), 52, 0);
  auto rl = tocar(p.raiz, a, 1.0, nullptr, &leido);
  ver("... y suena igual (diferencia bajo -60 dB)", medicion::calce(std::vector<double>(rl.begin(), rl.end()), std::vector<double>(x.begin(), x.begin() + rl.size()), rl.size()) < -60 ? 1 : 0, 1, 0);

  // el roce: un ruido corto que también se apaga y libera la voz
  Parche roce{"roce", 200, 60, 99, 0, 10, {{1, 3000, 1e-9, 0}}, {}, 0, {0.5, 600, 500, 4000}, 0};
  Tambor tr(FM, roce);
  auto rr = tocar(60, a, 0.5, &tr, &roce);
  ver("el roce suena al principio", pico(rr, 0, 0.01) > 0.01 ? 1 : 0, 1, 0);
  ver("... y a los 300 ms ya no (cae 600 dB/s)", pico(rr, 0.3, 0.5) < pico(rr, 0, 0.01) * 0.01 ? 1 : 0, 1, 0);
  ver("... y la voz se libera", tr.cuantasVoces(), 0, 0);

  // saturar: aunque los tonos se pasen de 1, no sale de 1 (antes del volumen)
  Parche fuerte{"fuerte", 100, 60, 99, 0, 10, {{1, 30, 5.0, 0}}, {}, 0, {0, 1000, 200, 2000}, 12};
  Ajustes uno = a;
  uno.volumen = 1;
  auto rf = tocar(60, uno, 0.3, nullptr, &fuerte);
  ver("saturado, un tono de nivel 5 no pasa de 1", pico(rf, 0, 0.3) <= 1.001 ? 1 : 0, 1, 0);

  // el bombo 909: cae dos octavas y se apaga en menos de medio segundo
  const Parche& b9 = bombo909();
  Tambor t9(FM, b9);
  auto n9 = tocar(b9.raiz, a, 1.5, &t9, &b9);
  size_t med9 = 0;
  for (size_t i = 1; i < n9.size(); i++)
    if (n9[i - 1] > 0 && n9[i] <= 0) {
      med9 = i;
      break;
    }
  ver("el bombo 909 parte arriba: la primera media vuelta va sobre 110 Hz", FM / (2.0 * med9) > 110 ? 1 : 0, 1, 0);
  ver("... y cae a su nota, 55 Hz (0,1-0,3 s)", hz(n9, 0.1, 0.3), 55, 2.5);
  ver("... y a los 0,6 s ya se apagó (60 dB bajo el principio)", rms(n9, 0, 0.02) - rms(n9, 0.6, 0.7) > 60 ? 1 : 0, 1, 0);
  ver("... y no satura", pico(n9, 0, 1.5) < 1 ? 1 : 0, 1, 0);

  // medir: de un golpe hecho con un parche conocido, la medición tiene que devolver ese parche
  Parche conocido{"conocido", 150, 50, 99, 3, 15, {{1.0, 20, 0.5, 0.3}, {1.5, 60, 0.3, -1.0}, {2.3, 120, 0.2, 2.0}}, {}, 0, {0, 1000, 200, 2000}, 0};
  medicion::Audio au;
  au.fm = FM;
  au.x = medicion::tocarParche(conocido, FM, static_cast<size_t>(1.5 * FM), false);
  Parche medido;
  medicion::Informe inf;
  medicion::Opciones op;
  op.ruido = false;
  ver("medir funciona con un golpe hecho a mano", medicion::medir(au, op, medido, inf, error) ? 1 : 0, 1, 0);
  ver("... encuentra la nota base (Hz)", medido.base, 150, 0.5);
  ver("... encuentra los tres tonos (cuántos)", static_cast<double>(medido.cuerpo.size()), 3, 0);
  if (medido.cuerpo.size() == 3) {
    ver("... con sus razones (1,5)", medido.cuerpo[1].razon, 1.5, 0.01);
    ver("... (2,3)", medido.cuerpo[2].razon, 2.3, 0.01);
    ver("... y sus caidas (20 dB/s)", medido.cuerpo[0].caida, 20, 4);
    ver("... (120 dB/s)", medido.cuerpo[2].caida, 120, 24);
  }
  ver("... encuentra la caida de altura (3 semitonos)", medido.caidaSt, 3, 1);
  ver("... y tocado se parece al original (dB en 80 ms)", inf.calce80 < -20 ? 1 : 0, 1, 0);

  std::printf("\n%s\n", fallas ? "HAY FALLAS" : "todo bien");
  return fallas ? 1 : 0;
}
