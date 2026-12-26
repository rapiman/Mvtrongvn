// ARMA `parches.js` para el WAM: lee los `.parche` de `parches/` y los de adentro del núcleo
// (que `bin/exportar` escribe en una carpeta) y los deja como datos de JavaScript.
//
//   node wam/hacer_parches.mjs carpeta-de-los-de-adentro/
import { readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { leerCuenco } from './hacer_cuenco.mjs';

const AQUI = dirname(fileURLToPath(import.meta.url));
const PARCHES = join(AQUI, '..', 'parches');
const adentro = process.argv[2];
if (!adentro) {
  console.error('uso: node wam/hacer_parches.mjs carpeta-de-los-de-adentro/');
  process.exit(2);
}

// Lee un `.parche` igual que `leerParche` del núcleo.
function leer(ruta) {
  const p = { nombre: '', base: 0, raiz: 60, corte: 99, caidaSt: 0, caidaMs: 10, cuerpo: [], golpe: [], retumbo: 0, ruido: { nivel: 0, caida: 1000, bajo: 200, alto: 2000 }, saturar: 0 };
  let seccion = null;
  readFileSync(ruta, 'utf8')
    .split('\n')
    .forEach((linea, i) => {
      const sin = linea.replace(/#.*/, '').trim();
      if (!sin) return;
      const [clave, ...resto] = sin.split(/\s+/);
      const n = resto.map(Number);
      const mal = () => {
        throw new Error(`${ruta}: no se entiende la línea ${i + 1}`);
      };
      if (clave === 'cuerpo' || clave === 'golpe') return void (seccion = clave);
      if (seccion) {
        const t = sin.split(/\s+/).map(Number);
        if ((t.length !== 4 && t.length !== 6 && t.length !== 8) || t.some(isNaN)) mal();
        const tono = { razon: t[0], caida: t[1], nivel: t[2], fase: t[3] };
        if (t.length >= 6 && t[4] !== 0) Object.assign(tono, { subeSt: t[4], subeMs: t[5] });  // el tono que se transforma
        if (t.length === 8) Object.assign(tono, { m: t[6], z: t[7] }); // su forma en el cuero (el lugar del golpe)
        p[seccion].push(tono);
      } else if (clave === 'nombre') p.nombre = sin.slice(6).trim();
      else if (clave === 'base') p.base = n[0];
      else if (clave === 'raiz') p.raiz = n[0];
      else if (clave === 'corte') p.corte = n[0];
      else if (clave === 'caida') [p.caidaSt, p.caidaMs] = n;
      else if (clave === 'retumbo') p.retumbo = n[0];
      else if (clave === 'saturar') p.saturar = n[0];
      else if (clave === 'subida') p.subida = n[0];
      else if (clave === 'lugar') p.lugar = n[0];
      else if (clave === 'madera') p.madera = n[0];
      else if (clave === 'ruido') p.ruido = { nivel: n[0], caida: n[1], bajo: n[2], alto: n[3] };
      else mal();
    });
  if (!(p.base > 0) || !p.cuerpo.length) throw new Error(`${ruta}: le falta la base o los tonos del cuerpo`);
  return p;
}

const parches = {};
for (const carpeta of [PARCHES, adentro]) {
  for (const f of readdirSync(carpeta).filter((x) => x.endsWith('.parche')).sort()) parches[f.slice(0, -7)] = leer(join(carpeta, f));
}

// La lista del modo cromático, en orden (los kultrunes, las congas de la más grande a la más chica,
// los bongos y los bombos), y la batería desde la nota 36 (de lo más grave a lo más agudo). Los dos
// kultrun físicos (0.7.0: una vara con lana y otra sin lana) van al final de las dos listas, para no
// mover la nota ni el número de los que ya estaban (el estado guardado de un plugin los nombra así).
const cromatico = ['kultrun', 'kultrun_35', 'kultrun_45', 'kultrun_50', 'kultrun_viejo', 'supertumba', 'tumba', 'tumba_larga_1', 'conga_3_2', 'quinto', 'requinto', 'ricardo', 'bongo_1', 'bongo_2', 'bongo_3', 'bombo808', 'bombo909', 'kultrun_fisico'];
const bateria = ['bombo808', 'bombo909', 'kultrun_50', 'kultrun_45', 'kultrun', 'kultrun_35', 'kultrun_viejo', 'supertumba', 'tumba', 'tumba_larga_1', 'conga_3_2', 'quinto', 'requinto', 'ricardo', 'bongo_1', 'bongo_2', 'bongo_3', 'kultrun_fisico'];
for (const n of [...cromatico, ...bateria]) if (!parches[n]) throw new Error(`falta el parche ${n}`);
// (solo van los que se usan: los de la lista, sus afinaciones medidas y su vara pelada con las suyas)
const usados = {};
for (const n of cromatico) {
  usados[n] = parches[n];
  for (const x of ['_aflojado', '_estirado', '_sin_lana', '_sin_lana_aflojado', '_sin_lana_estirado']) if (parches[n + x]) usados[n + x] = parches[n + x];
}

const datos = { parches: usados, cromatico, bateria, baseBateria: 36, cuenco: leerCuenco() };
writeFileSync(
  join(AQUI, 'parches.js'),
  `// HECHO POR \`hacer_parches.mjs\` desde \`parches/\` y los de adentro del núcleo: no editar a mano.\nexport const DATOS = ${JSON.stringify(datos)};\n`,
);
console.log(`parches.js: ${Object.keys(usados).length} parches`);
