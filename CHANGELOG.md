# Cambios

## 0.12.0 — 2026-12-26
- **El cuenco: el golpe en la madera del borde** (JP: «el borde es la madera»; «el kultrun tiene que salir de medidas que se puedan escribir»; de la demo: «esta perfect suena bien»). En el kultrun físico, la perilla **Lugar** sigue igual hasta 0,9; de 0,9 a 1 la vara pasa del cuero a la madera del borde: el cuero sigue sonando (más bajo y con otro balance, por el lugar), el golpe del cuero y el roce se apagan, y entran los tonos del cuenco. Con Lugar en 0,9 o menos suena exactamente igual que antes.
  - **Los tonos del cuenco salen de sus medidas**, calculados por elementos finitos (`laboratorio/madera/`): un cuenco de madera con forma de plato (fondo plano y pared que se abre hasta la boca y llega casi vertical), sacado de medio tronco (la veta de lado a lado y los anillos de la boca al fondo, como en los dibujos del libro que mostró JP), con la pared que engruesa hacia el fondo y la boca amarrada por el cuero tenso. Con las medidas del kultrun de JP (boca 40 cm, fondo 17 cm, alto 17 cm por fuera, pared 1,5 cm en la boca y 3 cm en el fondo), una madera liviana común y el amarre del cuero, el primer par de tonos cae en 199 y 233 Hz (medidos: 205 y 226). Cuánto suena cada tono también se calcula (dónde cae el golpe y cuánto aire mueve), por el contacto de la vara, y se apagan con la pérdida de la madera medida en el borde (0,013).
  - **La carpeta Cuenco**: Diámetro (20 a 70 cm; también agranda el cuero), Alto y Fondo (como parte del diámetro), Grosor de la pared en la boca (0,5 a 3 cm) y Madera (álamo, pino, avellano, canelo, laurel, tepa, lingue: cuánto corren los tonos son **estimados**, no medidos). La tabla (`parches/cuenco.tabla`) tiene 36 formas a 40 cm; los otros diámetros escalan (un cuenco igual pero más grande es más grave en la misma proporción) y las formas se interpolan. Dos formas (pared de 3 cm con fondo ancho) no se pudieron calcular y se estiman.
  - **Lo que todavía es medido y no calculado**: los agudos sobre 2 kHz del golpe en el borde (de las grabaciones de JP de hoy: el cuenco solo no los da; vienen del cuero agudo y quizá de las semillas de adentro), el amarre del cuero (el mejor de cuatro valores probados) y los niveles del cuero, el cuenco y los agudos en el borde (`laboratorio/madera/calibrar.py`, contra las tomas de hoy, todas con la misma ganancia).
  - **Pendiente**: el aire de adentro según el tamaño (hoy el diámetro escala todo el tambor: uno de 20 cm suena más agudo pero sigue retumbando; JP: «hay de 20 cm pero no retumban nada»); las semillas y la piedra de adentro, como elemento opcional; la vara descrita por sus medidas (largo, grosor, lana).
  - En el `.parche`, una línea `madera` (1 = vara con lana, 2 = pelada) en los seis parches del kultrun físico; `nucleo/cuenco.hpp` y `nucleo/cuenco_datos.hpp` (hecho por `wam/hacer_cuenco.mjs` desde la tabla); en `Ajustes` y en `tocar` (`--fino diametro=…,alto=…,fondo=…,grosor=…,madera=…`, y además `volumen`). El C++ y el JavaScript leen los mismos números; `wam/prueba.mjs` suma tres casos.
  - Con la vara pelada y Lugar cerca de 0,85–0,9 el golpe pasa del máximo (de 0.11.0) con el volumen de partida.

## 0.11.0 — 2026-12-16
- **El lugar del golpe** (JP: «aproximada y vamos viendo»; del recorrido: «se escucha bien»). Una perilla **Lugar** en Fácil: 0 el centro, 1 el borde del cuero. Cada tono del cuerpo trae su forma en el cuero (el orden de Bessel m y el cero z = j_mn, séptima y octava columna del `.parche`) y suena según J_m(z·lugar) / J_m(z·lugar del parche), entre −60 y +6 dB. Al centro manda el «bum» redondo; hacia el borde, los tonos agudos y secos. La afinación y el retumbo no cambian. Con 0,65 (donde se calcularon o se suponen golpeados los parches: línea `lugar`) suena igual que antes. En el C++ y en el JavaScript, con la misma J_m (la integral de Bessel por trapecios); `wam/prueba.mjs` suma dos casos.
  - Las formas las pone `laboratorio/formas.py` a todos los parches de `parches/`: es una estimación (la forma de la membrana ideal de altura más cercana; el tono que se transforma, siempre el (0,1)). Hay que correrlo después de `para_mutrongun.py`. Los de adentro (bombos tipo 808 y 909, kultrun viejo) no traen formas: la perilla no los cambia.
  - Golpeando cerca de 0,5 el grave del kultrun se refuerza tanto que puede saturar con el volumen de partida.

## 0.10.0 — 2026-12-16
- **Los presets** (JP: «como en Wirwir: en la caja o en un archivo» y de fábrica «todos los que se te ocurran y que hayamos logrado algo bueno»). Una fila nueva bajo los botones de las carpetas, igual que en Wirwir: la lista (de fábrica y los de la caja), el nombre, Guardar y Borrar en la caja (dentro de Pizarrita, si se puede editar la caja), y Bajar y Subir un archivo .json. Un preset es el estado entero (los parámetros y los tonos propios del editor). Nada se guarda en el navegador. Los de fábrica (`wam/presets.js`): Batería completa; el kultrun físico con lana, con la vara pelada, con media lana, aflojado y estirado; el kultrun medido, el viejo, la tumba, el quinto, el bongo 2 y el bombo tipo 808. El tambor de un preset va por su nombre de parche, no por su lugar en la lista.

## 0.9.1 — 2026-12-16
- **La vara pelada, el mismo tambor** (JP: «no debería cambiar el tono del retumbo ni nada de eso, sino sonar más seco y más a cuero, versus la lana que regala un golpe grave, pero todo lo otro se mantiene»). La de 0.9.0 salía de la grabación sin lana tal cual, con el cuero a 735 N/m: era otro tambor y sonaba falsa. Ahora sale del parche con lana de la misma afinación (`pelar()` en `laboratorio/fisico/para_mutrongun.py`) y solo cambia lo que hace la vara: toca el cuero menos rato (1,6 ms y no 2,5; en el aflojado, 0,5 y no 0,8), no trae lo de la lana (el «tum», la «u», el menos clic, la subida blanda) y su chasquido se apaga enseguida (los tonos del golpe sobre 500 Hz, el doble de rápido; los de sobre 2 kHz, +6 dB: con los agudos sonando, JP: «suena a una caja con resortes, ese es un cuero»). Contra la grabación sin lana, el error medio por banda y tramo bajó de 6,1 a 3,3 dB. JP: «está súper». Ya no hace falta bajarla de nivel (`PELADA_NIVEL` se va).

## 0.9.0 — 2026-12-16
- **La perilla de Lana** (JP: «dale con perilla de lana, o vara pelada»). Va de 0 (la vara pelada) a 1 (la vara con lana) y suena en los tambores que traen su vara pelada (`<nombre>_sin_lana.parche`, con sus afinaciones): por ahora, el kultrun físico. El golpe es una mezcla de los dos juegos de parches, cada uno en su voz, de la misma potencia (como la tensión); con 1, o en un tambor sin vara pelada, suena como siempre. En `Ajustes` (`lana`), en `tocar` (`--fino lana=0.5`) y en la carátula, en Fácil. `wam/prueba.mjs` suma dos casos (lana 0,4 con tensión, y vara pelada).
- **El kultrun físico, uno solo** (JP: «uno solo»): «Kultrun físico» en la lista y en la batería (nota 53); el «sin lana» se toca con la perilla y deja de estar aparte (la nota 54 de la batería queda libre). La vara pelada se baja a 3/4 (`PELADA_NIVEL`): sola sonaba 5 dB más fuerte que con lana y saturaba con el volumen de partida.

## 0.8.1 — 2026-12-16
- **El kultrun físico suena «paum» y no «taan»** (JP: «el real suena más paum pum y el modelo taan dan»; de esta versión: «está bueno»). Medido por bandas contra la grabación real, en el normal y el estirado:
  - el cuero apaga antes sus tonos agudos: sobre 1 kHz, los del cuerpo caen 1,6 veces más rápido (seguían sonando 8 a 10 dB de más);
  - con lana, el golpe vuelve a tener su «tum» (los tonos del golpe medido bajo 150 Hz, que 0.7.0 había sacado: JP, «suena como si no tuviera lana»), menos clic (los tonos del golpe sobre 1 kHz, −5 dB) y más «u» (250 a 500 Hz, +4 dB), y sube más blando;
  - el grave se sostiene más (`FUGA01` 0.43: pierde 38 dB/s): el cuerpo caía 5 dB de más después del golpe y sonaba débil (JP: «suena muy despacio»).
  El error medio por banda y tramo contra la real bajó de 4,2 a 2,2 dB. Son ajustes de oído y de medición (`paum()` en `laboratorio/fisico/para_mutrongun.py`), no salen del modelo.
- **La subida del parche**: una línea `subida` opcional en el `.parche` (por cuánto se multiplica la subida del principio; la lana la deja más blanda). En el C++ y en el JavaScript, mezclada con la de la otra afinación; sin la línea, todo suena igual.

## 0.8.0 — 2026-12-16
- **El tono que se transforma** (JP: «el golpe hace un tono grave que se va convirtiendo en otra cosa según la forma del cuenco o si es abierto o cerrado, así debería ser»). Un tono del cuerpo puede partir más arriba y bajar a su altura con su propio tiempo, aparte de la caída de todo el parche. En el `.parche` van como quinta y sexta columna (`sube` en semitonos y su tiempo en ms), solo en los tonos que lo usan; crece con la fuerza del golpe como la caída del parche y es más rápido en un tambor más chico. En el C++ y en el JavaScript; los parches sin esas columnas suenan exactamente igual. `wam/prueba.mjs` suma un caso (−113 dB).
- **El kultrun físico, con retumbo** (JP: «falta que retumbe, la real lo hace»). En la real el grave parte en ~145 Hz y baja a 128 Hz en ~300 ms sin apagarse. El modelo tenía el modo que bombea, el (0,1), en 120 Hz, al lado del (1,1) de 128: batían, se cancelaban y el grave caía 10 dB en 35 ms (en la real, en 230 ms). Ahora el aire del cuenco lo deja en 127 Hz (`RESORTE_AIRE` 0.4), escapa menos aire por el amarre (`FUGA01` 0.55) y el (0,1) se transforma: sube 1,5 semitonos (ajustado a la real) y baja en la mitad de lo que tarda en apagarse (eso sale del modelo: el corrimiento va con la amplitud al cuadrado). En el normal y el estirado, con lana y sin lana; el aflojado queda como estaba. JP: «en general quedó muy muy cerca». Lo que falta está en la pegada (JP: «suena más seco»): el golpe, no el tono.

## 0.7.0 — 2026-12-16
- **El kultrun físico** (JP: «dale pasemolo»). Dos tambores nuevos, calculados con el modelo físico de `laboratorio/fisico/` en vez de medidos: **Kultrun físico, con lana** y **Kultrun físico, sin lana**, uno por vara (el kultrun se toca de a dos varas, una con lana y otra sin lana). Cada uno trae su aflojado y su estirado, así que la perilla de tensión los mezcla igual que en el kultrun medido. Van al final de la lista del modo cromático y de la batería (notas 53 y 54), para no mover los que ya estaban.
  - Con lana: la receta con cuerpo (el aire del cuenco empujando un 35 %, el modo que bombea en 120 Hz y apagándose rápido; el golpe medido sin sus tonos bajo 150 Hz). JP: «me gusta».
  - Sin lana: el mismo cuero, la vara sin lana (casi un punto, contacto de 1,6 ms) y el golpe medido de la grabación sin lana, llevado a la nota de este cuero.
  - Estirado: solo cambia la tensión (908 N/m, 141,9 Hz; el real, 143 Hz). Aflojado: la «3l» del laboratorio llevada a parche, con la caída de altura en 2,4 semitonos y 60 ms (el tono baja de 84 a 66 Hz, como en el real).
  - Los rehace `laboratorio/fisico/para_mutrongun.py`. El efecto de cercanía del micrófono, que se usó para comparar con la grabación, no va en el parche.
- **La carátula: los finos juntos en «Finos»**, en cajas (Golpe, Cuerpo, Tamaño y caída, Fuerza, Roce), con lo que hace cada perilla abajo al pasar el puntero; el gráfico, solo en Fácil y en Tonos.

## 0.6.0 — 2026-12-01
- **Los finos** (JP: «y los otros parámetros, los más complejos?» — «todas, carpetas»). Trece campos nuevos en `Ajustes`, en el C++ y en el JavaScript, con valores de partida que dejan el sonido exactamente igual: **tamaño** (el diámetro: más grave y más lento), **duración de la caída** de altura; del **golpe**, su nivel, su caída y la **subida** del principio; del **cuerpo**, el **corte** del retumbo (una razón; 0 = la del parche), el **brillo** (dB por octava) y la **inclinación** de las caídas; de la **fuerza**, la **sensibilidad** a la velocidad (alrededor del 100) y el **saturar**; del **roce**, su nivel, su caída y su banda. En `tocar`: `--fino tamano=1.2,brillo=-3,…`. `wam/prueba.mjs` suma cuatro casos con los finos (todos bajo −100 dB).
- Los parches medidos traen `corte 99` (sin retumbo): por eso la perilla de retumbo no movía nada en ellos. Con el corte en 1,3, el retumbo mueve los tonos de arriba de la nota.
- **La carátula con carpetas**, como la de Wirwir: Fácil, Tamaño y caída, Golpe, Cuerpo, Fuerza, Roce y Tonos; cada fino con una línea que dice lo que hace. El tamaño se ve en centímetros cuando el diámetro se sabe (los kultrun y las congas; los bongos y la tumba larga, en %). Todos los finos se automatizan.
- **El editor de tonos** (carpeta Tonos): los tonos del tambor en el gráfico (el cuerpo grueso, el golpe fino); clic en una raya para elegir un tono y arrastrarla para moverlo (de lado, la altura; arriba y abajo, el nivel; con Mayús, solo el nivel); perillas de altura, nivel y caída; «Probar», «Restaurar este tambor» y «Restaurar todos». Los cambios son de cada instancia: van en el estado del plugin; los parches medidos no se tocan.
- En el WAM, la perilla «Caída» pasa a llamarse «Caída de altura» (para no confundirla con la caída de los tonos). Los textos nuevos, traducidos en `comun/idiomas.js` de `rapiman/wam`.

## 0.5.0 — 2026-12-01
- **El WAM para Pizarrita** (`wam/`). El tambor pasado a JavaScript (`wam/nucleo.js`, JP: «pasarlo a javascript»), con las mismas cuentas en el mismo orden: `wam/prueba.mjs` toca diez golpes con `bin/tocar` y con el JavaScript y los compara muestra a muestra (la diferencia queda bajo −100 dB: el redondeo a 16 bits). Dos modos con un selector: **batería** (cada nota desde la 36 es un tambor, en su propia nota) y **cromático** (el tambor elegido, que la nota agranda o achica). La velocidad llega por MIDI (100 = el golpe perfecto); perillas de tensión, largo, caída, retumbo y volumen, todas automatizables. Carátula simple, la de los plugins propios de Pizarrita, con los tonos del tambor encima del espectro. Vive acá (JP: todo Mütrongün en Mvtrongvn) y usa lo común de `rapiman/wam`; `bash wam/armar.sh [carpeta-del-sitio]` lo arma a `dist/mutrongun/`.
- `bin/exportar`: escribe los parches de adentro del núcleo como `.parche`, para el WAM.

## 0.4.2 — 2026-12-01
- **La tensión del kultrun, medida.** Del kultrun de JP aflojado (`microfono.wav`, 67 Hz) y muy estirado (`kultrum.wav`, 145 Hz) se midió un golpe de cada uno con `medir --sin-ruido --agudos 20`: `parches/kultrun_aflojado.parche` y `parches/kultrun_estirado.parche`. Con ellos la tensión ya no se estima: -1 es el aflojado medido, 0 el perfecto y 1 el estirado medido; entre medio, el golpe mezcla los dos parches vecinos llevados a la misma nota. JP: los medidos «suenan súper»; la mezcla, «está súper». En el núcleo, `Tambor::ponerTensiones(flojo, estirado)`; `tocar` busca `parches/<nombre>_aflojado.parche` y `_estirado.parche`. Los tambores sin esos parches siguen con la tensión estimada.

## 0.4.1 — 2026-11-30
- **La intensidad, medida.** De una toma de JP con diez golpes del kultrun de despacio a fuerte. La intensidad va como la velocidad MIDI: de 0 a 127, **100 es como se midió el parche** (JP: «que 100 sea el perfect») y 127 es lo más fuerte; un golpe sin intensidad suena igual que antes. En `tocar`, el segundo campo de cada golpe es esa velocidad (0–127). Más fuerte: el cuerpo sube hasta el golpe medio y después casi no; los agudos y el golpe siguen subiendo; la nota cae más (nada en los suaves, ~1,8 veces la del parche en los más fuertes); en los más fuertes la cola se apaga más rápido. En `tocar`, los golpes sobre 120 pasan del tope: usar `--normalizar`. JP: «perfect».

## 0.4.0 — 2026-11-30
- **Tensión** (`Ajustes::tension`, de -1 a 1): el mismo tambor más flojo o más estirado, sin cambiar el tamaño. Sale de las tres afinaciones grabadas del kultrun de JP. Aflojado: la nota baja 12 semitonos, cae más y más lento, pierde los graves, se acorta y suena más a caja. Estirado: sube 2,3 semitonos, casi no cae y aparecen más agudos. En las dos puntas el golpe suena a cuero duro, no a cartón. No pasa de 1. En `tocar`: `--tension T` para todos los golpes, o un sexto campo en cada golpe (`48:1:1:-1:1:-0.3@2`), para irla moviendo (por ejemplo, el cuero que se enfría). JP: «me gustó más; es medio falso el final y el principio, pero va bien».
- **Congas con `--agudos`**: tumba larga 1, conga 3-2 y quinto, medidos de nuevo con `--sin-ruido --agudos 20 --max 12000`; requinto y ricardo, calculados otra vez del quinto nuevo. La tumba se queda como estaba: con agudos sonaba más ruidosa.

## 0.3.9 — 2026-11-30
- **`kultrun` es el kultrun de JP.** El de adentro del núcleo (el de la primera grabación, 117,7 Hz) pasa a llamarse `kultrun_viejo`. `tocar --parche` busca primero un parche de adentro, después uno de `parches/` por su nombre (`--parche tumba`, `--parche bongo_1`) y al final un archivo. Sin `--parche`, toca el kultrun de JP.

## 0.3.8 — 2026-11-30
- **Kultrun de 35, 45 y 50 cm**, calculados del kultrun de JP (40 cm) con la misma tensión y la misma forma: 148, 115 y 104 Hz. JP: «el de 35 cm está bien y el de 45 cm también, me gustan»; del de 50: «te creo». El de 30 cm (173 Hz) quedó fuera: «suena ya muy chico y el golpe suena más falso».

## 0.3.7 — 2026-11-30
- **`medir --agudos N`**: el golpe de arriba, sin ruido. Por cada octava desde 2,5 veces la nota, `medir` mide cuánto suena lo que sobra al partir y cómo se apaga, y reparte N tonos fijos en esa octava con esa energía y esa caída. Lo de arriba del golpe son muchos tonos chicos que uno por uno no se alcanzan a medir; con esto el golpe queda octava por octava cerca de la grabación. No cambia los parches que ya estaban.
- **`parches/kultrun.parche`**: el kultrun de JP en la afinación que buscaba (parte en 135 Hz, baja a 127 Hz), medido de un golpe con `--sin-ruido --agudos 20 --max 12000`. JP: «es perfecto». El kultrun de adentro del núcleo (117,7 Hz) es otro y se queda.

## 0.3.6 — 2026-11-30
- **Bongos**: `bongo_1` (tono grave 345 Hz), `bongo_2` (367 Hz) y `bongo_3` (un golpe que queda resonando; calza poco), medidos de muestras **sin roce** (JP: «todo lo resuelve con un ruido para hacer golpe que va muy mal»; «sin ruido va mejor»). En los bongos, los tonos del golpe solos ya llegan al nivel de agudos del original. No se sabe si son dos tambores (macho y hembra) o uno con varios golpes: están a un semitono. El golpe «dedos» de conga queda fuera.

## 0.3.5 — 2026-11-30
- **El golpe rápido queda como opción, `--golpe-rapido`**, y no para todos. Con la 0.3.4, JP: «el kultrun pasó a sonar como una caja, y las tumbas no tienen golpe». Vuelven a la 0.3.3 el kultrun medido, la tumba, la tumba larga 1 y la supertumba. Siguen con golpe rápido el quinto (y requinto y ricardo, que salen de él) y la conga 3-2.

## 0.3.4 — 2026-11-30
- **Los tonos del golpe se apagan más rápido que el cuerpo** (al menos 1,5 veces la caída del medio del cuerpo). Quedaba un ruido en el golpe del quinto (JP: «sigue habiendo ruido en el golpe»): eran tonos del golpe pegados a la nota y más lentos que el cuerpo, que se batían entre ellos. JP: «eso era, aplícalo a todo». Se midieron de nuevo todos los parches de `parches/` y se calcularon otra vez supertumba, requinto y ricardo. El kultrun de adentro no cambia (no salió de `medir`).

## 0.3.3 — 2026-11-30
- **Quinto, requinto y ricardo sin el ruido que no debía venir** (JP: «tienen un ruido que no debería venir»). Eran dos cosas: un tono del golpe en 59 Hz que caía lento, el zumbido de la grabación (`--min` no se aplicaba a los tonos del golpe: ahora sí), y un roce en una banda angosta alrededor de la nota (237–355 Hz), que era tono mal explicado y no golpe. El quinto se midió de nuevo con `--min 80 --sin-ruido`, y requinto y ricardo se calcularon otra vez de él.

## 0.3.2 — 2026-11-30
- **El roce vuelve a la 0.3.0** (JP eligió a oído: «la A es la mejor», para las congas y para el timbal). Se deshacen el roce medido solo sobre el cuerpo y el filtro de cuatro polos de la 0.3.1; el chasquido del 909 vuelve a 0,30.
- **Las congas con su nombre**: «sesto» pasa a `conga_3_2` («Conga 3-2») y «conga larga» a `tumba_larga_1` («Tumba larga 1»: es un sonido propio de JP, armado para que pareciera tumba, no una grabación).
- **Las que faltaban, calculadas**: `supertumba` (de la tumba, 12,5" → 14"), `requinto` (del quinto, 11" → 9,75") y `ricardo` (del quinto, 11" → 9").
- En el README, la tabla de las congas por nombre, diámetro y nota. En `DISENO.md`, las cuatro maneras de golpe probadas y lo de los timbales.

## 0.3.1 — 2026-11-30
- **Al roce de `medir` le faltaba el golpe** (JP, de la tumba: «le falta golpe»). Se medía con todo lo que sobraba, y abajo eso son más bien tonos mal explicados: la banda quedaba en los graves y el roce se apagaba muy luego. Ahora se mide solo desde 2,5 veces la nota base hacia arriba, y su nivel sale de la recta de la caída y no del tramo más fuerte. En la tumba, lo de 500 Hz hacia arriba pasa de apagarse en 20 ms a seguir a la grabación.
- **El filtro del roce pasa dos veces** por la etapa de dos polos: con una sola, los agudos se colaban (en la conga larga, 20 dB sobre la grabación). El chasquido del 909 sube de 0,30 a 0,38 para sonar igual de fuerte.
- Los parches de `parches/` se midieron de nuevo, y entra la **tumba** (la conga más grande, 187 Hz).
- Se probaron cencerros y timbaletas: no calzan (los cencerros se sacaron; las timbaletas, en estudio). Ver `DISENO.md`.

## 0.3.0 — 2026-11-29
- **`medir`**: mide un golpe grabado y deja su parche en un `.parche` (JP: «¿se puede armar una herramienta así, para no depender de IA?»). Hace lo mismo que se hizo a mano con el kultrun y comprueba el resultado tocándolo con el mismo núcleo. Con la grabación del kultrun da −24,8 dB en los primeros 80 ms (a mano: −25,4).
- **Parches en archivo**: `tocar --parche archivo.parche`. Se leen y escriben con `leerParche` y `escribirParche`.
- **El roce** (ruido como fuente): un ruido corto y filtrado en el golpe, medido de lo que los tonos no explican. Crece con la intensidad.
- **Saturar**: una distorsión suave por parche, antes del volumen.
- **El retumbo es del parche**: el kultrun trae sus 9 dB; los demás, 0. El ajuste por golpe lo cambia.
- Parche **«Bombo tipo 909»**, de receta: tono con impares que cae dos octavas, chasquido de ruido y saturación.
- Parches medidos en `parches/`: sesto, quinto, conga larga y el kultrun medido con `medir` (con roce).

## 0.2.0 — 2026-11-29
- **La caída de altura**: todo el parche parte más agudo y baja a su nota (JP: «me interesa más que el 808 tenga esa caída y que el kultrun la maneje de la misma manera aunque sea tenue»). Cada parche dice cuánto y en cuánto; el ajuste `caida` la multiplica; crece con la intensidad (provisional).
- Parche **«Bombo tipo 808»**: un tono que parte una octava arriba y cae a Do 2. No está medido, es la receta.
- El **kultrun se midió de nuevo** con la caída dentro del modelo: un cuarto de semitono en 20 ms. Calza con la grabación igual que antes (−25 dB en los primeros 80 ms).
- `tocar`: `--parche kultrun|bombo808` y un quinto campo por golpe, la caída.

## 0.1.1 — 2026-11-29
- Un golpe nuevo ya no corta al anterior: se suma encima (JP: «suena muy duro el golpe en el ritmo»). Si se juntan más de ocho, se apaga el más viejo en 30 ms.
- La intensidad (sigue provisional) ahora baja el golpe entero (0,3 son unos 12 dB menos) y lo hace más redondo: menos tonos de arriba, menos tonos del golpe y una partida más lenta.

## 0.1.0 — 2026-11-29
- Primer núcleo en C++: banco de tonos que giran, con la nota, el volumen, la intensidad
  (provisional), el largo y el retumbo.
- Parche «Kultrun», medido de un golpe grabado por JP: 12 tonos del cuerpo y 40 del golpe.
- `tocar`: golpes a un `.wav`. Pruebas del núcleo.
- Llegan desde el sampler de `rapiman/wam` las recetas de los bombos tipo 808 y 909 (solo
  anotadas en `DISENO.md`; salieron del sampler).
