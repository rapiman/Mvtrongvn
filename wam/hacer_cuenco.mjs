// EL CUENCO (0.12.0): lee `parches/cuenco.tabla` (los tonos del cuenco del kultrun, calculados en
// `laboratorio/madera/`) para el JavaScript (`leerCuenco`, lo usa `hacer_parches.mjs`) y, corrido
// solo, escribe `nucleo/cuenco_datos.hpp` para el C++. Los dos núcleos leen así los mismos números.
//
//   node wam/hacer_cuenco.mjs
import { readFileSync, writeFileSync } from 'node:fs';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';

const AQUI = dirname(fileURLToPath(import.meta.url));
export const TABLA = join(AQUI, '..', 'parches', 'cuenco.tabla');

export function leerCuenco(texto = readFileSync(TABLA, 'utf8')) {
  const c = { altos: [], fondos: [], grosores: [], formas: [], agudos: {}, varas: {}, perdida: 0, maderas: [] };
  const formas = new Map();
  for (const linea of texto.split('\n')) {
    const sin = linea.replace(/#.*/, '').trim();
    if (!sin) continue;
    const t = sin.split(/\s+/);
    if (t[0] === 'formas') {
      const [a, f, g] = sin.slice(7).split('|').map((x) => x.trim().split(/\s+/).map(Number));
      Object.assign(c, { altos: a, fondos: f, grosores: g });
    } else if (t[0] === 'forma') {
      const n = Number(t[4]);
      const v = t.slice(5, 5 + 3 * n).map(Number);
      const tonos = [];
      for (let i = 0; i < n; i++) tonos.push([v[3 * i], v[3 * i + 1], v[3 * i + 2]]);
      formas.set(`${Number(t[1])} ${Number(t[2])} ${Number(t[3])}`, tonos);
    } else if (t[0] === 'agudos') {
      const n = Number(t[2]);
      const v = t.slice(3, 3 + 4 * n).map(Number);
      const tonos = [];
      for (let i = 0; i < n; i++) tonos.push([v[4 * i], v[4 * i + 1], v[4 * i + 2], v[4 * i + 3]]);
      c.agudos[t[1]] = tonos;
    } else if (t[0] === 'vara') c.varas[t[1]] = t.slice(2, 6).map(Number);
    else if (t[0] === 'perdida') c.perdida = Number(t[1]);
    else if (t[0] === 'madera') c.maderas.push([t[1], Number(t[2])]);
    else throw new Error(`cuenco.tabla: no se entiende «${sin.slice(0, 40)}»`);
  }
  // [alto][fondo][grosor] → tonos
  for (const a of c.altos) {
    const fa = [];
    for (const f of c.fondos) {
      const ff = [];
      for (const g of c.grosores) {
        const x = formas.get(`${a} ${f} ${g}`);
        if (!x) throw new Error(`cuenco.tabla: falta la forma ${a} ${f} ${g}`);
        ff.push(x);
      }
      fa.push(ff);
    }
    c.formas.push(fa);
  }
  return c;
}

function cpp(c) {
  const lista = (v) => v.map((x) => String(x)).join(', ');
  const NT = c.formas[0][0][0].length;
  const out = [];
  out.push('// HECHO POR `wam/hacer_cuenco.mjs` desde `parches/cuenco.tabla`: no editar a mano.');
  out.push('#pragma once');
  out.push('namespace mvtrongvn {');
  out.push('namespace cuenco_datos {');
  out.push(`constexpr int NA = ${c.altos.length}, NF = ${c.fondos.length}, NG = ${c.grosores.length}, NT = ${NT};`);
  out.push(`const double ALTOS[NA] = {${lista(c.altos)}};`);
  out.push(`const double FONDOS[NF] = {${lista(c.fondos)}};`);
  out.push(`const double GROSORES[NG] = {${lista(c.grosores)}};  // m`);
  out.push('// [alto][fondo][grosor][tono] = {Hz a 40 cm, nivel, fase}');
  out.push('const double FORMAS[NA][NF][NG][NT][3] = {');
  for (const fa of c.formas) {
    out.push(' {');
    for (const ff of fa) out.push('  {' + ff.map((tonos) => '{' + tonos.map((t) => `{${lista(t)}}`).join(',') + '}').join(',\n   ') + '},');
    out.push(' },');
  }
  out.push('};');
  for (const v of ['lana', 'pelada']) {
    const a = c.agudos[v];
    out.push(`constexpr int N_AGUDOS_${v.toUpperCase()} = ${a.length};`);
    out.push(`const double AGUDOS_${v.toUpperCase()}[N_AGUDOS_${v.toUpperCase()}][4] = {${a.map((t) => `{${lista(t)}}`).join(',')}};  // Hz a 40 cm, nivel, dB/s, fase`);
  }
  out.push(`const double VARAS[2][4] = {{${lista(c.varas.lana)}}, {${lista(c.varas.pelada)}}};  // con lana, pelada: dB cuero, cuenco, agudos; contacto (s)`);
  out.push(`constexpr double PERDIDA = ${c.perdida};`);
  out.push(`constexpr int N_MADERAS = ${c.maderas.length};`);
  out.push(`const double MADERAS[N_MADERAS] = {${lista(c.maderas.map((m) => m[1]))}};  // ${c.maderas.map((m) => m[0]).join(', ')}`);
  out.push('}  // namespace cuenco_datos');
  out.push('}  // namespace mvtrongvn');
  return out.join('\n') + '\n';
}

if (process.argv[1] && fileURLToPath(import.meta.url) === process.argv[1]) {
  const c = leerCuenco();
  writeFileSync(join(AQUI, '..', 'nucleo', 'cuenco_datos.hpp'), cpp(c));
  console.log(`cuenco_datos.hpp: ${c.altos.length * c.fondos.length * c.grosores.length} formas, ${c.maderas.length} maderas`);
}
