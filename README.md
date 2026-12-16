# Mütrongün

Tambor de parche calculado: un golpe hace sonar un banco de tonos fijos, medidos de un tambor de
verdad. No lleva audio grabado. El primero es el kultrun.

El nombre viene de *mütrongün*, «dar golpes a algo con un palo o un arma gruesa». El repositorio se
llama `Mvtrongvn`; en todo lo demás, **Mütrongün**.

Estado: **0.3.2, núcleo en C++ y una herramienta de consola**. Todavía no hay plugin.

## Qué hay

- `nucleo/mvtrongvn.hpp` — el tambor: golpear una nota y pedir audio. C++17, un solo encabezado,
  sin dependencias.
- `nucleo/parches.hpp` — los parches de adentro: el kultrun viejo (`kultrun_viejo`, medido de la primera grabación) y los bombos tipo 808 y 909 (de receta); y cómo se lee y escribe un `.parche`.
- `herramientas/tocar.cpp` — toca golpes y los deja en un `.wav`.
- `herramientas/medir.cpp` — mide un golpe grabado y deja su parche en un archivo `.parche`.
- `parches/` — las congas, de la más grande a la más chica, los bongos, el kultrun medido (ver abajo) y el kultrun físico (`kultrun_fisico*`, calculado en `laboratorio/fisico/`, con y sin lana).
- `laboratorio/fisico/` — el modelo físico del kultrun (Python), con su `LEEME.md`.
- `pruebas/prueba.cpp` — las pruebas del núcleo.
- `DISENO.md` — por qué es así, qué se midió y qué falta.

## Usarlo

    make            # arma bin/tocar
    make prueba     # corre las pruebas

    ./bin/tocar kultrun.wav                         # un golpe del kultrun de JP, en su nota
    ./bin/tocar ritmo.wav 48@0 48:60@0.5 45:120@1 --dur 4
    ./bin/tocar bombo.wav --parche bombo808
    ./bin/tocar conga.wav --parche conga_3_2         # un parche de parches/ por su nombre
    ./bin/tocar flojo.wav --tension -0.5             # el kultrun más flojo
    ./bin/tocar enfria.wav 48@0 48:100:1:-1:1:-0.3@1.2 48:100:1:-1:1:-0.6@2.4 --dur 5

Cada golpe es `nota[:velocidad[:largo[:retumbo[:caida[:tension]]]]]@segundo`. La nota es MIDI (el kultrun de JP
suena en la 48); velocidad de 0 a 127 como en MIDI, 100 es el golpe como se midió y 127 lo más fuerte; largo 1 es la cola medida; retumbo en dB; caída 1 es la del parche, 0 es sin caída;
tensión de -1 (aflojado) a 1 (muy estirado), 0 es como se midió (`--tension` la pone para todos). En el
kultrun las dos puntas también están medidas (`kultrun_aflojado` y `kultrun_estirado`) y la tensión
pasa de un parche al otro; en los demás tambores se estima.

## El WAM (Pizarrita)

`wam/` es el mismo tambor en JavaScript, como plugin WAM 2.0 para la caja de ritmos de Pizarrita.
Las cuentas son las mismas que las del C++ y `wam/prueba.mjs` lo comprueba golpe a golpe: si se
cambia uno, se cambia el otro.

    bash wam/armar.sh                    # arma dist/mutrongun/ (corre antes la prueba)
    bash wam/armar.sh /ruta/sitio/wam    # y lo copia al sitio

Usa lo común de los plugins propios de Pizarrita (`rapiman/wam`, en wedwed `/srv/wam`; otra copia
con `WAM=/ruta`). Dos modos: **batería** (desde la nota 36: bombo 808, bombo 909, kultrun de 50,
45, 40 y 35 cm, kultrun viejo, supertumba, tumba, tumba larga 1, conga 3-2, quinto, requinto,
ricardo y los tres bongos, cada uno en su nota) y **cromático** (el tambor elegido; la nota lo
agranda o lo achica). La velocidad viene del MIDI (100 = el golpe perfecto).

La carátula va en carpetas: **Fácil** (modo, tambor, tensión, largo, caída de altura, retumbo,
volumen), **Tamaño y caída**, **Golpe**, **Cuerpo**, **Fuerza**, **Roce** (los finos, cada uno con lo
que hace) y **Tonos**, el editor: cada tono del tambor se arrastra en el gráfico y se le cambia la
caída; los cambios quedan en el estado del plugin. Los finos también se prueban con `tocar`:

    ./bin/tocar t.wav 48@0 --fino tamano=1.2,brillo=-3,corte=1.3

## Las congas

De la más grande a la más chica. «Medido» es con `medir` desde una grabación; «calculado» es el
medido más cercano pasado a otro diámetro con la misma tensión.

| Parche | Nombre y otros nombres | Diámetro típico | Nota | De dónde |
|---|---|---|---|---|
| `supertumba` | supertumba, rebajador, re-tumbadora | hasta 14" | 167 Hz | calculado de la tumba |
| `tumba` | tumba, salidor, hembra | 12–12,5" | 187 Hz | medido |
| `tumba_larga_1` | tumba larga 1 | — | 186 Hz | medido de un sonido propio de JP, armado para que pareciera tumba (`--sin-ruido --agudos 20`) |
| `conga_3_2` | conga, tres dos, tres golpes, segundo, macho | 11,5–12" | 205 Hz | medido (`--golpe-rapido --sin-ruido --agudos 20`) |
| `quinto` | quinto | ~11" | 255 Hz | medido (`--min 80 --golpe-rapido --sin-ruido --agudos 20`) |
| `requinto` | requinto, super quinto | menos de 10" | 288 Hz | calculado del quinto |
| `ricardo` | ricardo (se toca colgado del hombro) | ~9" | 312 Hz | calculado del quinto |

## Los bongos

Medidos con `medir --sin-ruido` de muestras (sin roce: con él, el golpe sonaba áspero). En un
juego de bongó, el macho es el chico y agudo (de 6,5" a 7,25") y la hembra el grande y grave (de 7,5"
a 9"). Estos están a un semitono, así que no se sabe si son los dos tambores o uno con varios golpes.

| Parche | Tono grave | De dónde |
|---|---|---|
| `bongo_1` | 345 Hz | medido (Bongo_001; el 002 es igual) |
| `bongo_2` | 367 Hz | medido (Bongo_005) |
| `bongo_3` | (resuena en 620–710 Hz) | medido (Bongo_003); calza poco |

## El kultrun

`kultrun` es el kultrun de JP en la afinación buscada (135 → 127 Hz), medido con
`medir --sin-ruido --agudos 20 --max 12000`. Cuero de 40 cm, 17 cm de alto. Sus otras dos
afinaciones (aflojado y muy estirado) están anotadas en `DISENO.md`. El kultrun de adentro del
núcleo (`--parche kultrun_viejo`, 117,7 Hz) es otro, medido de la primera grabación: un kultrun
que tenía JP, de unos 46 cm, algo más tenso que la afinación buscada; `kultrun_medido`
es ese mismo medido con `medir`. `tocar` sin `--parche`, o con `--parche kultrun`, toca el de JP.

Calculados de ese, con la misma tensión y la misma forma (la nota baja en proporción al diámetro):

| Parche | Diámetro | Nota principal |
|---|---|---|
| `kultrun_35` | 35 cm | 148 Hz |
| `kultrun` | 40 cm | 129,5 Hz (medido) |
| `kultrun_45` | 45 cm | 115 Hz |
| `kultrun_50` | 50 cm | 104 Hz |

## Medir un instrumento nuevo

    ./bin/medir golpe.wav                       # deja golpe.parche al lado
    ./bin/medir golpe.wav --nombre "Golpe" --min 80
    ./bin/tocar prueba.wav --parche golpe.parche

`medir` no necesita nada más: lee el `.wav`, busca los tonos, mide cuánto cae cada uno, la caída de
altura, el golpe y el roce, y al final toca el parche con el mismo núcleo y dice cuánto se parece a
la grabación (más negativo es más parecido; −20 dB ya es muy parecido).

Qué grabar: **un golpe suelto** que se apague entero, sin efectos ni compresión, sin que sature, y
sin otro sonido encima. Mejor varios golpes en archivos separados (suave, medio, fuerte; al centro y
al borde), para elegir y, más adelante, medir cómo cambia con la fuerza.

Opciones: `--tonos` (del cuerpo, 12), `--golpe` (tonos del golpe, 40), `--seg` (cuánto se mide, 2),
`--min` y `--max` (Hz; `--min 80` deja fuera un zumbido de la red eléctrica), `--sin-ruido`,
`--corte` y `--retumbo`.

## Licencia

AGPL-3.0-or-later (ver `LICENSE`). Privado mientras madura.
