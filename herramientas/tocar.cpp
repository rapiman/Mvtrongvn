// Toca golpes y los deja en un .wav (mono, 16 bits, 44,1 kHz).
//
//   tocar salida.wav [nota[:velocidad[:largo[:retumbo[:caida[:tension]]]]]@segundo ...]
//         [--parche nombre|archivo.parche] [--tension T] [--fino clave=valor,...] [--normalizar] [--dur S]
//
// La velocidad va de 0 a 127, como en MIDI: 100 es el golpe como se midió, 127 lo más fuerte.
// La tensión va de -1 (aflojado) a 1 (muy estirado); 0 es como se midió. --tension la pone para
// todos los golpes; en un golpe, el sexto campo la cambia solo para ese. Si están
// parches/<nombre>_aflojado.parche y parches/<nombre>_estirado.parche, la tensión pasa de un parche
// medido a otro; si no, se estima.
//
// Sin golpes: uno solo, en la nota propia del parche. Ejemplos:
//   tocar kultrun.wav
//   tocar bombo.wav --parche bombo808
//   tocar ritmo.wav 48@0 48:60@0.5 48@1 45:120@1.25 --dur 4
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "../nucleo/mvtrongvn.hpp"

using namespace mvtrongvn;

struct Golpe {
  double cuando, nota;
  Ajustes a;
};

// --fino tamano=1.2,brillo=-3,...: los ajustes finos (los mismos nombres que en `Ajustes`)
static bool ponerFinos(Ajustes& a, const std::string& texto) {
  struct { const char* nombre; double* campo; } finos[] = {
      {"tamano", &a.tamano},       {"caidaTiempo", &a.caidaTiempo}, {"golpeDb", &a.golpeDb},
      {"golpeCaida", &a.golpeCaida}, {"subida", &a.subida},         {"corte", &a.corte},
      {"brillo", &a.brillo},       {"inclinacion", &a.inclinacion}, {"sensibilidad", &a.sensibilidad},
      {"saturar", &a.saturar},     {"roceDb", &a.roceDb},           {"roceCaida", &a.roceCaida},
      {"roceBanda", &a.roceBanda}, {"lana", &a.lana}, {"lugar", &a.lugar},
      {"diametro", &a.diametro},   {"alto", &a.alto},               {"fondo", &a.fondo},
      {"grosor", &a.grosor},       {"madera", &a.madera},           {"volumen", &a.volumen}};
  size_t ini = 0;
  while (ini < texto.size()) {
    size_t fin = texto.find(',', ini);
    if (fin == std::string::npos) fin = texto.size();
    const std::string par = texto.substr(ini, fin - ini);
    const size_t igual = par.find('=');
    bool hallado = false;
    if (igual != std::string::npos)
      for (auto& f : finos)
        if (par.substr(0, igual) == f.nombre) { *f.campo = std::atof(par.c_str() + igual + 1); hallado = true; }
    if (!hallado) { std::fprintf(stderr, "--fino: no entiendo «%s»\n", par.c_str()); return false; }
    ini = fin + 1;
  }
  return true;
}

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr, "uso: tocar salida.wav [nota[:velocidad[:largo[:retumbo[:caida[:tension]]]]]@segundo ...] [--parche nombre|archivo.parche] [--tension T] [--fino clave=valor,...] [--normalizar] [--dur S]\n");
    return 2;
  }
  const double fm = 44100.0;
  // un parche: uno de adentro (kultrun_viejo, bombo808, bombo909), uno de la carpeta parches/ por
  // su nombre (kultrun, tumba, bongo_1...) o un archivo. Sin --parche, el kultrun de JP.
  Parche deArchivo;
  std::string error;
  auto buscar = [&](const std::string& n) -> const Parche* {
    if (const Parche* q = parchePorNombre(n.c_str())) return q;
    std::string e1;
    if (leerParche("parches/" + n + ".parche", deArchivo, e1)) return &deArchivo;
    if (leerParche(n, deArchivo, error)) return &deArchivo;
    return nullptr;
  };
  const Parche* elegido = nullptr;
  bool dijoParche = false;
  std::string nombre = "kultrun";
  for (int i = 2; i + 1 < argc; i++)
    if (std::string(argv[i]) == "--parche") {
      dijoParche = true;
      nombre = argv[i + 1];
      elegido = buscar(argv[i + 1]);
      if (!elegido) {
        std::fprintf(stderr, "«%s» no es un parche de adentro (kultrun_viejo, bombo808, bombo909), ni uno de parches/, ni un archivo que se pueda leer: %s\n", argv[i + 1], error.c_str());
        return 2;
      }
    }
  if (!dijoParche) {
    elegido = buscar("kultrun");
    if (!elegido) elegido = &kultrun();
  }
  const Parche& p = *elegido;
  Ajustes base;
  for (int i = 2; i + 1 < argc; i++) {
    if (std::string(argv[i]) == "--tension") base.tension = std::atof(argv[i + 1]);
    if (std::string(argv[i]) == "--fino" && !ponerFinos(base, argv[i + 1])) return 1;
  }
  std::vector<Golpe> golpes;
  bool normalizar = false;
  double dur = 0;
  for (int i = 2; i < argc; i++) {
    std::string s = argv[i];
    if (s == "--normalizar") { normalizar = true; continue; }
    if (s == "--dur" && i + 1 < argc) { dur = std::atof(argv[++i]); continue; }
    if ((s == "--parche" || s == "--tension" || s == "--fino") && i + 1 < argc) { i++; continue; }
    Golpe g{0, p.raiz, base};
    const size_t arroba = s.find('@');
    if (arroba != std::string::npos) { g.cuando = std::atof(s.c_str() + arroba + 1); s = s.substr(0, arroba); }
    double velocidad = -1;
    double* campos[6] = {&g.nota, &velocidad, &g.a.largo, &g.a.retumbo, &g.a.caida, &g.a.tension};
    size_t ini = 0;
    for (int k = 0; k < 6 && ini <= s.size(); k++) {
      const size_t fin = s.find(':', ini);
      const std::string parte = s.substr(ini, fin == std::string::npos ? std::string::npos : fin - ini);
      if (!parte.empty()) *campos[k] = std::atof(parte.c_str());
      if (fin == std::string::npos) break;
      ini = fin + 1;
    }
    if (velocidad >= 0) g.a.intensidad = velocidad / 127.0;
    golpes.push_back(g);
  }
  if (golpes.empty()) golpes.push_back(Golpe{0, p.raiz, base});
  double ultimo = 0;
  for (const auto& g : golpes) if (g.cuando > ultimo) ultimo = g.cuando;
  if (dur <= 0) dur = ultimo + 2.5;
  const int total = static_cast<int>(dur * fm);
  std::vector<float> x(total, 0.0f);
  Tambor t(fm, p);
  // sus otras afinaciones medidas, si están: parches/<nombre>_aflojado.parche y _estirado.parche
  Parche flojo, estirado;
  std::string e2;
  const bool hayFlojo = leerParche("parches/" + nombre + "_aflojado.parche", flojo, e2);
  const bool hayEstirado = leerParche("parches/" + nombre + "_estirado.parche", estirado, e2);
  t.ponerTensiones(hayFlojo ? &flojo : nullptr, hayEstirado ? &estirado : nullptr);
  // y la vara pelada, si el tambor la tiene: parches/<nombre>_sin_lana.parche (con sus afinaciones)
  Parche pelado, peladoFlojo, peladoEstirado;
  if (leerParche("parches/" + nombre + "_sin_lana.parche", pelado, e2)) {
    const bool f = leerParche("parches/" + nombre + "_sin_lana_aflojado.parche", peladoFlojo, e2);
    const bool e = leerParche("parches/" + nombre + "_sin_lana_estirado.parche", peladoEstirado, e2);
    t.ponerPelado(&pelado, f ? &peladoFlojo : nullptr, e ? &peladoEstirado : nullptr);
  }
  const int BLOQUE = 128;
  for (int i = 0; i < total; i += BLOQUE) {
    for (const auto& g : golpes) {
      const int en = static_cast<int>(g.cuando * fm);
      if (en >= i && en < i + BLOQUE) t.golpear(g.nota, g.a);
    }
    t.procesar(x.data() + i, std::min(BLOQUE, total - i));
  }
  float pico = 0;
  for (float v : x) if (std::fabs(v) > pico) pico = std::fabs(v);
  const float gan = normalizar && pico > 0 ? 0.9f / pico : 1.0f;
  FILE* f = std::fopen(argv[1], "wb");
  if (!f) { std::perror(argv[1]); return 1; }
  auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
  auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
  std::fwrite("RIFF", 1, 4, f); u32(36 + total * 2); std::fwrite("WAVEfmt ", 1, 8, f);
  u32(16); u16(1); u16(1); u32(44100); u32(44100 * 2); u16(2); u16(16);
  std::fwrite("data", 1, 4, f); u32(total * 2);
  for (float v : x) {
    float y = v * gan;
    if (y > 1) y = 1;
    if (y < -1) y = -1;
    const int16_t m = static_cast<int16_t>(std::lrint(y * 32767));
    std::fwrite(&m, 2, 1, f);
  }
  std::fclose(f);
  std::printf("%s: %.2f s, %zu golpe(s), pico %.3f%s\n", argv[1], dur, golpes.size(), pico, pico > 1 ? " (SATURA: usar --normalizar)" : "");
  return 0;
}
