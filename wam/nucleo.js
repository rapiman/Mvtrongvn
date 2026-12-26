// MÜTRONGÜN EN JAVASCRIPT — el mismo tambor que `nucleo/mvtrongvn.hpp`, pasado a JavaScript para
// el WAM de Pizarrita (2026-12-01, JP: «pasarlo a javascript»). Las cuentas son las mismas, en el
// mismo orden: `prueba.mjs` compara muestra a muestra contra `bin/tocar`. Si se cambia el C++, se
// cambia acá igual (y al revés).
//
// Esta función se basta sola: va al hilo de audio como texto (ver `procesador.js`), y la carátula y
// la prueba la llaman directo. Recibe los parches (`parches.js`) y devuelve:
//   PARAMS     los parámetros del plugin
//   crear(fm)  el instrumento: { golpe(nota, velocidad, p), procesar(L, R, desde, hasta, p), callar() }
export function nucleoMutrongun(datos) {
  const PI = Math.PI;
  const PARCHES = datos.parches; // nombre → parche
  const CROMATICO = datos.cromatico; // los nombres que se eligen en la lista, en orden
  const BATERIA = datos.bateria; // los nombres de la batería, desde la nota BASE_BATERIA
  const BASE_BATERIA = datos.baseBateria;
  const CUENCO = datos.cuenco; // el cuenco calculado (como `cuenco_datos.hpp`)

  const PARAMS = [
    { id: 'modo', nombre: 'Modo', tipo: 'choice', opciones: ['Batería', 'Cromático'], min: 0, max: 1, defecto: 0 },
    { id: 'parche', nombre: 'Tambor', tipo: 'choice', opciones: CROMATICO.map((n) => PARCHES[n].nombre), min: 0, max: CROMATICO.length - 1, defecto: Math.max(0, CROMATICO.indexOf('kultrun')) },
    { id: 'tension', nombre: 'Tensión', min: -1, max: 1, defecto: 0, paso: 0.01, dec: 2 },
    { id: 'largo', nombre: 'Largo', min: 0.25, max: 4, defecto: 1, paso: 0.01, dec: 2, log: true },
    { id: 'caida', nombre: 'Caída de altura', min: 0, max: 2, defecto: 1, paso: 0.01, dec: 2 },
    { id: 'retumbo', nombre: 'Retumbo', min: -12, max: 12, defecto: 0, paso: 0.5, dec: 1, unidad: 'dB' },
    // LA LANA (0.9.0): de la vara pelada (0) a la vara con lana (1); suena en los tambores con «_sin_lana»
    { id: 'lana', nombre: 'Lana', min: 0, max: 1, defecto: 1, paso: 0.01, dec: 2 },
    // EL LUGAR DEL GOLPE (0.11.0): 0 = el centro, 1 = el borde del cuero; 0,65 = donde se golpearon los parches
    { id: 'lugar', nombre: 'Lugar', min: 0, max: 1, defecto: 0.65, paso: 0.01, dec: 2 },
    { id: 'volumen', nombre: 'Volumen', min: -24, max: 6, defecto: 0, paso: 0.5, dec: 1, unidad: 'dB' },
    // LOS FINOS (0.6.0), uno por campo de `Ajustes`; la carátula los reparte en carpetas
    { id: 'tamano', nombre: 'Tamaño', min: 0.5, max: 2, defecto: 1, paso: 0.01, dec: 2, log: true, carpeta: 'tamano' },
    { id: 'caidaTiempo', nombre: 'Duración de la caída', min: 0.25, max: 4, defecto: 1, paso: 0.01, dec: 2, log: true, carpeta: 'tamano' },
    { id: 'golpeDb', nombre: 'Nivel del golpe', min: -18, max: 12, defecto: 0, paso: 0.5, dec: 1, unidad: 'dB', carpeta: 'golpe' },
    { id: 'golpeCaida', nombre: 'Caída del golpe', min: 0.25, max: 4, defecto: 1, paso: 0.01, dec: 2, log: true, carpeta: 'golpe' },
    { id: 'subida', nombre: 'Subida', min: 0.25, max: 8, defecto: 1, paso: 0.01, dec: 2, log: true, carpeta: 'golpe' },
    { id: 'corte', nombre: 'Corte del retumbo', min: 0, max: 4, defecto: 0, paso: 0.01, dec: 2, carpeta: 'cuerpo' },
    { id: 'brillo', nombre: 'Brillo', min: -6, max: 6, defecto: 0, paso: 0.1, dec: 1, unidad: 'dB/oct', carpeta: 'cuerpo' },
    { id: 'inclinacion', nombre: 'Inclinación', min: -1, max: 2, defecto: 0, paso: 0.01, dec: 2, carpeta: 'cuerpo' },
    { id: 'sensibilidad', nombre: 'Sensibilidad', min: 0, max: 2, defecto: 1, paso: 0.01, dec: 2, carpeta: 'fuerza' },
    { id: 'saturar', nombre: 'Saturar', min: 0, max: 24, defecto: 0, paso: 0.5, dec: 1, unidad: 'dB', carpeta: 'fuerza' },
    { id: 'roceDb', nombre: 'Nivel del roce', min: -24, max: 12, defecto: 0, paso: 0.5, dec: 1, unidad: 'dB', carpeta: 'roce' },
    { id: 'roceCaida', nombre: 'Caída del roce', min: 0.25, max: 4, defecto: 1, paso: 0.01, dec: 2, log: true, carpeta: 'roce' },
    { id: 'roceBanda', nombre: 'Banda del roce', min: 0.5, max: 2, defecto: 1, paso: 0.01, dec: 2, log: true, carpeta: 'roce' },
    // EL CUENCO (0.12.0): solo en los tambores con madera calculada (el kultrun físico)
    { id: 'diametro', nombre: 'Diámetro', min: 20, max: 70, defecto: 40, paso: 1, dec: 0, unidad: 'cm', carpeta: 'cuenco' },
    { id: 'alto', nombre: 'Alto', min: 0.3, max: 0.6, defecto: 0.43, paso: 0.01, dec: 2, carpeta: 'cuenco' },
    { id: 'fondo', nombre: 'Fondo', min: 0.25, max: 0.6, defecto: 0.43, paso: 0.01, dec: 2, carpeta: 'cuenco' },
    { id: 'grosor', nombre: 'Grosor', min: 0.5, max: 3, defecto: 1.5, paso: 0.1, dec: 1, unidad: 'cm', carpeta: 'cuenco' },
    { id: 'madera', nombre: 'Madera', tipo: 'choice', opciones: CUENCO.maderas.map((m) => m[0]), min: 0, max: CUENCO.maderas.length - 1, defecto: 0, carpeta: 'cuenco' },
  ];

  // LOS FINOS, con los valores de partida de `Ajustes` (con estos suena igual que sin ellos)
  const FINOS = { tamano: 1, caidaTiempo: 1, golpeDb: 0, golpeCaida: 1, subida: 1, corte: 0, brillo: 0, inclinacion: 0, sensibilidad: 1, saturar: 0, roceDb: 0, roceCaida: 1, roceBanda: 1, lana: 1, lugar: -1, diametro: 40, alto: 0.43, fondo: 0.43, grosor: 1.5, madera: 0 };

  const SUBIDA = 18; // muestras
  const AHOGO = 1323; // muestras: 30 ms
  const MAX_VOCES = 8;
  const PASO = 16;
  const FIN_DESVIO = 0.002;
  const VOLUMEN = 0.7; // el de `Ajustes` en el C++

  // J_m(x) y el lugar del golpe (como `besselJ` y `porLugar` del C++)
  function besselJ(m, x) {
    const N = 128;
    let s = 0;
    for (let i = 0; i < N; i++) {
      const tau = (2.0 * PI * i) / N;
      s += Math.cos(m * tau - x * Math.sin(tau));
    }
    return s / N;
  }
  function porLugar(t, lugar, ref) {
    if (!(t.m >= 0) || !(lugar >= 0)) return 1.0;
    const l = lugar > 0.97 ? 0.97 : lugar;
    const b = Math.abs(besselJ(Math.trunc(t.m), t.z * ref));
    const a = Math.abs(besselJ(Math.trunc(t.m), t.z * l));
    const r = a / (b > 1e-3 ? b : 1e-3);
    return r > 2.0 ? 2.0 : r < 0.001 ? 0.001 : r;
  }

  // EL CUENCO (como `tonosCuenco` de `cuenco.hpp`): los tonos del golpe en la madera del borde y el nivel del cuero
  function ubicar(g, x) {
    const n = g.length;
    if (x <= g[0]) return [0, 0];
    if (x >= g[n - 1]) return [n - 2, 1];
    let i = 0;
    while (x > g[i + 1]) i++;
    return [i, (x - g[i]) / (g[i + 1] - g[i])];
  }
  function contactoVara(f, T) {
    const x = f * T, d = 1 - 4 * x * x;
    return Math.abs(d) > 1e-6 ? Math.abs(Math.cos(PI * x) / d) : PI / 4;
  }
  function tonosCuenco(diametro, alto, fondo, grosor, madera, vara) {
    const salida = [];
    const vr = vara === 2 ? CUENCO.varas.pelada : CUENCO.varas.lana;
    const nivelCuero = Math.pow(10.0, vr[0] / 20.0);
    const gw = Math.pow(10.0, vr[1] / 20.0), gh = Math.pow(10.0, vr[2] / 20.0);
    const T = vr[3];
    let m = Math.trunc(madera + 0.5);
    m = m < 0 ? 0 : m >= CUENCO.maderas.length ? CUENCO.maderas.length - 1 : m;
    const d = diametro > 5 ? diametro : 5;
    const escala = (40.0 / d) * CUENCO.maderas[m][1];
    const [ia, ta] = ubicar(CUENCO.altos, alto);
    const [jf, tf] = ubicar(CUENCO.fondos, fondo);
    const [kg, tg] = ubicar(CUENCO.grosores, grosor / 100.0);
    const NT = CUENCO.formas[0][0][0].length;
    for (let n = 0; n < NT; n++) {
      let hz = 0, a = 0;
      for (let c = 0; c < 8; c++) {
        const da = c & 1, df = (c >> 1) & 1, dg = (c >> 2) & 1;
        const p = (da ? ta : 1 - ta) * (df ? tf : 1 - tf) * (dg ? tg : 1 - tg);
        const t = CUENCO.formas[ia + da][jf + df][kg + dg][n];
        hz += p * t[0];
        a += p * t[1];
      }
      hz *= escala;
      if (a <= 0) continue;
      salida.push([hz, gw * a * contactoVara(hz, T), 27.3 * CUENCO.perdida * hz, CUENCO.formas[ia][jf][kg][n][2]]);
    }
    for (const t of vara === 2 ? CUENCO.agudos.pelada : CUENCO.agudos.lana) salida.push([(t[0] * 40.0) / d, gh * t[1], t[2], t[3]]);
    return { tonos: salida, nivelCuero };
  }

  // números al azar (xorshift de 32 bits, como `Azar`)
  function azar(semilla) {
    let s = semilla >>> 0;
    return () => {
      s = (s ^ (s << 13)) >>> 0;
      s = (s ^ (s >>> 17)) >>> 0;
      s = (s ^ (s << 5)) >>> 0;
      return s / 2147483648.0 - 1.0;
    };
  }

  // pasa banda de dos polos (como `PasaBanda`)
  function pasaBanda(bajo, alto, fm) {
    if (alto > 0.45 * fm) alto = 0.45 * fm;
    if (bajo < 10) bajo = 10;
    if (alto < bajo * 1.05) alto = bajo * 1.05;
    const f0 = Math.sqrt(bajo * alto);
    const q = f0 / (alto - bajo);
    const w = (2 * PI * f0) / fm;
    const al = Math.sin(w) / (2 * q);
    const a0 = 1 + al;
    const b0 = al / a0;
    const b2 = -al / a0;
    const a1 = (-2 * Math.cos(w)) / a0;
    const a2 = (1 - al) / a0;
    let z1 = 0;
    let z2 = 0;
    return (x) => {
      const y = b0 * x + z1;
      z1 = -a1 * y + z2;
      z2 = b2 * x - a2 * y;
      return y;
    };
  }

  // INTENSIDAD (como `Fuerza`): de la velocidad (0..1 = velocidad MIDI / 127) a lo que cambia
  function fuerzaDe(intensidad, sensibilidad = 1.0) {
    let v = 127.0 * (intensidad < 0 ? 0 : intensidad > 1 ? 1 : intensidad);
    if (sensibilidad !== 1.0) {
      v = 100.0 + (v - 100.0) * (sensibilidad > 0 ? sensibilidad : 0);
      v = v < 0 ? 0 : v > 127 ? 127 : v;
    }
    const f = v <= 100 ? (0.4 * v) / 100.0 : 0.4 + (0.6 * (v - 100.0)) / 27.0;
    const r = f / 0.4;
    return {
      r,
      cuerpo: r <= 1 ? Math.pow(r, 1.8) : Math.min(1.4, 1.0 + 0.4 * (r - 1.0)),
      arriba: r,
      caida: r < 0.5 ? 0 : r <= 1 ? (r - 0.5) / 0.5 : 1.0 + 0.53 * (r - 1.0),
      cola: f > 0.7 ? 1.0 + 2.0 * (f - 0.7) : 1.0,
      redondo: r < 1 ? 1.0 - r : 0,
    };
  }

  // TENSIÓN ESTIMADA (como `Tension`)
  function tensionDe(t) {
    t = t < -1 ? -1 : t > 1 ? 1 : t;
    if (t < 0) {
      const a = -t;
      return { semitonos: -11.9 * a, caida: Math.pow(5.0, a), tiempo: Math.pow(1.4, a), flojo: a, brillo: 0 };
    }
    return { semitonos: 2.3 * t, caida: Math.pow(0.8, t), tiempo: Math.pow(0.25, t), flojo: 0, brillo: t };
  }

  function crear(fm) {
    const voces = [];
    // LOS TONOS PROPIOS de esta instancia (el editor de tonos): nombre → { cuerpo, golpe }. El
    // parche que suena es el medido con esos tonos cambiados; sus afinaciones medidas quedan igual.
    let propios = {};
    const parcheDe = (nombre) => {
      const P = PARCHES[nombre];
      const x = propios[nombre];
      return P && x ? { ...P, cuerpo: x.cuerpo || P.cuerpo, golpe: x.golpe || P.golpe } : P;
    };

    // Un golpe del parche `P` (con sus afinaciones medidas `flojo` y `estirado`, si tiene) en la
    // nota `nota`. `a` = { volumen, intensidad, largo, retumbo, caida, tension }, como `Ajustes`.
    // LA LANA (como `Tambor::golpear`): con la vara pelada del tambor (`pelado`: { P, flojo, estirado }),
    // el golpe es una mezcla de los dos juegos, cada uno en su voz, de la misma potencia.
    function golpearConLana(P, flojo, estirado, pelado, nota, a0) {
      const l0 = a0.lana === undefined ? 1 : a0.lana;
      const l = l0 < 0 ? 0 : l0 > 1 ? 1 : l0;
      if (!pelado || l >= 1) return golpear(P, flojo, estirado, nota, a0, 1.0);
      const conLana = Math.sin((l * PI) / 2), pelada = Math.cos((l * PI) / 2);
      if (conLana > 1e-6) golpear(P, flojo, estirado, nota, a0, conLana);
      golpear(pelado.P, pelado.flojo, pelado.estirado, nota, pelado.a || a0, pelada);
    }
    const peladoDe = (nombre) =>
      PARCHES[nombre + '_sin_lana'] ? { P: parcheDe(nombre + '_sin_lana'), flojo: PARCHES[nombre + '_sin_lana_aflojado'] || null, estirado: PARCHES[nombre + '_sin_lana_estirado'] || null } : null;

    function golpear(P, flojo, estirado, nota, a0, peso = 1.0) {
      const a = { ...FINOS, ...a0 };
      let vivas = 0;
      for (const v of voces) if (v.ahogo === 0) vivas++;
      for (const v of voces) {
        if (vivas < MAX_VOCES) break;
        if (v.ahogo === 0) {
          v.ahogo = AHOGO;
          vivas--;
        }
      }
      const v = { nota, edad: 0, ahogo: 0, subida: SUBIDA, desvio: 0, baja: 0, transforma: false, muerta: false, volumen: 1, empuje: 1, saturar: false, ruido: 0, ruidoBaja: 0, filtro: null, azar: null, giros: [] };
      let k = Math.pow(2.0, (nota - P.raiz) / 12.0) / (a.tamano > 0.1 ? a.tamano : 0.1);
      // EL CUENCO (como el C++): el diámetro agranda el tambor; sobre Lugar 0,9 el golpe pasa a la madera
      const conCuenco = P.madera > 0;
      if (conCuenco) k *= 40.0 / (a.diametro > 5 ? a.diametro : 5);
      const b = conCuenco && a.lugar > 0.9 ? (a.lugar >= 1 ? 1.0 : (a.lugar - 0.9) / 0.1) : 0.0;
      const cu = b > 0 ? tonosCuenco(a.diametro, a.alto, a.fondo, a.grosor, a.madera, P.madera) : { tonos: [], nivelCuero: 1 };
      const enCuero = 1 - b + b * cu.nivelCuero, enGolpe = 1 - b;
      const tt = a.tension < -1 ? -1 : a.tension > 1 ? 1 : a.tension;
      const q = tt < 0 ? flojo : tt > 0 ? estirado : null;
      const mq = q ? Math.abs(tt) : 0;
      const te = tensionDe(q ? 0.0 : tt);
      const kt = Math.pow(2.0, te.semitonos / 12.0);
      const baseT = q ? Math.pow(P.base, 1.0 - mq) * Math.pow(q.base, mq) : P.base;
      const pesoP = Math.cos((mq * PI) / 2);
      const pesoQ = Math.sin((mq * PI) / 2);
      // (sin `retumbo`, el del parche; acá puede ser negativo: en el C++ un negativo es «el del parche»)
      const sinRet = a.retumbo === undefined || a.retumbo === null;
      const ret = Math.pow(10.0, (sinRet ? P.retumbo : a.retumbo) / 20.0);
      const largo = a.largo > 0.05 ? a.largo : 0.05;
      const fz = fuerzaDe(a.intensidad, a.sensibilidad);
      const fuerza = fz.r;
      const nivelTodo = fz.cuerpo;
      v.volumen = a.volumen * peso;
      const saturar = P.saturar + a.saturar;
      v.empuje = Math.pow(10.0, saturar / 20.0);
      v.saturar = saturar > 0.01;
      if (P.ruido.nivel > 0 && fuerza > 0) {
        v.ruido = P.ruido.nivel * nivelTodo * fuerza * pesoP;
        if (a.roceDb !== 0) v.ruido *= Math.pow(10.0, a.roceDb / 20.0);
        v.ruidoBaja = Math.exp(-(P.ruido.caida * a.roceCaida * k) / (8.685889638 * fm));
        v.filtro = pasaBanda(P.ruido.bajo * a.roceBanda * k, P.ruido.alto * a.roceBanda * k, fm);
        v.azar = azar(2463534242 + Math.trunc(voces.length * 7919 + nota * 104729));
        v.ruido *= enGolpe;
      }
      v.subida = SUBIDA + Math.trunc(fz.redondo * 110);
      {
        // la del parche (la lana deja la subida más blanda), mezclada con la de la otra afinación
        const sp = P.subida ?? 1, sq = q ? q.subida ?? 1 : 1;
        const ps = q ? (1 - mq) * sp + mq * sq : sp;
        if (ps !== 1.0) v.subida = Math.trunc(v.subida * ps + 1e-9); // (+1e-9, como el C++)
      }
      const caidaSt = q ? (1 - mq) * P.caidaSt + mq * q.caidaSt : P.caidaSt;
      const caidaMs = q ? (1 - mq) * P.caidaMs + mq * q.caidaMs : P.caidaMs;
      v.desvio = caidaSt * te.caida * (a.caida > 0 ? a.caida : 0) * fz.caida;
      const tau = ((caidaMs > 0.1 ? caidaMs : 0.1) * te.tiempo * (a.caidaTiempo > 0.05 ? a.caidaTiempo : 0.05) * 0.001 * fm) / k;
      v.baja = Math.exp(-PASO / tau);
      let refLugar = P.lugar === undefined ? 0.65 : P.lugar; // dónde se golpeó el parche que se está poniendo
      const poner = (t, nivelMedido, caida, esGolpe) => {
        const hz = baseT * t.razon * k * kt;
        const octavas = Math.log2(t.razon > 1 ? t.razon : 1);
        let nivel = nivelMedido * Math.pow(fuerza > 1e-6 ? fuerza : 1e-6, 0.4 * octavas);
        if (te.flojo > 0 && !esGolpe) {
          const l = Math.log2(t.razon > 0.1 ? t.razon : 0.1);
          const techo = Math.log2(1.6);
          let grave = (techo - l) / techo;
          grave = grave < 0 ? 0 : grave > 1.5 ? 1.5 : grave;
          nivel *= Math.pow(10.0, (-(14.0 * grave + 4.0 * octavas) * te.flojo) / 20.0);
          caida *= 1.0 + 1.2 * te.flojo;
        }
        if (te.brillo > 0 && !esGolpe) {
          const db = 3.0 * te.brillo * octavas;
          nivel *= Math.pow(10.0, (db > 12 ? 12 : db) / 20.0);
        }
        if (!esGolpe) {
          if (a.brillo !== 0) nivel *= Math.pow(10.0, (a.brillo * octavas) / 20.0);
          if (a.inclinacion !== 0) caida *= Math.pow(2.0, a.inclinacion * octavas);
        } else {
          if (a.golpeDb !== 0) nivel *= Math.pow(10.0, a.golpeDb / 20.0);
          if (a.golpeCaida !== 1.0) caida *= a.golpeCaida;
        }
        if (!esGolpe) nivel *= porLugar(t, a.lugar, refLugar);
        nivel *= esGolpe ? enGolpe : enCuero;
        if (hz >= 0.45 * fm || nivel <= 0) return;
        const w = (2.0 * PI * hz) / fm;
        const r = Math.exp(-(caida * k) / (8.685889638 * fm));
        // el tono que se transforma (como en el núcleo de C++)
        let sube = 0, subeBaja = 1;
        if (t.subeSt && !esGolpe) {
          sube = t.subeSt * (a.caida > 0 ? a.caida : 0) * fz.caida;
          const ts = ((t.subeMs > 0.1 ? t.subeMs : 0.1) * 0.001 * fm) / k;
          subeBaja = Math.exp(-PASO / ts);
          if (sube !== 0) v.transforma = true;
        }
        v.giros.push({ w, r, cr: r * Math.cos(w), ci: r * Math.sin(w), x: nivelTodo * nivel * Math.cos(t.fase), y: nivelTodo * nivel * Math.sin(t.fase), sube, subeBaja });
      };
      for (const t of P.cuerpo) poner(t, pesoP * t.nivel * (t.razon >= (a.corte > 0 ? a.corte : P.corte) ? ret : 1.0), (t.caida * fz.cola) / largo, false);
      if (q && pesoQ > 1e-6) {
        const retQ = Math.pow(10.0, (sinRet ? q.retumbo : a.retumbo) / 20.0);
        refLugar = q.lugar === undefined ? 0.65 : q.lugar;
        for (const t of q.cuerpo) poner(t, pesoQ * t.nivel * (t.razon >= (a.corte > 0 ? a.corte : q.corte) ? retQ : 1.0), (t.caida * fz.cola) / largo, false);
        for (const t of q.golpe) poner(t, pesoQ * t.nivel * fz.arriba, t.caida, true);
      }
      const duro = te.flojo + te.brillo;
      for (const t of P.golpe) {
        let nivel = pesoP * t.nivel * fz.arriba;
        let caida = t.caida;
        if (duro > 0) {
          const db = 2.0 * duro + 3.0 * duro * Math.log2(t.razon > 1 ? t.razon : 1);
          nivel *= Math.pow(10.0, (db > 9 ? 9 : db) / 20.0);
          caida *= 1.0 + duro;
        }
        poner(t, nivel, caida, true);
      }
      // la madera del borde: no sigue la tensión ni la caída de altura del cuero
      for (const [hz, nivel, caida, fase] of cu.tonos) {
        if (hz >= 0.45 * fm || nivel <= 0) continue;
        const w = (2.0 * PI * hz) / fm;
        const r = Math.exp(-caida / (8.685889638 * fm));
        v.giros.push({ w, r, cr: r * Math.cos(w), ci: r * Math.sin(w), x: nivelTodo * b * nivel * Math.cos(fase), y: nivelTodo * b * nivel * Math.sin(fase), sube: 0, subeBaja: 1, fijo: true });
      }
      if (duro > 0) v.subida = Math.trunc(v.subida * (1.0 - 0.6 * duro)) + 2;
      if (a.subida !== 1.0) {
        v.subida = Math.trunc(v.subida * (a.subida > 0 ? a.subida : 0));
        if (v.subida < 1) v.subida = 1;
      }
      voces.push(v);
    }

    // Suma de `desde` a `hasta` en `salida` (mono), como `Tambor::procesar`.
    function sumar(salida, desde, hasta) {
      for (const v of voces) {
        let energia = 0;
        const G = v.giros;
        for (let i = desde; i < hasta; i++) {
          if ((v.desvio > 0 || v.transforma) && v.edad % PASO === 0) {
            const sigue = v.desvio > FIN_DESVIO;
            const d = sigue ? v.desvio : 0.0;
            let quedan = false;
            for (const g of G) {
              if (g.fijo) continue;
              const s = Math.abs(g.sube) > FIN_DESVIO ? g.sube : 0.0;
              const f = d !== 0 || s !== 0 ? Math.pow(2.0, (d + s) / 12.0) : 1.0;
              g.cr = g.r * Math.cos(g.w * f);
              g.ci = g.r * Math.sin(g.w * f);
              if (s !== 0) {
                g.sube *= g.subeBaja;
                quedan = true;
              } else g.sube = 0;
            }
            v.desvio = sigue ? v.desvio * v.baja : 0;
            v.transforma = quedan;
          }
          let s = 0;
          for (const g of G) {
            s += g.y;
            const x = g.x * g.cr - g.y * g.ci;
            g.y = g.x * g.ci + g.y * g.cr;
            g.x = x;
          }
          if (v.ruido > 1e-7) {
            s += v.ruido * v.filtro(v.azar());
            v.ruido *= v.ruidoBaja;
          }
          if (v.saturar) s = Math.tanh(v.empuje * s) / Math.tanh(v.empuje);
          s *= v.volumen;
          if (v.edad < v.subida) s *= v.edad / v.subida;
          v.edad++;
          if (v.ahogo) {
            s *= v.ahogo / AHOGO;
            if (--v.ahogo === 0) {
              v.muerta = true;
              salida[i] += s;
              break;
            }
          }
          salida[i] += s;
        }
        for (const g of G) energia += g.x * g.x + g.y * g.y;
        if (energia < 1e-12 && v.ruido <= 1e-7) v.muerta = true;
      }
      for (let i = 0; i < voces.length; ) {
        if (voces[i].muerta) voces.splice(i, 1);
        else i++;
      }
    }

    // El parche que toca una nota, según el modo: en batería, cada nota desde BASE_BATERIA es un
    // tambor que suena en su propia nota; en cromático, el tambor elegido y la nota lo agranda o
    // lo achica (como `tocar`).
    function elegir(nota, p) {
      if (Math.round(p.modo) === 0) {
        const nombre = BATERIA[Math.round(nota) - BASE_BATERIA];
        if (!nombre) return null;
        const P = parcheDe(nombre);
        return { nombre, P, nota: P.raiz };
      }
      const nombre = CROMATICO[Math.max(0, Math.min(CROMATICO.length - 1, Math.round(p.parche)))];
      return { nombre, P: parcheDe(nombre), nota };
    }

    // De los parámetros del plugin a los `Ajustes` del golpe.
    function tocar(nombre, P, nota, velocidad, p) {
      const flojo = PARCHES[nombre + '_aflojado'] || null;
      const estirado = PARCHES[nombre + '_estirado'] || null;
      const a = {
        volumen: VOLUMEN * Math.pow(10, p.volumen / 20),
        intensidad: velocidad / 127,
        largo: p.largo,
        retumbo: P.retumbo + p.retumbo,
        caida: p.caida,
        tension: p.tension,
      };
      for (const k of Object.keys(FINOS)) if (p[k] !== undefined) a[k] = p[k];
      const pelado = peladoDe(nombre);
      if (pelado) pelado.a = { ...a, retumbo: pelado.P.retumbo + p.retumbo };  // su propio retumbo
      golpearConLana(P, flojo, estirado, pelado, nota, a);
    }

    return {
      // Una nota MIDI con su velocidad (1..127) y los parámetros de ahora.
      golpe(nota, velocidad, p) {
        const e = elegir(nota, p);
        if (e) tocar(e.nombre, e.P, e.nota, velocidad, p);
      },
      // Un golpe de un tambor dado por su nombre, en su nota (el «Probar» del editor de tonos).
      probar(nombre, velocidad, p) {
        const P = parcheDe(nombre);
        if (P) tocar(nombre, P, P.raiz, velocidad, p);
      },
      // Lo mismo que el C++, para la prueba: un golpe con los `Ajustes` dados.
      golpeCrudo(nombre, nota, a) {
        if (a.retumbo !== undefined && a.retumbo < 0) a = { ...a, retumbo: undefined };
        golpearConLana(PARCHES[nombre], PARCHES[nombre + '_aflojado'] || null, PARCHES[nombre + '_estirado'] || null, peladoDe(nombre), nota, a);
      },
      procesar(L, R, desde, hasta) {
        for (let i = desde; i < hasta; i++) L[i] = 0;
        sumar(L, desde, hasta);
        if (R && R !== L) for (let i = desde; i < hasta; i++) R[i] = L[i];
      },
      sumar,
      callar() {
        voces.length = 0;
      },
      cuantas: () => voces.length,
      // los tonos propios, todos de una vez (lo manda el nodo)
      ponerTonos(t) {
        propios = t && typeof t === 'object' ? t : {};
      },
    };
  }

  return { PARAMS, crear };
}
