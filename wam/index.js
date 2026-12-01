// MÜTRONGÜN — plugin WAM 2.0 (2026-12-01). El tambor de `nucleo/mvtrongvn.hpp`, pasado a
// JavaScript (`nucleo.js`), con los parches de `parches/` (`parches.js`, lo arma `hacer_parches.mjs`).
//
// Vive en este repo (JP: todo Mütrongün en Mvtrongvn), pero usa lo común de los plugins propios
// de Pizarrita (`rapiman/wam`: la carátula simple, los controles, los idiomas, el tema): `armar.sh`
// lo toma de una copia de ese repo (`@comun/…`).
//
// Dos modos (JP: «las dos con un selector»): BATERÍA, cada nota desde la 36 es un tambor que suena
// en su propia nota; CROMÁTICO, el tambor elegido y la nota lo agranda o lo achica.
import { WebAudioModule, WamNode } from '@webaudiomodules/sdk';
import descriptor from './descriptor.json';
import { mandarConFunciones } from '@comun/hilo.js';
import { traducirInfo } from '@comun/idiomas.js';
import { caratulaSimple } from '@comun/caratulaSimple.js';
import { nucleoMutrongun } from './nucleo.js';
import { procesadorMutrongun } from './procesador.js';
import { DATOS } from './parches.js';

const N = nucleoMutrongun(DATOS);
const mandados = new WeakMap();

export class NodoMutrongun extends WamNode {
  async getParameterInfo(...ids) {
    return traducirInfo(await super.getParameterInfo(...ids));
  }

  static addModules(contexto, moduleId) {
    let p = mandados.get(contexto);
    if (!p) {
      p = (async () => {
        await super.addModules(contexto, moduleId);
        await mandarConFunciones(contexto.audioWorklet, procesadorMutrongun, moduleId, nucleoMutrongun, DATOS);
      })();
      mandados.set(contexto, p);
      p.catch(() => mandados.delete(contexto));
    }
    return p;
  }

  constructor(modulo) {
    super(modulo, { numberOfInputs: 0, numberOfOutputs: 1, outputChannelCount: [2] });
  }
}

// Encima del espectro, los tonos del tambor elegido (en el modo cromático): una raya por tono,
// en su altura y con su nivel, el cuerpo más marcado que el golpe.
function dibujar(g, { W, H, X, V, C }) {
  if (Math.round(V.modo) !== 1) return;
  const nombre = DATOS.cromatico[Math.round(V.parche)];
  const P = nombre && DATOS.parches[nombre];
  if (!P) return;
  const alto = (nivel) => Math.max(3, Math.min(H - 4, (1 + Math.log10(Math.max(1e-4, nivel)) / 4) * (H - 8)));
  const raya = (t, color, ancho) => {
    const x = Math.round(X(P.base * t.razon)) + 0.5;
    if (x < 0 || x > W) return;
    g.strokeStyle = color;
    g.lineWidth = ancho;
    g.beginPath();
    g.moveTo(x, H);
    g.lineTo(x, H - alto(t.nivel));
    g.stroke();
  };
  g.globalAlpha = 0.5;
  for (const t of P.golpe) raya(t, C.tinta2, 1);
  g.globalAlpha = 1;
  for (const t of P.cuerpo) raya(t, C.acento, 2);
  g.lineWidth = 1;
}

export default class Mutrongun extends WebAudioModule {
  async initialize(estado) {
    Object.assign(this._descriptor, descriptor);
    if (!this._audioNode) this.audioNode = await this.createAudioNode(estado);
    this.initialized = true;
    return this;
  }

  async createAudioNode(estado) {
    await NodoMutrongun.addModules(this.audioContext, this.moduleId);
    const nodo = new NodoMutrongun(this);
    await nodo._initialize();
    if (estado) await nodo.setState(estado);
    return nodo;
  }

  async createGui() {
    return caratulaSimple(this.audioNode, { titulo: 'Mütrongün', PARAMS: N.PARAMS, dibujar });
  }

  destroyGui(gui) {
    if (gui && gui._pzSoltar) gui._pzSoltar();
  }
}
