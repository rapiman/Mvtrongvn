# El cuenco del kultrun (0.12.0)

Los tonos del cuenco de madera por elementos finitos (scikit-fem, elementos Hex2), para el golpe en el borde.

- `cuenco.py`: la malla del cuenco (forma de plato: fondo plano y pared en cuarto de elipse hasta la boca; grosor en la boca, en el medio y en el fondo), la madera ortótropa (`C_madera`, veta `xr` = medio tronco: la veta de lado a lado, los anillos de la boca al fondo) y los tonos con el cuero amarrando la boca (`modos_orto_resorte`, un resorte radial en la cara de la boca).
- `excitar.py`: cuánto suena cada tono con un golpe vertical en el borde (el desplazamiento en el punto del golpe por la integral de la superficie exterior hacia varias direcciones).
- `tabla.py`: las 36 formas (alto 30/43/60 %, fondo 25/43/60 %, grosor 0,5/1/1,5/3 cm) a 40 cm de boca, a `/tmp/borde/tabla/`. Unos 90 minutos.
- `hacer_tabla.py`: de esa carpeta a `parches/cuenco.tabla` (con los agudos medidos del borde y los niveles de `calibrar.py`).
- `calibrar.py`: los niveles del cuero, del cuenco y de los agudos en el borde, contra las grabaciones de JP del 2026-12-25 (todas con la misma ganancia: el borde contra el cuero). Las grabaciones no van en el repositorio.

Después de cambiar la tabla: `node wam/hacer_cuenco.mjs` (rehace `nucleo/cuenco_datos.hpp`) y `bash wam/armar.sh`.
