# Laboratorio: el kultrun como modelo físico

Prueba de si el sonido del kultrun se puede **calcular** a partir de la física (cuero, cuenco, aire, vara) en vez de medirlo de una grabación, y llegar al mismo resultado. Es un laboratorio en Python: no forma parte del núcleo ni del WAM. Estado al 2026-12-02.

Las grabaciones no van en el repo. Los scripts las leen desde `/tmp/lab/` (`kultrun_grabacion_real.wav` normal, `real_k_143.wav` estirado, `real_m1_66.wav` aflojado, `real_sinlana.wav` sin lana). Algunos scripts también leen de ahí `aflojado_ref.json` (copiado en `datos/`) y `ms_aflojado.json`, los modos del aflojado. Ese archivo se rehace exacto con `F11=65.5 LCUERO=150 PERFIL_CUENCO=0.12 RADQ=0.5 python3 v6.py 0.45 0.15 0.0008`, que lo deja como `ms6.json`.

## Qué se modela

- **Cuero:** circular de 40 cm (radio 0,2 m), cordero, σ = 0,19 kg/m², con sus modos J_m(j_mn r/a).
- **Cuenco:** 12 cm de fondo por dentro; plano hasta 8,5 cm de radio y curvo hasta el borde.
- **Aire:** la cavidad del cuenco y la radiación al aire libre, acopladas modo por modo (`modelo.py`). Con eso sale sola la serie 1 : 1,53 : 2,01 : 2,51 : 2,98, de tipo timbal.
- **Tensión:** se fija por la nota del modo (1,1): 735 N/m da 128,3 Hz en el normal.
- **Pérdidas:**
  - la radiación;
  - el cuero, ajustado a los 29,5 dB/s del (1,1) real;
  - un término para los agudos;
  - los modos con anillos, ×3,4–3,9;
  - RADQ 0,5: los modos que más empujan aire irradian la mitad, porque el cuenco de madera cede.
- **Vara:** la cabeza apoya como un disco (la lana, 3 cm de radio) con un contacto de medio seno.

## Recetas (las que mejor sonaron al oído)

| Sonido | Cómo | Parche |
|---|---|---|
| Normal, con lana | `v6.py 0.19 0.13 0.0025` con `PERFIL_CUENCO=0.12 RADQ=0.5 CABEZA=0.03`, más el golpe medido | `parches/fisico_normal_golpe.parche` |
| Estirado | Igual que el normal, pero solo cambia la tensión: `TFIJA=908`. La nota sale en 141,9 Hz (el real, 143). Es una predicción, no un ajuste | `parches/fisico_estirado_golpe.parche` |
| Aflojado | Simulación en el tiempo (`estiron.py`, `aflojado_lab.armar_3l`), detallada abajo | — |
| 46 cm | `DIAM=0.46 TFIJA=735`, más el golpe del normal corrido con la nota: da 107,4 Hz. Supone que el cuenco crece en proporción | `parches/fisico_46cm_golpe.parche` |
| Sin lana | `v6.py 0.19 0.06 0.0016` con `CABEZA=0 F11=125` (la grabación sin lana estaba algo más floja), más su golpe medido | `parches/fisico_sinlana_golpe.parche` |

La simulación del aflojado combina:
- el estirón: la tensión sube cuando el cuero se mueve mucho, con β = 50/S0;
- las pérdidas ×0,8;
- un contacto de 0,8 ms, golpeando a 15 cm del centro;
- la fuga de aire por el amarre: la pérdida del modo (0,1) va ×3.

El estirón da solo la caída de altura del aflojado (de ≈86 a 66 Hz; en el real, de 85 a 65). La fuga existe porque el cuero suelto no sella en el amarre; con ella, el bombeo del cuenco queda 20 dB bajo el (1,1), como en el real.

## El golpe

El sonido de tocar el cuero no sale del roce medido (el ruido filtrado del paso 8 de `medir`): solo suena a ruido. Sale del **golpe** del modelo medido, el paso 7 de `medir --agudos 20`: tonos cortos fijos más los agudos por octava.

`golpe_medido.py` lo pone en el parche físico, en Hz absolutos y con la misma proporción de energía golpe/cuerpo que el parche medido de la misma grabación. Las mediciones están en `parches/medido_*.parche`.

| | Golpe frente al cuerpo | Tono más fuerte del golpe |
|---|---|---|
| Normal | −10 dB | 123 Hz, cae 3000 dB/s: un «tum» sordo |
| Estirado | −5 dB | 195 Hz sostenido; 522 y 789 Hz instantáneos |
| Aflojado | −6 dB | 418–430 Hz |
| Sin lana | −4 dB | 162 y 266 Hz, caen 600 dB/s |

Falta explicarlo físicamente (el empuje de la vara, la resonancia del coligüe) para dejar de copiarlo de la medición.

## Lo que se probó y no sirvió

- Roce seco en los pliegues del cuero suelto: todo se detiene de golpe, y en el real no (opción `traba` de `estiron.tocar`).
- Cuero arrugado con la tensión dispareja (`arrugas.py`): no quita el tono que queda cantando.
- Bajar las pérdidas por zonas en el aflojado: mejora por números y empeora al oído.
- Contacto más corto en el aflojado: la versión con 0,8 ms sigue ganando.

## Archivos

- **Modelo:**
  - `modelo.py`: cuero, cuenco y aire.
  - `radiacion.py`: lo que irradia cada modo.
  - `hacer_parche.py`: modos, caídas, niveles y escritura del parche.
- **Recetas:** `v6.py`, la principal (variables de entorno `PERFIL_CUENCO`, `RADQ`, `CABEZA`, `F11`, `LCUERO`, `DIAM`, `TFIJA`).
- **Tocar en el tiempo:**
  - `estiron.py`: estirón y roce seco.
  - `arrugas.py`: cuero arrugado.
  - `aflojado_lab.py`: la receta 3l.
- **Golpe y roce:** `golpe_medido.py`, `roce_medido.py`.
- **Comparar:** `comparar_real.py`, `labutil.py`.
- **Versiones anteriores:** `v5.py`, `ajuste*.py`, `generar*.py`, `humedo.py`, `rigidez.py`, `tres*.py`. De los parches de cada versión queda solo `fisico_kultrun_v12_lana_blanda.parche` (la 1n, base del normal); los demás se rehacen con `v6.py`.

## Abierto

- **Lana:** el kultrun se toca con dos varas, una con lana y otra sin lana. Hay que tener los dos golpes en cada afinación, incluidas la estirada y la aflojada. El lugar del golpe queda para después.
- Llevar lo que funcione al núcleo de Mütrongün.
