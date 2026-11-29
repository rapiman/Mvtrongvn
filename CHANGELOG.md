# Cambios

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
