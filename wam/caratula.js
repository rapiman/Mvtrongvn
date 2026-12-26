// LA CARÁTULA DE MÜTRONGÜN (0.6.0, JP: «y los otros parámetros, los más complejos?» — «todas,
// carpetas»). Como la de Wirwir: arriba los botones de las carpetas; el gráfico (el espectro y
// los tonos del tambor) solo en Fácil y en Tonos:
//   Fácil   modo, tambor, tensión, largo, caída de altura, retumbo, volumen
//   Finos   en cajas: Golpe, Cuerpo, Tamaño y caída, Fuerza y Roce
//   Tonos   el editor: cada tono del tambor se arrastra (altura y nivel) y se le cambia la caída
//
// Usa lo común de los plugins propios (`rapiman/wam`: controles, espectros, idiomas).
import { v, coloresDe, numero, el, lienzo, perilla, elegidor } from '@comun/controles.js';
import { espectros, ejeFrecuencias } from '@comun/espectros.js';
import { t as tComun, idioma } from '@comun/idiomas.js';
import { FABRICA, estadoDeFabrica, empaquetar, desempaquetar } from './presets.js';

// «Golpe» en la tabla común es el de Wirwir (un disparo, «One-shot»); acá es el del palo en el cuero.
const t = (texto) => (texto === 'Golpe' && idioma() !== 'ES' ? tComun('Golpe del tambor') : tComun(texto));

// Los diámetros que se saben (cm), para mostrar el tamaño en cm. Kultrun: README (el de JP, 40 cm;
// los otros calculados de ese); el viejo, de unos 46 cm (lo recordó JP). Congas: la tabla del
// README en pulgadas (lo del medio del rango). Los bongos y la tumba larga no se saben.
const DIAMETROS = {
  kultrun: 40,
  kultrun_35: 35,
  kultrun_45: 45,
  kultrun_50: 50,
  kultrun_viejo: 46,
  kultrun_fisico: 40,
  supertumba: 14 * 2.54,
  tumba: 12.25 * 2.54,
  conga_3_2: 11.75 * 2.54,
  quinto: 11 * 2.54,
  requinto: 9.75 * 2.54,
  ricardo: 9 * 2.54,
};

// Lo que hace cada fino, en una línea (va bajo su carpeta).
const AYUDAS = {
  tamano: 'Más grande: más grave y todo más lento, como un tambor de otro diámetro.',
  caidaTiempo: 'Lo que tarda el golpe en bajar a su nota.',
  golpeDb: 'Los tonos del principio, los del palo contra el cuero.',
  golpeCaida: 'Más: el golpe se apaga antes y queda más seco.',
  subida: 'Más: el principio sube más despacio, más blando.',
  corte: 'Desde qué tono cuenta el retumbo (0 = el del parche; los medidos no traen: probar con 1,3).',
  brillo: 'Sube o baja los tonos de arriba del cuerpo, por octava.',
  inclinacion: 'Más: los tonos de arriba se apagan antes que los de abajo.',
  sensibilidad: 'Cuánto cambia el sonido con la velocidad: 0 = todos como el 100, 2 = el doble.',
  saturar: 'Empuja el sonido hasta que se aplasta (suma al del parche).',
  roceDb: 'El ruido corto del principio. Solo en los tambores que traen roce.',
  roceCaida: 'Más: el roce dura menos.',
  roceBanda: 'Más: el roce más agudo.',
  diametro: 'La boca del cuenco (y el cuero). Un kultrun más grande es más grave.',
  alto: 'El alto del cuenco, como parte del diámetro.',
  fondo: 'El fondo plano, como parte del diámetro.',
  grosor: 'La pared en la boca; engruesa hacia el fondo. Más gruesa: la madera más aguda.',
  madera: 'La madera del cuenco (valores estimados).',
};

// JP: «todas esas perillas pueden vivir en la misma carpeta, en subconjuntos como cajas»: los
// finos van juntos en «Finos», una caja por grupo.
const CARPETAS = [
  ['facil', 'Fácil'],
  ['finos', 'Finos'],
  ['cuenco', 'Cuenco'],
  ['tonos', 'Tonos'],
];
const CAJAS = [
  ['golpe', 'Golpe'],
  ['cuerpo', 'Cuerpo'],
  ['tamano', 'Tamaño y caída'],
  ['fuerza', 'Fuerza'],
  ['roce', 'Roce'],
];

const copia = (x) => JSON.parse(JSON.stringify(x));
const entre = (x, a, b) => Math.min(b, Math.max(a, x));
const dB = (x) => 20 * Math.log10(Math.max(1e-9, x));

const boton = (texto, alClic, titulo) => {
  const b = el('button', `font:inherit;font-size:11px;color:${v('tinta')};background:${v('pantalla')};border:1px solid ${v('borde')};padding:1px 6px;cursor:pointer;`, texto);
  b.type = 'button';
  if (titulo) b.title = titulo;
  b.addEventListener('click', alClic);
  return b;
};

function textoDe(p, x) {
  const dec = p.dec !== undefined ? p.dec : (p.paso || 1) < 1 ? 1 : 0;
  return `${numero(x, dec)}${p.unidad ? ` ${p.unidad}` : ''}`;
}

export async function crearCaratula(nodo, PARAMS, DATOS) {
  const leidos = await nodo.getParameterValues(false);
  const V = {};
  const porId = {};
  for (const p of PARAMS) {
    porId[p.id] = p;
    V[p.id] = leidos && leidos[p.id] ? Number(leidos[p.id].value) : p.defecto;
  }
  const mandar = (id, value) => {
    V[id] = value;
    void nodo.setParameterValues({ [id]: { id, value, normalized: false } });
    if (id === 'modo' || id === 'parche') alCambiarTambor();
  };
  const cromatico = () => Math.round(V.modo) === 1;
  const elegido = () => DATOS.cromatico[entre(Math.round(V.parche), 0, DATOS.cromatico.length - 1)];

  const caja = el(
    'div',
    `display:inline-flex;flex-direction:column;box-sizing:border-box;width:558px;user-select:none;` +
      `background:${v('fondo')};color:${v('tinta')};border:1px solid ${v('borde')};font:12px/1.3 var(--pzw-letra,system-ui,sans-serif);`,
  );
  const cabecera = el('div', `display:flex;flex-wrap:wrap;align-items:center;gap:3px;padding:6px 8px;border-bottom:1px solid ${v('borde')};`);
  cabecera.append(el('span', 'font-weight:bold;font-size:13px;margin-right:6px;', 'Mütrongün'));

  // --- LOS PRESETS (0.10.0): como en Wirwir. De fábrica, en un archivo o en la caja (si el anfitrión
  // lo ofrece: `nodo.pz`). Ver `presets.js`.
  const filaPresets = el('div', `display:flex;flex-wrap:wrap;align-items:center;gap:4px;padding:4px 8px;border-bottom:1px solid ${v('borde')};`);
  const estiloCampo = `font:inherit;font-size:11px;color:${v('tinta')};background:${v('pantalla')};border:1px solid ${v('borde')};padding:1px 4px;`;
  const selPreset = el('select', `${estiloCampo}max-width:230px;`);
  const nombrePreset = el('input', `${estiloCampo}width:120px;`);
  nombrePreset.placeholder = t('Nombre del preset');
  nombrePreset.addEventListener('keydown', (ev) => ev.stopPropagation());
  const avisoPreset = el('span', `color:${v('tinta2')};font-size:11px;`);
  const avisar = (texto) => {
    avisoPreset.textContent = texto;
    clearTimeout(avisar.reloj);
    avisar.reloj = setTimeout(() => (avisoPreset.textContent = ''), 4000);
  };
  const pz = nodo.pz || {};
  let enCaja = [];
  const leerCaja = async () => {
    if (typeof pz.presets !== 'function') return [];
    try {
      const l = await pz.presets();
      return Array.isArray(l) ? l.filter((x) => x && typeof x.nombre === 'string' && desempaquetar(x.datos)) : [];
    } catch {
      return [];
    }
  };
  const llenarPresets = async (elegido = '') => {
    enCaja = await leerCaja();
    const opcion = (valor, texto) => {
      const o = el('option', '', texto);
      o.value = valor;
      return o;
    };
    const fab = el('optgroup');
    fab.label = t('De fábrica');
    FABRICA.forEach((P, i) => fab.append(opcion(`f${i}`, t(P.nombre))));
    const grupos = [opcion('', `— ${t('Preset')} —`), fab];
    if (typeof pz.presets === 'function') {
      const enLa = el('optgroup');
      enLa.label = t('En la caja');
      for (const x of enCaja) enLa.append(opcion(`c:${x.nombre}`, x.nombre));
      grupos.push(enLa);
    }
    selPreset.replaceChildren(...grupos);
    selPreset.value = elegido;
  };
  // un estado encima de los valores de partida (un preset viejo puede no traer los parámetros nuevos)
  const aplicar = async (estado) => {
    const base = estadoDeFabrica({}, PARAMS, DATOS.cromatico);
    await nodo.setState({ ...estado, parameterValues: { ...base.parameterValues, ...(estado.parameterValues || {}) }, tonos: estado.tonos || {} });
  };
  selPreset.addEventListener('change', () => {
    const val = selPreset.value;
    if (!val) return;
    if (val.startsWith('f')) {
      const P = FABRICA[Number(val.slice(1))];
      if (P) void aplicar(estadoDeFabrica(P, PARAMS, DATOS.cromatico));
      nombrePreset.value = '';
    } else if (val.startsWith('c:')) {
      const x = enCaja.find((y) => `c:${y.nombre}` === val);
      const d = x && desempaquetar(x.datos);
      if (d) void aplicar(d.estado);
      nombrePreset.value = x ? x.nombre : '';
    }
  });
  const nombreOAvisar = () => {
    const nombre = nombrePreset.value.trim();
    if (!nombre) {
      nombrePreset.focus();
      avisar(t('Falta el nombre del preset'));
    }
    return nombre;
  };
  const enLaCaja = typeof pz.guardarPreset === 'function';
  const botonGuardar = boton(t('Guardar'), async () => {
    const nombre = nombreOAvisar();
    if (!nombre) return;
    const r = await pz.guardarPreset({ nombre, datos: empaquetar(nombre, await nodo.getState()) });
    if (r === false) return avisar(t('No se pudo guardar en la caja'));
    await llenarPresets(`c:${nombre}`);
    avisar(t('Guardado en la caja'));
  }, t('Guardar en la caja'));
  const botonBorrar = boton(t('Borrar'), async () => {
    const val = selPreset.value;
    if (!val.startsWith('c:') || typeof pz.borrarPreset !== 'function') return;
    await pz.borrarPreset(val.slice(2));
    await llenarPresets();
    nombrePreset.value = '';
  });
  const botonBajar = boton(t('Bajar'), async () => {
    const nombre = nombrePreset.value.trim() || 'Mütrongün';
    const blob = new Blob([JSON.stringify(empaquetar(nombre, await nodo.getState()), null, 1)], { type: 'application/json' });
    const a = el('a');
    a.href = URL.createObjectURL(blob);
    a.download = `${nombre.replace(/[\\/:*?"<>|]+/g, '_')}.json`;
    a.click();
    setTimeout(() => URL.revokeObjectURL(a.href), 2000);
  }, t('Bajar archivo'));
  const subida = el('input');
  subida.type = 'file';
  subida.accept = '.json,application/json';
  subida.style.display = 'none';
  subida.addEventListener('change', async () => {
    const f = subida.files && subida.files[0];
    subida.value = '';
    if (!f) return;
    let d = null;
    try {
      d = desempaquetar(JSON.parse(await f.text()));
    } catch {
      d = null;
    }
    if (!d) return avisar(t('Ese archivo no es un preset de Mütrongün'));
    await aplicar(d.estado);
    nombrePreset.value = d.nombre;
    selPreset.value = '';
  });
  const botonSubir = boton(t('Subir'), () => subida.click(), t('Subir archivo'));
  filaPresets.append(selPreset, nombrePreset, ...(enLaCaja ? [botonGuardar, botonBorrar] : []), botonBajar, botonSubir, subida, avisoPreset);
  void llenarPresets();

  const grafico = lienzo(536, 150);
  const marcoGrafico = el('div', 'padding:8px 10px 4px;');
  marcoGrafico.append(grafico.c);
  const W = grafico.ancho;
  const H = grafico.alto;
  const { X, FX } = ejeFrecuencias(W);

  // --- los controles, uno por parámetro
  const controles = {};
  const formatos = {
    tamano: (x) => {
      const d = cromatico() ? DIAMETROS[elegido()] : undefined;
      return d ? `${numero(d * x, 0)} cm` : `${numero(x * 100, 0)} %`;
    },
    corte: (x) => (x < 0.005 ? t('del parche') : numero(x, 2)),
  };
  for (const p of PARAMS) {
    if (p.tipo === 'choice') {
      const c = elegidor({ nombre: t(p.nombre), opciones: p.opciones.map((x) => t(x)), alCambiar: (i) => mandar(p.id, i) });
      c.poner(Math.round(V[p.id]));
      const celda = el('div', 'display:flex;flex-direction:column;align-items:center;gap:6px;min-width:0;grid-column:span 2;');
      celda.append(el('div', `color:${v('tinta2')};font-size:11px;white-space:nowrap;`, t(p.nombre)), c.el);
      controles[p.id] = { ...c, el: celda, poner: (x) => c.poner(Math.round(x)) };
    } else {
      const formato = formatos[p.id] || ((x) => textoDe(p, x));
      const c = perilla({ nombre: t(p.nombre), min: p.min, max: p.max, paso: p.paso || 1, log: !!p.log, porDefecto: p.defecto, formato, alCambiar: (x) => mandar(p.id, x) });
      c.poner(V[p.id]);
      controles[p.id] = c;
    }
  }

  const marco = (...hijos) => {
    const m = el('div', 'padding:4px 10px 10px;');
    m.append(...hijos);
    return m;
  };
  const conjunto = (nombre, ...hijos) => {
    const c = el('div', `border:1px solid ${v('borde')};border-radius:3px;padding:2px 8px 6px;min-width:0;margin-top:6px;`);
    if (nombre) c.append(el('div', `color:${v('tinta2')};font-size:11px;margin-bottom:2px;`, nombre));
    c.append(...hijos);
    return c;
  };
  // LOS FINOS: una caja por grupo, las perillas en fila; lo que hace cada una se lee abajo al
  // pasar el puntero (o al tomarla)
  const POR_DEFECTO_AYUDA = 'Pasar el puntero sobre una perilla para ver qué hace.';
  const ayudaFinos = el('div', `color:${v('tinta2')};font-size:11px;min-height:28px;margin-top:8px;`, t(POR_DEFECTO_AYUDA));
  const hojaFinos = () => {
    const rejilla = el('div', 'display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:0 8px;align-items:stretch;');
    for (const [k, nombre] of CAJAS) {
      const ps = PARAMS.filter((x) => x.carpeta === k);
      const fila = el('div', `display:grid;grid-template-columns:repeat(${ps.length},minmax(0,1fr));gap:4px;align-items:start;`);
      for (const p of ps) {
        const e = controles[p.id].el;
        const mostrar = () => (ayudaFinos.textContent = `${t(p.nombre)}: ${t(AYUDAS[p.id] || '')}`);
        e.title = t(AYUDAS[p.id] || '');
        e.addEventListener('pointerenter', mostrar);
        e.addEventListener('focusin', mostrar);
        e.addEventListener('pointerleave', () => (ayudaFinos.textContent = t(POR_DEFECTO_AYUDA)));
        fila.append(e);
      }
      const caja = conjunto(t(nombre), fila);
      if (k === 'roce') {
        // el roce, a todo el ancho: al lado, qué tambores lo traen
        caja.style.gridColumn = '1 / -1';
        fila.style.gridTemplateColumns = `repeat(${ps.length},72px) 1fr`;
        avisoRoce.style.marginTop = '0';
        avisoRoce.style.alignSelf = 'center';
        fila.append(avisoRoce);
      }
      rejilla.append(caja);
    }
    return [marco(rejilla, ayudaFinos)];
  };

  // --- la carpeta Roce dice qué tambores traen roce
  const avisoRoce = el('div', `color:${v('tinta2')};font-size:11px;margin-top:6px;`);
  const ponerAvisoRoce = () => {
    const con = DATOS.cromatico.filter((n) => DATOS.parches[n].ruido && DATOS.parches[n].ruido.nivel > 0);
    if (cromatico()) {
      const P = DATOS.parches[elegido()];
      avisoRoce.textContent = P.ruido && P.ruido.nivel > 0 ? `${t(P.nombre)}: ${t('trae roce')}.` : `${t(P.nombre)}: ${t('no trae roce')}. ${t('Traen roce')}: ${con.map((n) => t(DATOS.parches[n].nombre)).join(', ')}.`;
    } else avisoRoce.textContent = `${t('Traen roce')}: ${con.map((n) => t(DATOS.parches[n].nombre)).join(', ')}.`;
  };

  // --- EL EDITOR DE TONOS: el tambor que se edita (por defecto, el elegido), sus tonos en el
  // gráfico (el cuerpo grueso, el golpe fino) y el tono elegido con sus tres números.
  let tonos = copia(nodo.tonos || {});
  let editado = elegido();
  let sel = null; // { lista: 'cuerpo' | 'golpe', i }
  const tonosDe = (nombre) => {
    const P = DATOS.parches[nombre];
    const x = tonos[nombre];
    return { cuerpo: (x && x.cuerpo) || P.cuerpo, golpe: (x && x.golpe) || P.golpe };
  };
  const guardarTonos = () => nodo.ponerTonos(copia(tonos));
  const cambiarTono = (cambio) => {
    if (!sel) return;
    const P = DATOS.parches[editado];
    const propio = tonos[editado] || (tonos[editado] = { cuerpo: copia(P.cuerpo), golpe: copia(P.golpe) });
    Object.assign(propio[sel.lista][sel.i], cambio);
    guardarTonos();
    ponerNumeros();
  };
  const elegirEditado = elegidor({
    nombre: t('Tambor'),
    opciones: DATOS.cromatico.map((n) => t(DATOS.parches[n].nombre)),
    alCambiar: (i) => {
      editado = DATOS.cromatico[i];
      sel = null;
      ponerNumeros();
    },
  });
  const perRazon = perilla({ nombre: t('Altura'), min: 0.2, max: 40, paso: 0.001, log: true, porDefecto: 1, formato: (x) => `${numero(x, 3)}×`, alCambiar: (x) => cambiarTono({ razon: x }) });
  const perNivel = perilla({ nombre: t('Nivel'), min: -80, max: 6, paso: 0.5, porDefecto: -20, formato: (x) => `${numero(x, 1)} dB`, alCambiar: (x) => cambiarTono({ nivel: Math.pow(10, x / 20) }) });
  const perCaida = perilla({ nombre: t('Caída'), min: 5, max: 3000, paso: 0.5, log: true, porDefecto: 60, formato: (x) => `${numero(x, 0)} dB/s`, alCambiar: (x) => cambiarTono({ caida: x }) });
  const textoTono = el('div', `font-size:11px;color:${v('tinta2')};`);
  const ponerNumeros = () => {
    elegirEditado.poner(DATOS.cromatico.indexOf(editado));
    const T = tonosDe(editado);
    const x = sel && T[sel.lista][sel.i];
    for (const c of [perRazon, perNivel, perCaida]) c.el.style.opacity = x ? '1' : '0.4';
    if (!x) {
      textoTono.textContent = t('Clic en una raya del gráfico para elegir un tono; arrastrarla la mueve (de lado: la altura; arriba y abajo: el nivel).');
      return;
    }
    const P = DATOS.parches[editado];
    perRazon.poner(x.razon);
    perNivel.poner(dB(x.nivel));
    perCaida.poner(x.caida);
    textoTono.textContent = `${t(sel.lista === 'cuerpo' ? 'Cuerpo' : 'Golpe')} ${sel.i + 1}: ${numero(P.base * x.razon, 1)} Hz`;
  };
  const hojaTonos = () => {
    const arriba = el('div', 'display:flex;align-items:center;gap:6px;flex-wrap:wrap;');
    arriba.append(
      el('span', `color:${v('tinta2')};font-size:11px;`, t('Tambor')),
      elegirEditado.el,
      boton(t('Probar'), () => nodo.probar(editado), t('Un golpe de este tambor, con los parámetros de ahora')),
      boton(t('Restaurar este tambor'), () => {
        delete tonos[editado];
        guardarTonos();
        ponerNumeros();
      }),
      boton(t('Restaurar todos'), () => {
        tonos = {};
        guardarTonos();
        ponerNumeros();
      }),
    );
    const perillas = el('div', 'display:grid;grid-template-columns:repeat(3,72px) 1fr;gap:6px;align-items:center;');
    perillas.append(perRazon.el, perNivel.el, perCaida.el, textoTono);
    return [marco(conjunto('', arriba, perillas))];
  };

  // --- las carpetas
  const contenidos = {};
  const armar = {
    facil: () => {
      const fila = el('div', 'display:grid;grid-template-columns:repeat(9,minmax(0,1fr));gap:6px 4px;align-items:start;');
      for (const p of PARAMS.filter((x) => !x.carpeta)) fila.append(controles[p.id].el);
      return [marco(conjunto('', fila))];
    },
    finos: hojaFinos,
    // EL CUENCO (0.12.0): sus medidas; suena en el kultrun físico, con la perilla Lugar sobre 0,9
    cuenco: () => {
      const ps = PARAMS.filter((x) => x.carpeta === 'cuenco');
      const fila = el('div', `display:grid;grid-template-columns:repeat(${ps.length + 1},minmax(0,1fr));gap:4px;align-items:start;`);
      const ayuda = el('div', `color:${v('tinta2')};font-size:11px;min-height:28px;margin-top:8px;`, t('El kultrun físico, con sus medidas. La madera suena con la perilla Lugar sobre 0,9: en 1, el golpe es en el borde.'));
      for (const p of ps) {
        const e = controles[p.id].el;
        e.title = t(AYUDAS[p.id] || '');
        e.addEventListener('pointerenter', () => (ayuda.textContent = `${t(p.nombre)}: ${t(AYUDAS[p.id] || '')}`));
        fila.append(e);
      }
      return [marco(conjunto(t('Cuenco'), fila), ayuda)];
    },
    tonos: hojaTonos,
  };
  const ALTO_PAGINAS = 236;
  const ALTO_GRAFICO = 162; // el gráfico (150) con su margen
  const CON_GRAFICO = ['facil', 'tonos'];
  const paginas = el('div', `height:${ALTO_PAGINAS}px;overflow-y:auto;overflow-x:hidden;scrollbar-width:thin;`);
  let carpeta = 'facil';
  const botones = {};
  for (const [k, nombre] of CARPETAS) {
    const b = boton(t(nombre), () => ponerCarpeta(k));
    b.style.padding = '1px 5px';
    botones[k] = b;
    cabecera.append(b);
  }
  const ponerCarpeta = (k) => {
    carpeta = k;
    if (!contenidos[k]) contenidos[k] = armar[k]();
    if (k === 'tonos') ponerNumeros();
    if (k === 'finos') ponerAvisoRoce();
    paginas.replaceChildren(...contenidos[k]);
    paginas.scrollTop = 0;
    for (const [kk, b] of Object.entries(botones)) {
      b.style.fontWeight = kk === carpeta ? 'bold' : '';
      b.style.background = kk === carpeta ? v('acento') : v('pantalla');
    }
    grafico.c.style.cursor = k === 'tonos' ? 'crosshair' : '';
    // el gráfico solo donde sirve (JP: «el gráfico no debería estar en todas»): en Fácil y en Tonos;
    // en las otras, su lugar es para la carpeta (la carátula mide lo mismo)
    const conGrafico = CON_GRAFICO.includes(k);
    marcoGrafico.style.display = conGrafico ? '' : 'none';
    paginas.style.height = `${conGrafico ? ALTO_PAGINAS : ALTO_PAGINAS + ALTO_GRAFICO}px`;
  };
  // al cambiar de tambor: el tamaño en cm, el aviso del roce y, si no se está editando otro, el editor
  function alCambiarTambor() {
    controles.tamano.poner(V.tamano);
    ponerAvisoRoce();
    if (cromatico() && carpeta !== 'tonos') {
      editado = elegido();
      sel = null;
    }
  }
  caja.append(cabecera, filaPresets, marcoGrafico, paginas);
  ponerCarpeta('facil');

  // --- el gráfico: el espectro y los tonos del tambor (en Tonos, el que se edita)
  const nivelAlto = (nivel) => entre((1 + Math.log10(Math.max(1e-4, nivel)) / 4) * (H - 8), 3, H - 4);
  const altoNivel = (y) => Math.pow(10, 4 * (entre((H - y) / (H - 8), 0.001, 1.02) - 1));
  const queDibujar = () => (carpeta === 'tonos' ? editado : cromatico() ? elegido() : null);
  const esp = espectros(nodo);
  let C = coloresDe(caja);
  const pintar = () => {
    const g = grafico.g;
    g.fillStyle = C.pantalla;
    g.fillRect(0, 0, W, H);
    g.lineWidth = 1;
    g.font = '11px system-ui, sans-serif';
    g.textAlign = 'left';
    for (const f of [50, 100, 200, 500, 1000, 2000, 5000, 10000]) {
      const x = Math.round(X(f)) + 0.5;
      g.strokeStyle = C.traza;
      g.globalAlpha = f === 100 || f === 1000 || f === 10000 ? 0.9 : 0.45;
      g.beginPath();
      g.moveTo(x, 1);
      g.lineTo(x, H - 1);
      g.stroke();
    }
    g.globalAlpha = 1;
    g.fillStyle = C.tinta2;
    for (const [f, tx] of [[100, '100'], [1000, '1 k'], [10000, '10 k']]) g.fillText(tx, X(f) + 3, H - 4);
    if (esp) esp.dibujar(g, W, H, C, FX);
    const nombre = queDibujar();
    if (nombre) {
      const P = DATOS.parches[nombre];
      const T = tonosDe(nombre);
      const raya = (lista, i, color, ancho) => {
        const tn = T[lista][i];
        const x = Math.round(X(P.base * tn.razon)) + 0.5;
        if (x < 0 || x > W) return;
        const elegida = sel && carpeta === 'tonos' && sel.lista === lista && sel.i === i;
        g.strokeStyle = elegida ? C.tinta : color;
        g.lineWidth = elegida ? ancho + 1 : ancho;
        g.beginPath();
        g.moveTo(x, H);
        g.lineTo(x, H - nivelAlto(tn.nivel));
        g.stroke();
        if (elegida) {
          g.fillStyle = C.tinta;
          g.beginPath();
          g.arc(x, H - nivelAlto(tn.nivel), 3, 0, 2 * Math.PI);
          g.fill();
        }
      };
      g.globalAlpha = 0.6;
      T.golpe.forEach((_, i) => raya('golpe', i, C.tinta2, 1));
      g.globalAlpha = 1;
      T.cuerpo.forEach((_, i) => raya('cuerpo', i, C.acento, 2));
      g.lineWidth = 1;
      if (carpeta === 'tonos') {
        g.fillStyle = C.tinta2;
        g.textAlign = 'right';
        g.fillText(`${t(P.nombre)}${tonos[nombre] ? ` (${t('cambiado')})` : ''}`, W - 6, 13);
      }
    }
    g.strokeStyle = C.borde;
    g.strokeRect(0.5, 0.5, W - 1, H - 1);
  };

  // arrastrar los tonos (solo en la carpeta Tonos)
  let arrastre = null;
  const posicion = (ev) => {
    const r = grafico.c.getBoundingClientRect();
    return [((ev.clientX - r.left) / r.width) * W, ((ev.clientY - r.top) / r.height) * H];
  };
  grafico.c.addEventListener('pointerdown', (ev) => {
    if (carpeta !== 'tonos') return;
    const [x] = posicion(ev);
    const P = DATOS.parches[editado];
    const T = tonosDe(editado);
    let mejor = null;
    for (const lista of ['cuerpo', 'golpe'])
      T[lista].forEach((tn, i) => {
        const d = Math.abs(X(P.base * tn.razon) - x) + (lista === 'golpe' ? 1 : 0);
        if (d < 8 && (!mejor || d < mejor.d)) mejor = { lista, i, d };
      });
    sel = mejor ? { lista: mejor.lista, i: mejor.i } : null;
    ponerNumeros();
    if (!sel) return;
    arrastre = { id: ev.pointerId };
    grafico.c.setPointerCapture(ev.pointerId);
    ev.preventDefault();
  });
  grafico.c.addEventListener('pointermove', (ev) => {
    if (!arrastre || arrastre.id !== ev.pointerId || !sel) return;
    const [x, y] = posicion(ev);
    const P = DATOS.parches[editado];
    const cambio = { nivel: altoNivel(y) };
    if (!ev.shiftKey) cambio.razon = entre(FX(entre(x, 0, W)) / P.base, 0.2, 40);
    cambiarTono(cambio);
  });
  const soltarArrastre = () => (arrastre = null);
  grafico.c.addEventListener('pointerup', soltarArrastre);
  grafico.c.addEventListener('pointercancel', soltarArrastre);

  let cuadro = 0;
  let cuadros = 0;
  let visto = false;
  let reloj = 0;
  const soltar = () => {
    if (!cuadro && !reloj) return;
    cancelAnimationFrame(cuadro);
    clearInterval(reloj);
    cuadro = 0;
    reloj = 0;
    if (esp) esp.soltar();
  };
  const bucle = () => {
    if (caja.isConnected) visto = true;
    else if (visto) return soltar();
    if (cuadros++ % 60 === 0) C = coloresDe(caja);
    if (CON_GRAFICO.includes(carpeta)) pintar();
    cuadro = requestAnimationFrame(bucle);
  };
  // si los parámetros cambian por otro lado (un estado, una automatización), los controles se ponen al día
  reloj = setInterval(() => {
    if (esp) esp.recolgar();
    nodo.getParameterValues(false).then((vals) => {
      if (!vals || !reloj) return;
      let tambor = false;
      for (const p of PARAMS) {
        if (!vals[p.id] || controles[p.id].agarrada()) continue;
        const x = Number(vals[p.id].value);
        if (Math.abs(x - V[p.id]) < 1e-4) continue;
        V[p.id] = x;
        controles[p.id].poner(x);
        if (p.id === 'modo' || p.id === 'parche') tambor = true;
      }
      if (tambor) alCambiarTambor();
    });
    // y los tonos, si el estado los cambió
    if (!arrastre && JSON.stringify(nodo.tonos || {}) !== JSON.stringify(tonos)) {
      tonos = copia(nodo.tonos || {});
      ponerNumeros();
    }
  }, 500);
  cuadro = requestAnimationFrame(bucle);
  caja._pzSoltar = soltar;
  return caja;
}
