# Mütrongün

Tambor de parche calculado: un golpe hace sonar un banco de tonos fijos, medidos de un tambor de
verdad. No lleva audio grabado. El primero es el kultrun.

El nombre viene de *mütrongün*, «dar golpes a algo con un palo o un arma gruesa». El repositorio se
llama `Mvtrongvn`; en todo lo demás, **Mütrongün**.

Estado: **0.2.0, núcleo en C++ y una herramienta de consola**. Todavía no hay plugin.

## Qué hay

- `nucleo/mvtrongvn.hpp` — el tambor: golpear una nota y pedir audio. C++17, un solo encabezado,
  sin dependencias.
- `nucleo/parches.hpp` — los parches: el kultrun (medido) y un bombo tipo 808 (de receta).
- `herramientas/tocar.cpp` — toca golpes y los deja en un `.wav`.
- `pruebas/prueba.cpp` — las pruebas del núcleo.
- `DISENO.md` — por qué es así, qué se midió y qué falta.

## Usarlo

    make            # arma bin/tocar
    make prueba     # corre las pruebas

    ./bin/tocar kultrun.wav                         # un golpe, como se grabó
    ./bin/tocar ritmo.wav 46@0 46:0.4@0.5 43@1 --dur 4
    ./bin/tocar bombo.wav --parche bombo808

Cada golpe es `nota[:intensidad[:largo[:retumbo[:caida]]]]@segundo`. La nota es MIDI (el kultrun medido
suena en la 46); intensidad de 0 a 1; largo 1 es la cola medida; retumbo en dB; caída 1 es la del parche, 0 es sin caída.

## Licencia

AGPL-3.0-or-later (ver `LICENSE`). Privado mientras madura.
