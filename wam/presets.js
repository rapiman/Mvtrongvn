// LOS PRESETS DE MÜTRONGÜN (0.10.0, JP: presets «como en Wirwir: en la caja o en un archivo», y los de
// fábrica, «todos lo que se te ocurran y que hayamos logrado algo bueno»). Un preset es el mismo estado
// que guarda la caja (`getState`): los parámetros y, si hay, los tonos propios del editor de tonos.
//
// Dónde quedan, igual que en Wirwir (`rapiman/wam`, wirwir/presets.js):
// - de fábrica: los de abajo;
// - en un archivo .json que se baja y se sube (para guardarlo aparte o pasarlo);
// - en la caja de ritmos, si el anfitrión lo ofrece: `nodo.pz.presets()` → [{ nombre, datos }],
//   `nodo.pz.guardarPreset({ nombre, datos })` y `nodo.pz.borrarPreset(nombre)`. Fuera de Pizarrita no
//   están: queda solo el archivo. Nada se guarda en el navegador.
//
// Sin dependencias del navegador al importarlo.

export const FORMATO = 'pz-mutrongun-preset';

// Los de fábrica: el nombre (castellano, se traduce al mostrarlo) y los parámetros que cambian; los
// demás quedan como vienen. El tambor va por su nombre de parche (no por su lugar en la lista, que
// puede cambiar): `estadoDeFabrica` lo pasa al número.
const CROMATICO = 1;
export const FABRICA = [
  { nombre: 'Batería completa', valores: { modo: 0 } },
  { nombre: 'Kultrun físico, con lana', tambor: 'kultrun_fisico', valores: { modo: CROMATICO, lana: 1 } },
  { nombre: 'Kultrun físico, vara pelada', tambor: 'kultrun_fisico', valores: { modo: CROMATICO, lana: 0 } },
  { nombre: 'Kultrun físico, media lana', tambor: 'kultrun_fisico', valores: { modo: CROMATICO, lana: 0.5 } },
  { nombre: 'Kultrun físico, aflojado', tambor: 'kultrun_fisico', valores: { modo: CROMATICO, lana: 1, tension: -1 } },
  { nombre: 'Kultrun físico, estirado', tambor: 'kultrun_fisico', valores: { modo: CROMATICO, lana: 1, tension: 1 } },
  { nombre: 'Kultrun', tambor: 'kultrun', valores: { modo: CROMATICO } },
  { nombre: 'Kultrun viejo', tambor: 'kultrun_viejo', valores: { modo: CROMATICO } },
  { nombre: 'Tumba', tambor: 'tumba', valores: { modo: CROMATICO } },
  { nombre: 'Quinto', tambor: 'quinto', valores: { modo: CROMATICO } },
  { nombre: 'Bongo 2', tambor: 'bongo_2', valores: { modo: CROMATICO } },
  { nombre: 'Bombo tipo 808', tambor: 'bombo808', valores: { modo: CROMATICO } },
];

// Un preset de fábrica como estado: todos los parámetros en su valor de partida, con los del preset encima.
export function estadoDeFabrica(P, params, cromatico) {
  const parameterValues = {};
  for (const p of params) parameterValues[p.id] = { id: p.id, value: p.defecto, normalized: false };
  const valores = { ...(P.valores || {}) };
  if (P.tambor && cromatico) {
    const i = cromatico.indexOf(P.tambor);
    if (i >= 0) valores.parche = i;
  }
  for (const [id, value] of Object.entries(valores)) if (parameterValues[id]) parameterValues[id] = { id, value, normalized: false };
  return { parameterValues, tonos: {} };
}

export const empaquetar = (nombre, estado) => ({ formato: FORMATO, version: 1, nombre, estado });
export function desempaquetar(d) {
  if (!d || typeof d !== 'object' || d.formato !== FORMATO || !d.estado || typeof d.estado !== 'object') return null;
  return { nombre: typeof d.nombre === 'string' ? d.nombre : '', estado: d.estado };
}
