#!/usr/bin/env bash
# ARMA EL WAM DE MÜTRONGÜN a `dist/mutrongun/` (desde la raíz del repo o desde acá).
#
#   bash wam/armar.sh                  arma
#   bash wam/armar.sh /ruta/sitio/wam  además lo copia a esa carpeta (la de Pizarrita)
#
# Usa lo común de los plugins propios de Pizarrita (`rapiman/wam`: `comun/`, el SDK y esbuild):
# por defecto la copia de wedwed, `/srv/wam`; otra, con WAM=/ruta.
# Antes arma `bin/tocar` y `bin/exportar`, rehace `parches.js` y corre la prueba (el JavaScript
# contra el C++): si falla, no arma.
set -euo pipefail

RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
WAM="${WAM:-/srv/wam}"
DESTINO="${1:-}"
cd "$RAIZ"

node wam/hacer_cuenco.mjs
make -s bin/tocar bin/exportar
ADENTRO="$(mktemp -d)"
trap 'rm -rf "$ADENTRO"' EXIT
./bin/exportar "$ADENTRO"
node wam/hacer_parches.mjs "$ADENTRO"
echo "== prueba"
node wam/prueba.mjs | tail -1

echo "== mutrongun"
mkdir -p dist/mutrongun
NODE_PATH="$WAM/node_modules" "$WAM/node_modules/.bin/esbuild" wam/index.js --bundle --format=esm --target=esnext \
  --log-level=warning --alias:@comun="$WAM/comun" --outfile=dist/mutrongun/index.js
cp wam/descriptor.json dist/mutrongun/

if [ -n "$DESTINO" ]; then
  # no pisar un plugin ajeno que se llame igual
  if [ -f "$DESTINO/mutrongun/descriptor.json" ] && ! grep -q '"identifier": *"org\.wedwed\.pizarrita\.' "$DESTINO/mutrongun/descriptor.json"; then
    echo "armar: $DESTINO/mutrongun ya existe y es de otro plugin: no se copia" >&2
    exit 1
  fi
  mkdir -p "$DESTINO/mutrongun"
  cp dist/mutrongun/* "$DESTINO/mutrongun/"
  echo "   copiado a $DESTINO/mutrongun"
fi
echo "listo"
