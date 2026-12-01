// Escribe los parches de adentro del núcleo (kultrun_viejo, bombo808, bombo909) como archivos
// `.parche` en una carpeta, para el WAM (`wam/hacer_parches.mjs`).
//
//   exportar carpeta/
#include <cstdio>
#include <string>
#include "../nucleo/parches.hpp"
using namespace mvtrongvn;

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr, "uso: exportar carpeta/\n");
    return 2;
  }
  const std::string d = std::string(argv[1]) + "/";
  const char* nombres[] = {"kultrun_viejo", "bombo808", "bombo909"};
  for (const char* n : nombres) {
    if (!escribirParche(*parchePorNombre(n), d + n + ".parche", "de adentro del núcleo")) {
      std::fprintf(stderr, "no se pudo escribir %s%s.parche\n", d.c_str(), n);
      return 1;
    }
  }
  return 0;
}
