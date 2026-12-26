CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
NUCLEO = nucleo/mvtrongvn.hpp nucleo/parches.hpp nucleo/cuenco.hpp nucleo/cuenco_datos.hpp

all: bin/tocar bin/medir bin/exportar

bin/tocar: herramientas/tocar.cpp $(NUCLEO)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ herramientas/tocar.cpp

bin/medir: herramientas/medir.cpp herramientas/medicion.hpp $(NUCLEO)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ herramientas/medir.cpp

bin/exportar: herramientas/exportar.cpp $(NUCLEO)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ herramientas/exportar.cpp

bin/prueba: pruebas/prueba.cpp herramientas/medicion.hpp $(NUCLEO)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ pruebas/prueba.cpp

prueba: bin/prueba
	./bin/prueba

clean:
	rm -rf bin

.PHONY: all prueba clean
