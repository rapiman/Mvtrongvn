// PRUEBA DEL TAMBOR EN JAVASCRIPT: los mismos golpes con `bin/tocar` (el C++) y con `nucleo.js`,
// comparados muestra a muestra. Si el JavaScript se aleja del C++, falla.
//
//   node wam/prueba.mjs          (desde la raíz del repo, con `bin/tocar` armado y `wam/parches.js` hecho)
import { execFileSync } from 'node:child_process';
import { readFileSync, mkdtempSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { nucleoMutrongun } from './nucleo.js';
import { DATOS } from './parches.js';

const FM = 44100;
const N = nucleoMutrongun(DATOS);
const tmp = mkdtempSync(join(tmpdir(), 'mvtrongvn-'));
let fallas = 0;

function leerWav(ruta) {
  const b = readFileSync(ruta);
  const n = (b.length - 44) / 2;
  const x = new Float64Array(n);
  for (let i = 0; i < n; i++) x[i] = b.readInt16LE(44 + 2 * i) / 32767;
  return x;
}

// Lo mismo que hace `tocar` con esos argumentos, pero con el JavaScript.
function tocarJS(parche, golpes, tension, dur, finos) {
  const P = DATOS.parches[parche];
  const total = Math.trunc(dur * FM);
  const x = new Float32Array(total);
  const t = N.crear(FM);
  for (let i = 0; i < total; i += 128) {
    for (const g of golpes) {
      const en = Math.trunc(g.cuando * FM);
      if (en >= i && en < i + 128) {
        const a = { volumen: 0.7, intensidad: 100 / 127, largo: 1, retumbo: -1, caida: 1, tension, ...finos, ...g.a };
        t.golpeCrudo(parche, g.nota === undefined ? P.raiz : g.nota, a);
      }
    }
    t.sumar(x, i, Math.min(total, i + 128));
  }
  return Float64Array.from(x, (v) => Math.round(Math.max(-1, Math.min(1, v)) * 32767) / 32767);
}

function caso(titulo, parche, args, golpes, tension = 0, dur = 2.5, finos = null) {
  const ruta = join(tmp, 'c.wav');
  execFileSync('./bin/tocar', [ruta, ...args, '--parche', parche, '--dur', String(dur), ...(tension ? ['--tension', String(tension)] : []), ...(finos ? ['--fino', Object.entries(finos).map(([c, v]) => `${c}=${v}`).join(',')] : [])], { stdio: 'pipe' });
  const c = leerWav(ruta);
  const j = tocarJS(parche, golpes, tension, dur, finos || {});
  let se = 0;
  let ss = 0;
  let peor = 0;
  for (let i = 0; i < c.length; i++) {
    const d = c[i] - j[i];
    se += d * d;
    ss += c[i] * c[i];
    peor = Math.max(peor, Math.abs(d) * 32767);
  }
  const db = 10 * Math.log10(se / ss + 1e-30);
  const bien = db < -80;
  if (!bien) fallas++;
  console.log(`${bien ? 'bien' : 'MAL '}  ${titulo}: diferencia ${db.toFixed(1)} dB (lo más lejos: ${peor.toFixed(0)} pasos de 16 bits)`);
}

caso('kultrun, un golpe', 'kultrun', [], [{ cuando: 0 }]);
caso('kultrun, suave y fuerte', 'kultrun', ['48:25@0', '48:127@0.7', '48:110@1.4'], [{ cuando: 0, nota: 48, a: { intensidad: 25 / 127 } }, { cuando: 0.7, nota: 48, a: { intensidad: 1 } }, { cuando: 1.4, nota: 48, a: { intensidad: 110 / 127 } }], 0, 3);
caso('kultrun, tensión -0,5 (medida)', 'kultrun', [], [{ cuando: 0 }], -0.5);
caso('kultrun, tensión 1 (medida)', 'kultrun', [], [{ cuando: 0 }], 1);
caso('kultrun, largo, retumbo y caída', 'kultrun', ['50:100:2:6:0.5@0'], [{ cuando: 0, nota: 50, a: { largo: 2, retumbo: 6, caida: 0.5 } }]);
caso('kultrun de 45 cm, tensión -0,7 (estimada)', 'kultrun_45', [], [{ cuando: 0 }], -0.7);
caso('tumba (con roce), en otra nota', 'tumba', ['50@0', '57:90@0.5'], [{ cuando: 0, nota: 50 }, { cuando: 0.5, nota: 57, a: { intensidad: 90 / 127 } }]);
caso('quinto, muchos golpes seguidos', 'quinto', Array.from({ length: 12 }, (_, i) => `60@${(i * 0.1).toFixed(1)}`), Array.from({ length: 12 }, (_, i) => ({ cuando: Number((i * 0.1).toFixed(1)), nota: 60 })));
caso('kultrun físico: el tono que se transforma, fuerte y con tensión', 'kultrun_fisico', ['48:120@0', '48:60@0.8'], [{ cuando: 0, nota: 48, a: { intensidad: 120 / 127 } }, { cuando: 0.8, nota: 48, a: { intensidad: 60 / 127 } }], 0.5);
caso('kultrun físico: la lana a medias (dos voces) y pelada', 'kultrun_fisico', ['48@0', '48:90@0.7'], [{ cuando: 0, nota: 48 }, { cuando: 0.7, nota: 48, a: { intensidad: 90 / 127 } }], 0.3, 2.5, { lana: 0.4 });
caso('kultrun físico: vara pelada', 'kultrun_fisico', [], [{ cuando: 0 }], 0, 2, { lana: 0 });
caso('el lugar: kultrun físico cerca del centro, con tensión', 'kultrun_fisico', ['48@0', '48:90@0.6'], [{ cuando: 0, nota: 48 }, { cuando: 0.6, nota: 48, a: { intensidad: 90 / 127 } }], 0.4, 2, { lugar: 0.1 });
caso('el lugar: tumba cerca del borde', 'tumba', [], [{ cuando: 0 }], 0, 2, { lugar: 0.92 });
// el cuenco (0.12.0): el golpe en la madera del borde
caso('el cuenco: en el borde, con lana', 'kultrun_fisico', ['48@0', '48:110@0.5'], [{ cuando: 0, nota: 48 }, { cuando: 0.5, nota: 48, a: { intensidad: 110 / 127 } }], 0, 1.5, { lugar: 1 });
caso('el cuenco: a medio camino, pelada a medias, otro cuenco y con tensión', 'kultrun_fisico', ['48@0', '48:80@0.6'], [{ cuando: 0, nota: 48 }, { cuando: 0.6, nota: 48, a: { intensidad: 80 / 127 } }], 0.4, 1.5, { lugar: 0.95, lana: 0.3, diametro: 55, alto: 0.37, fondo: 0.5, grosor: 2.2, madera: 3 });
caso('el cuenco: kultrun chico, fuera de la tabla', 'kultrun_fisico', [], [{ cuando: 0 }], 0, 1, { lugar: 1, lana: 0, diametro: 20, alto: 0.7, fondo: 0.2, grosor: 4, madera: 6 });
caso('kultrun viejo (de adentro)', 'kultrun_viejo', [], [{ cuando: 0 }]);
caso('bombo tipo 808 (de adentro)', 'bombo808', [], [{ cuando: 0 }]);
// los finos (0.6.0)
caso('finos: tamaño, caída y golpe', 'kultrun', ['48@0', '48:70@0.8'], [{ cuando: 0, nota: 48 }, { cuando: 0.8, nota: 48, a: { intensidad: 70 / 127 } }], 0, 2.5, { tamano: 1.2, caidaTiempo: 1.7, golpeDb: 4, golpeCaida: 0.6, subida: 3 });
caso('finos: cuerpo y fuerza, con tensión medida', 'kultrun', ['48:120:1:5@0', '48:40@0.9'], [{ cuando: 0, nota: 48, a: { intensidad: 120 / 127, retumbo: 5 } }, { cuando: 0.9, nota: 48, a: { intensidad: 40 / 127 } }], -0.4, 2.5, { corte: 1.3, brillo: -2.5, inclinacion: 0.6, sensibilidad: 1.6, saturar: 6 });
caso('finos: roce de la tumba', 'tumba', ['50@0', '55:110@0.6'], [{ cuando: 0, nota: 50 }, { cuando: 0.6, nota: 55, a: { intensidad: 110 / 127 } }], 0, 2, { roceDb: 5, roceCaida: 0.5, roceBanda: 1.4, sensibilidad: 0.5 });
caso('finos: estimada, más chico y oscuro', 'kultrun_45', [], [{ cuando: 0 }], 0.6, 2, { tamano: 0.8, brillo: -4, golpeDb: -3, subida: 0.4 });

rmSync(tmp, { recursive: true, force: true });
if (fallas) {
  console.log(`${fallas} caso(s) MAL`);
  process.exit(1);
}
console.log('todo bien');
