# Cambios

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
