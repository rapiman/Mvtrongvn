# Mütrongün — diseño

## De dónde salió (2026-11-29)

Partió en el sampler WAM (`rapiman/wam`). JP preguntó si se podía hacer un bombo como los de la
808 o la 909 sin audio, y después subió cuatro golpes propios para analizar (sesto, quinto, una
conga larga y un kultrun). Con los osciladores del sampler se acertó al tono, pero no al golpe; del
kultrun dijo: «la nota no viaja ni termina bien y tampoco tiene golpe», y después, «lo que me falta
es que retumbe».

La idea que resultó fue un **resonador de parche**: un golpe que excita un banco de tonos fijos. A
JP le gustó («me suena muy bien») y pensó en timbales y en decir las medidas del tambor (cm,
abierto o cerrado, uno o dos parches). Eso ya no es una fuente más del sampler sino un instrumento,
la misma historia del soplo, que entró al sampler, creció y hubo que sacarlo a `rapiman/Neyen`.
JP: «lo importante es sacar todo del wam sampler y dejar todo el proyecto en Mvtrongvn».

## Decisiones de JP

- Proyecto propio, en este repositorio. Privado por ahora, AGPL; «cuando esté maduro lo soltamos».
- El repositorio se llama `Mvtrongvn`; en todos los otros lados, **Mütrongün**.
- Primero C++, y desde ahí se generan audios para escuchar. Quiere poder probarlo en FL Studio
  (un VST), más adelante.
- Se parte por **lo medido** (el kultrun de la grabación). Las medidas del tambor vienen en un
  segundo paso; los parches medidos y los calculados desde medidas conviven.
- **Volumen e intensidad separados**: la intensidad mueve el golpe; el volumen, solo el nivel.
- **El golpe se calcula**, no se usa un pedazo de la grabación («sé que muchos lo solucionan así»).
- **La grabación no va en el repositorio**: solo las tablas medidas.

## Lo que se midió del kultrun

Un solo golpe, 2 s, mono, 44,1 kHz (`MP_kultrumsolitario2`).

- **Ningún tono se mueve.** Lo que se oye como «la nota viaja» es un relevo: al principio manda
  el tono de 136 Hz, que se apaga rápido (170 dB/s), y queda el de 117,7 Hz (20 dB/s). Mientras
  conviven se baten, unos 250 ms.
- **La cola baja en curva pareja**, unos 20 dB por segundo, hasta el final.
- **El retumbo no son graves**: bajo 100 Hz casi no hay nada. Es un grupo de tonos del parche
  entre 200 y 470 Hz (210, 232, 255, 288, 300, 317, 365, 467) que siguen sonando cerca de un
  segundo. A JP le gustó con esos tonos 9 dB sobre lo medido: por eso `retumbo` parte en 9.
- **El golpe está en los primeros 60 ms.** Parte a todo volumen desde la primera muestra y aguanta
  unos 12 ms. Se rehace con unos 30 a 40 tonos más; lo que queda (cerca del 6 % de la energía del
  golpe) se comporta como ruido del contacto y por ahora no se pone. JP comparó el golpe sacado de
  la grabación con el todo calculado: «no me molesta, suena bien de hecho».

Cómo se midió: altura y caída de los doce tonos del cuerpo, del espectro por tramos; nivel y fase,
por mínimos cuadrados sobre los primeros 500 ms. Los cuarenta del golpe, con un ajuste voraz sobre
lo que quedaba en los primeros 250 ms (se busca el pico, se prueba una rejilla de caídas de 60 a
3000 dB/s, se resta y se repite). Varios de esos cuarenta caen casi encima de un tono del cuerpo:
no son tonos nuevos del parche sino correcciones (un tono que en verdad no cae parejo). Es una
tabla que suena bien, no una descripción limpia del tambor.

## Cómo está hecho (0.1.0)

- Un **parche** es una tabla de tonos: razón de altura respecto de la nota, caída, nivel y fase.
  Tiene dos grupos: el cuerpo y el golpe.
- Cada tono se calcula **girando un punto**: en cada muestra se multiplica por un número de largo
  menor que 1 (la caída) y un ángulo (la altura). Exacto y barato.
- **La nota** achica o agranda el tambor entero: sube la altura de todos los tonos y, en la misma
  proporción, la rapidez con que se apagan (una octava arriba dura la mitad).
- **Largo** estira solo las colas del cuerpo. **Retumbo** suma dB a los tonos del cuerpo sobre la
  razón 1,7. **Volumen** es solo nivel.
- **Intensidad** (medida en 0.4.1): como la velocidad MIDI, de 0 a 127 (en el núcleo, velocidad /
  127). **100 es como se midió el parche** (JP: «que 100 sea el perfect»): el golpe perfecto baja
  1 semitono, como el cuarto golpe de la toma de fuerzas; de 100 a 127 caben los golpes 4 a 10.
  Ver «La intensidad medida», más abajo.
- **La caída de altura** (0.2.0). JP: «me interesa más que el 808 tenga esa caída y que el kultrun
  la maneje de la misma manera aunque sea tenue». El golpe estira el cuero: todo el parche parte
  más agudo y baja a su nota. Es de todo el tambor a la vez (todos los tonos suben en la misma
  proporción), baja en curva (constante de tiempo `caidaMs`; a las tres constantes ya casi llegó)
  y crece con la intensidad (provisional). Cada parche trae la suya (`caidaSt`, `caidaMs`) y el
  ajuste `caida` la multiplica. Por dentro, cada 16 muestras se corrige el giro de cada tono
  mientras dura la caída.
  - **Kultrun**: se probaron caídas de 0 a 6 semitonos contra la grabación. La que mejor calza es
    un cuarto de semitono en 20 ms, y mejora el ajuste apenas 0,3 dB; con 1 semitono o más
    empeora. En ese golpe el cuero casi no se estira. La tabla se midió de nuevo con esa caída
    dentro del modelo (sumarla encima de la tabla vieja empeoraba el calce en 8 dB, porque los
    tonos del golpe ya habían absorbido lo poco que hay). Calce con la grabación: −25 dB en los
    primeros 80 ms, igual que antes.
  - **Bombo tipo 808**: un solo tono, 12 semitonos, 15 ms. No está medido de nada.
- **Un golpe nuevo no corta al anterior** (0.1.1; JP: «suena muy duro el golpe en el ritmo»). En la
  0.1.0 la misma nota ahogaba a la anterior en 5 ms y la intensidad solo bajaba los tonos del
  golpe: en un ritmo todos los golpes pegaban igual de fuerte y cada uno cortaba la cola del
  anterior. Ahora el parche sigue sonando y el golpe se suma encima; si se juntan más de ocho
  voces, se apaga la más vieja en 30 ms.

- **El roce** (0.3.0): un ruido corto, filtrado con un pasa banda de dos polos entre `bajo` y
  `alto` Hz, que parte con `nivel` y cae `caida` dB/s. Escala con la fuerza como los tonos del golpe
  y, como todo, se achica o agranda con la nota.
- **Saturar** (0.3.0): `tanh(empuje·s)/tanh(empuje)` por voz, con el empuje en dB; el volumen va
  después, así que no cambia el sonido.
- **El retumbo es del parche** (0.3.0). Antes el ajuste partía en 9 para todos, que era un gusto
  del kultrun. Ahora el ajuste por defecto es «el del parche».

## La medición (`medir`, 0.3.0)

JP: «¿se puede armar una herramienta así, para no depender de IA?». `herramientas/medicion.hpp`
hace los mismos pasos que se hicieron a mano con el kultrun:

1. Recorta desde el golpe (primera muestra sobre el 2 % del pico, tres muestras antes) y normaliza.
2. Tonos del cuerpo: picos del espectro de 30 a 400 ms (Hann, 2^17 puntos), a menos de 35 dB del
   más fuerte, máximo local en ±4 Hz, separados al menos 8 Hz; los 12 más fuertes.
3. Caída de cada uno: se sigue en tramos de 120 ms cada 10 ms, y se ajusta una recta a sus dB
   desde el máximo hasta 45 dB más abajo.
4. Nota base: el que más suena al final, entre los que están a menos de 20 dB del más fuerte.
5. Caída de altura: se prueban 0 a 24 semitonos y 3 a 60 ms; se queda la que menos error deja en
   los primeros 80 ms. Si mejora menos de 0,3 dB, no se pone.
6. Nivel y fase de cada tono: mínimos cuadrados sobre los primeros 500 ms, con esa caída.
7. Golpe: sobre lo que sobra en los primeros 250 ms, se busca el pico (primeros 50 ms), se prueba
   ±6 Hz y ocho caídas (60 a 3000 dB/s), se resta y se repite, hasta 40 o hasta que deje de ayudar.
   Con `--golpe-rapido` (0.3.5), solo caídas de al menos 1,5 veces la del medio del cuerpo: un tono
   del golpe más lento que el cuerpo y pegado a él se bate con los demás y se oye como ruido (el
   quinto). No va siempre: probado en todo (0.3.4), al kultrun lo dejaba sonando como una caja y a
   las tumbas sin golpe. Va en el quinto (y lo que sale de él) y en la conga 3-2.
8. Roce: lo que todavía sobra. El piso parejo (de 100 a 250 ms) son tonos mal explicados; el roce
   es solo lo que pasa por encima al principio. Su banda va del 10 % al 90 % de su energía; su
   nivel, el que da esa energía con el ruido y el filtro del núcleo.
9. Comprueba tocándolo con el núcleo y midiendo el error contra la grabación (sin el roce, porque
   el ruido es al azar y no se puede comparar muestra a muestra).

7b. Agudos del golpe (`--agudos N`, 0.3.7): por cada octava desde 2,5 veces la nota (hasta `--max`),
   se filtra lo que sobra a esa octava, se mide su nivel al partir y la recta de su caída en los
   primeros 60 ms, y se reparten N tonos fijos (frecuencias y fases al azar, pero siempre las
   mismas) con esa energía y esa caída. No es ruido: suena igual cada vez. Sirve cuando el golpe
   de arriba son muchos tonos chicos (el kultrun de JP: sin esto, sobre 1,6 kHz quedaba 25 a 50 dB
   por debajo de la grabación; con esto, a pocos dB).

**El kultrun de JP (2026-11-30).** Cuero de 40 cm de diámetro, 17 cm de alto, boca de abajo de
17 cm, madera de unos 2 cm (medidas a ojo). Tres afinaciones grabadas, siempre con el segundo
tono unas 1,37 veces sobre el primero:

| Afinación | Tonos | La nota mientras suena |
|---|---|---|
| Aflojado («completamente desafinado») | 64 y 88 Hz | baja unos 5 semitonos en 200 ms (85 → 64 Hz) |
| **La buscada** | 127–135 y 172–183 Hz | baja 1 semitono en 350 ms (135 → 127 Hz) |
| Muy estirado | 141–147 y 192–196 Hz, también 285 Hz | baja menos de 1 semitono en 50 ms (152 → 145 Hz) |

Mientras más flojo, más baja la nota y más lento.

**La tensión (0.4.0).** De esas tres afinaciones sale `Ajustes::tension`, de -1 (aflojado) a 1
(muy estirado), sin cambiar el tamaño. Las cuentas, tomando la buscada en 127 Hz:

| | Nota | Caída de la nota | Cuánto dura | Lo demás (a oído, JP) |
|---|---|---|---|---|
| -1 | 12 semitonos abajo (64 Hz) | ×5 | ×1,4 | los graves no suenan (hasta −14 dB bajo 1,6 veces la nota), los de arriba −4 dB por octava, todo se apaga 2,2 veces más rápido: «más a caja» |
| 1 | 2,3 semitonos arriba (145 Hz) | ×0,8 | ×0,25 | +3 dB por octava arriba (hasta 12 dB); los bajos quedan |

Entre medio, la nota va en línea recta y las multiplicaciones van en proporción. En las dos
puntas el golpe suena a cuero duro: sus tonos suben (2 dB más 3 dB por octava, hasta 9 dB), se
apagan dos veces más rápido y la subida del principio es más corta. Sin eso, el aflojado sonaba
a «una caja de zapatos»; tenía que ser «de cuero». Las caídas de los tonos no cambian con la
nota (el tambor es el mismo; no es más chico). No pasa de 1: más estirado «va a sonar como pelota
de plástico inflada mucho». JP: las puntas quedan «medio falsas», pero va bien.

Comprobado contra las grabaciones: con -1, de 81 a 65 Hz (grabado: de 85 a 64); con 1, de 150 a
148 Hz (grabado: de 152 a 145).

**La intensidad medida (0.4.1).** Toma de JP: diez golpes del kultrun de despacio a fuerte, en el
mismo lugar, en 136 Hz (JP: «no le he podido sacar el tono correcto», pero el tono buscado sigue
siendo el de antes; de esta toma se toma solo cómo cambia el sonido con la fuerza). Los golpes
van de 0,1 a 1 (en velocidad: 25, 50, 75, 100, 104, 109, 113, 118, 122 y 127):

| Golpe | 0,1 | 0,2 | 0,3 | 0,4 | 0,5 | 0,6 | 0,7 | 0,8 | 0,9 | 1 |
|---|---|---|---|---|---|---|---|---|---|---|
| Cuerpo (dB, 100–200 ms) | −47 | −44 | −34 | −32 | −29 | −26 | −29 | −30 | −32 | −28 |
| Agudos sobre el cuerpo (dB) | −56 | −53 | −47 | −38 | −40 | −33 | −29 | −27 | −24 | −25 |
| Caída de la nota (semitonos) | 0 | 0 | 0,75 | 1,35 | 1,9 | 2,2 | 2,2 | 2,4 | 2,3 | 2,5 |
| Cola (dB/s) | 36 | 35 | 35 | 36 | 35 | 35 | 35 | 43 | 52 | 47 |

(De 0,6 para arriba el pico se recorta un poco; los agudos de esos golpes pueden venir algo
inflados.) En el núcleo (`struct Fuerza`, con r = golpe / 0,4): el cuerpo × r^1,8 hasta el
golpe medio y después sube como mucho 3 dB; los tonos del golpe × r; los agudos × r^(0,4·octavas);
la caída de la nota es cero bajo r = 0,5, 1 en el golpe medio y llega a ~1,8 veces en el más
fuerte; la cola se apaga igual hasta 0,7 y después hasta 1,6 veces más rápido. JP: «perfect».

En una toma anterior, con el cuero apañado (la mano encima): el tono de abajo desaparece, queda el
segundo (~197 Hz) y todo se apaga en 70 a 90 ms. Queda para un ajuste «apagado» si se quiere.

**La tensión medida (0.4.2).** De `microfono.wav` (aflojado) y `kultrum.wav` (muy estirado) se
midió un golpe de cada uno con `medir --sin-ruido --agudos 20 --max 12000`: 67 Hz con 4 semitonos de
caída, y 144,8 Hz con 1 semitono. En los números calzan mal (−3 y −8,5 dB, contra −24 del perfecto:
esas tomas tienen golpes seguidos y en distintos lugares), pero a oído «suenan súper», mejor que las
puntas estimadas. Con los dos, la tensión t mezcla el parche con el medido de ese lado: los dos
llevados a la misma nota (base^(1−|t|) · base_medido^|t|), con pesos cos(|t|·π/2) y sin(|t|·π/2)
(misma potencia), y la caída de la nota en proporción. Con -1 o 1 suena solo el medido. JP: «está
súper». Lo estimado de arriba queda para los tambores que no tienen sus puntas medidas.

**El kultrun viejo.** El de la primera grabación (`kultrun_viejo`, 117,7 Hz) era un kultrun que
tenía JP, de unos 46 cm. Con la tensión del de 40 cm sonaría en unos 112,6 Hz, así que estaba
algo más tenso (cerca de 0,3 en la escala de la tensión).

Sus tonos fuertes quedan en 1 : 1,53 : 2,01 : 2,51 (129,5, 198,5, 260,8 y 324,8 Hz): el orden casi
armónico de un timbal cerrado, que viene del aire de la caja; en un cuero abierto, esos tonos
irían en 1 : 1,34 : 1,66 : 1,98. Como la medición ya trae el efecto de la caja, un kultrun de la
misma forma y otro diámetro se calcula pasándolo de tamaño (0.3.8: 35, 45 y 50 cm). Al achicarlo
mucho (30 cm) el golpe de arriba sube a ~16 kHz y suena falso. Golpeando en otros lugares mandan otros tonos
(en el muy estirado: 154, 222 y 291 Hz; el de 222 suena a orilla). Las semillas de adentro se
dejaron fuera.

**El golpe, a oído (2026-11-30).** Se probaron cuatro maneras con la tumba y un timbal: A, el roce
de la 0.3.0 (este); B, un roce medido solo sobre el cuerpo, con filtro de cuatro polos (calza mejor
en números sobre 500 Hz, pero el ruido «al pegar» no gustó); C, sin roce; D, sesenta tonos cortos
agudos en vez de ruido. JP eligió **A**, para las congas y para el timbal; B (0.3.1) se deshizo en
la 0.3.2. Los números no mandan aquí: manda cómo suena.

**Lo que no calza (2026-11-30).** Cencerros (tres): la mitad de su energía en los primeros 2 a 4 ms
y racimos de tonos muy juntos; ni el mejor ajuste posible con 60 tonos (ESPRIT) pasa de −16 dB. JP:
«son otra cosa», quedan fuera. Timbales (los del Roland SPD-20 y nueve más de otras fuentes): con
todos, el reparto de graves y agudos queda a 4–8 dB (en las congas, 2–3); no es la marca, es el
instrumento. Sus parches no entran al repositorio (son muestras de terceros).

**Las congas por nombre (2026-11-30).** De mayor a menor (Wikipedia, Ecured, fichas de Meinl):
supertumba o rebajador (hasta 14"), tumba, salidor o hembra (12–12,5"), conga, tres dos o macho
(11,5–12"), quinto (~11"), requinto (<10"), ricardo (~9"). Hembra y macho son relativos (el grande
y el chico del par). La nota depende sobre todo de la tensión; el diámetro, del rango. Los parches
que faltaban (supertumba, requinto, ricardo) se calcularon pasando el medido más cercano a otro
diámetro con la misma tensión: la nota se multiplica por la razón de diámetros.

**El quinto, sin ruido (0.3.3).** En el quinto, el roce medido quedaba en 237–355 Hz, justo
alrededor de su nota: era tono que el modelo no alcanzó a explicar, y se oía como ruido (también en
requinto y ricardo, que salen de él). Además, `--min` no se aplicaba a los tonos del golpe, y uno
se quedó con el zumbido de 60 Hz de la grabación. Ahora `--min` vale también para el golpe, y el
quinto va sin roce. Si un roce medido cae en una banda angosta pegada a la nota, conviene
desconfiar de él.

La prueba del núcleo arma un golpe con un parche conocido y verifica que `medir` lo devuelve: la
nota, las razones, las caídas y la caída de altura.

Lo medido de los golpes de JP (error del parche contra la grabación, primeros 80 ms / 500 ms):
kultrun −24,8 / −20,1; sesto −25,2 / −21,8; conga larga −24,0 / −17,8; quinto −17,6 / −14,1. El
quinto es el más difícil: dos tonos muy juntos que se baten y muchos tonos más. Su grabación trae un
zumbido de 60 Hz (la red eléctrica) que, sin `--min 80`, se lleva la nota base.

## Los finos (0.6.0)

JP pidió los parámetros «más complejos», todos y en carpetas. Son trece campos de `Ajustes` que
mueven las mismas cuentas del golpe, sin medir nada nuevo; con sus valores de partida el golpe es
el mismo, muestra a muestra:

- `tamano` divide el factor `k` de la nota: todo el tambor más grande (nota, caídas y roce, como
  un tambor de otro diámetro con la misma tensión).
- `caidaTiempo` multiplica lo que dura la caída de altura (`tau`).
- `golpeDb` y `golpeCaida`: nivel y caída de los tonos del golpe, del parche y de la afinación medida.
- `subida` multiplica la subida del principio, después del ajuste del «cuero duro»; nunca menos de una muestra.
- `corte`: desde qué razón cuenta el retumbo; 0 = la del parche. Los parches medidos traen `corte 99`.
- `brillo` (dB por octava) e `inclinacion` (la caída × 2^(inclinación × octavas)): solo al cuerpo.
- `sensibilidad` abre o cierra la velocidad alrededor del 100 antes de `Fuerza` (0 = todas como el 100).
- `saturar` se suma al del parche; `roceDb`, `roceCaida` y `roceBanda` mueven el ruido del principio.

Los tonos que se cambian a mano en el editor del WAM no tocan los parches: son una copia por
instancia que va en el estado del plugin (`tonos`: nombre → `{ cuerpo, golpe }`).

## Lo que falta

1. **Que la fuerza y el lugar del golpe cambien el sonido de verdad.** Hoy es una suma de tonos
   con fases fijas. El paso que sigue es golpe → banco de resonadores: un pulso corto (más corto
   y brillante cuanto más fuerte) que excita los tonos, y el lugar del golpe (centro o borde)
   decide cuáles. Para eso hacen falta más grabaciones: JP tiene un kultrun. Golpes sueltos,
   tres fuerzas, centro y borde, palo y mano, sin efectos; y el diámetro y la profundidad.
2. **El roce del kultrun de adentro**: el medido con `medir` (`parches/kultrun_medido.parche`) ya lo trae; falta decidir si el de adentro lo lleva.
3. **Instrumentos nuevos**: grabarlos y medirlos con `medir`. Los tambores de parche calzan; los cencerros no (se sacaron). Timbaletas: en estudio, con otras grabaciones.
4. **Parches calculados desde medidas**: diámetro y tensión dan la nota; de un parche redondo
   ideal se conocen las razones entre sus tonos; cerrado, abierto y doble parche las cambian. Un
   tambor calculado no va a sonar igual a uno medido sin corregirlo con mediciones.
5. **El plugin VST** para FL Studio (el WAM para Pizarrita ya está, con su carátula).

## Los bombos que venían del sampler

Se hicieron como presets de osciladores en el sampler de `rapiman/wam` (`c7f9870`) y se sacaron
de ahí al mudarse el proyecto. Nadie los oyó. Quedan las recetas:

- **Tipo 808**: un seno que parte una octava arriba y cae a la nota en 45 ms; ataque de 1 ms,
  cola de unos 900 ms. Se tocaba dos octavas bajo el teclado (el Do 4 sonaba en Do 2, 65 Hz).
- **Tipo 909**: un triángulo que cae dos octavas en 60 ms, cola de unos 300 ms; encima, un
  chasquido de 8 ms (una cuadrada filtrada en 2500 Hz, una quinta arriba, 9 dB más baja) y 8 dB
  de distorsión. En la 909 real la caída es de algo más de dos octavas.

El 808 ya está acá como parche (0.2.0), con la caída en curva en vez de recta. El 909 también
(0.3.0): tono con impares que cae dos octavas, chasquido de ruido brillante y saturación.
