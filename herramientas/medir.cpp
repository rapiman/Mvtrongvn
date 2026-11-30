// Mide un golpe grabado y deja su parche en un archivo de texto, listo para `tocar`.
//
//   medir golpe.wav [salida.parche] [--nombre "Cencerro"] [--tonos 12] [--golpe 40]
//         [--seg 2] [--min 30] [--max 6000] [--sin-ruido] [--golpe-rapido] [--agudos 20] [--corte 1.7] [--retumbo 9]
//
// Qué grabar: un golpe suelto que se apague entero antes de cortar, sin efectos ni compresión,
// sin que sature. Se mide desde el golpe hasta `--seg` segundos.
// Si no se dice la salida, queda junto al .wav con el mismo nombre y `.parche`.
#include <cstdio>
#include <cstdlib>
#include <string>
#include "medicion.hpp"

using namespace mvtrongvn;

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr,
                 "uso: medir golpe.wav [salida.parche] [--nombre N] [--tonos 12] [--golpe 40] [--seg 2] [--min 30] [--max 6000]\n"
                 "             [--sin-ruido] [--golpe-rapido] [--agudos 20] [--corte 1.7] [--retumbo 9]\n");
    return 2;
  }
  const std::string entrada = argv[1];
  std::string salida, nombre;
  medicion::Opciones o;
  for (int i = 2; i < argc; i++) {
    const std::string s = argv[i];
    auto valor = [&]() { return i + 1 < argc ? std::atof(argv[++i]) : 0.0; };
    if (s == "--nombre" && i + 1 < argc) nombre = argv[++i];
    else if (s == "--tonos") o.tonos = static_cast<int>(valor());
    else if (s == "--golpe") o.golpe = static_cast<int>(valor());
    else if (s == "--seg") o.seg = valor();
    else if (s == "--min") o.minHz = valor();
    else if (s == "--max") o.maxHz = valor();
    else if (s == "--sin-ruido") o.ruido = false;
    else if (s == "--golpe-rapido") o.golpeRapido = true;
    else if (s == "--agudos") o.agudos = static_cast<int>(valor());
    else if (s == "--corte") o.corte = valor();
    else if (s == "--retumbo") o.retumbo = valor();
    else if (!s.empty() && s[0] != '-' && salida.empty()) salida = s;
    else {
      std::fprintf(stderr, "no se entiende «%s»\n", s.c_str());
      return 2;
    }
  }
  const size_t barra = entrada.find_last_of("/\\");
  std::string tronco = entrada.substr(barra == std::string::npos ? 0 : barra + 1);
  if (tronco.size() > 4 && (tronco.substr(tronco.size() - 4) == ".wav" || tronco.substr(tronco.size() - 4) == ".WAV")) tronco.resize(tronco.size() - 4);
  if (salida.empty()) salida = entrada.substr(0, entrada.size() - (entrada.size() >= 4 ? 4 : 0)) + ".parche";
  if (nombre.empty()) nombre = tronco;

  medicion::Audio a;
  std::string error;
  if (!medicion::leerWav(entrada, a, error)) {
    std::fprintf(stderr, "%s\n", error.c_str());
    return 1;
  }
  Parche p;
  medicion::Informe inf;
  if (!medicion::medir(a, o, p, inf, error)) {
    std::fprintf(stderr, "%s\n", error.c_str());
    return 1;
  }
  p.nombre = nombre;
  if (!escribirParche(p, salida, "medido con `medir` de " + tronco + ".wav")) {
    std::fprintf(stderr, "no se pudo escribir %s\n", salida.c_str());
    return 1;
  }
  std::printf("%s (%.2f s medidos, %.0f Hz)\n", nombre.c_str(), inf.duracion, a.fm);
  std::printf("  nota base: %.1f Hz (nota MIDI %.0f)\n", p.base, p.raiz);
  std::printf("  cuerpo: %zu tonos; razones:", p.cuerpo.size());
  for (const auto& t : p.cuerpo) std::printf(" %.3f", t.razon);
  std::printf("\n  caída de altura: %.3g semitonos en %.0f ms (mejora %.1f dB)\n", p.caidaSt, p.caidaMs, inf.caidaMejora);
  std::printf("  golpe: %zu tonos\n", p.golpe.size());
  if (o.ruido) std::printf("  roce: nivel %.4f, cae %.0f dB/s, entre %.0f y %.0f Hz\n", p.ruido.nivel, p.ruido.caida, p.ruido.bajo, p.ruido.alto);
  std::printf("  lo que queda sin explicar en los primeros 80 ms: %.1f dB con el cuerpo, %.1f dB con el golpe\n", inf.cuerpo80, inf.golpe80);
  std::printf("  el parche tocado contra la grabación (sin el roce): %.1f dB en 80 ms, %.1f dB en 500 ms\n", inf.calce80, inf.calce500);
  std::printf("  (más negativo es más parecido; −20 dB ya es muy parecido)\n");
  std::printf("-> %s\n", salida.c_str());
  return 0;
}
