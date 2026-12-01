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
import { crearCaratula } from './caratula.js';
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
    // LOS TONOS PROPIOS (el editor de tonos): nombre del parche → { cuerpo, golpe }, cambiados a
    // mano. Van en el estado y al hilo de audio; los parches medidos no se tocan.
    this.tonos = {};
  }

  ponerTonos(tonos) {
    this.tonos = tonos && typeof tonos === 'object' ? tonos : {};
    if (!this._destroyed) this.port.postMessage({ pz: 'tonos', tonos: this.tonos });
  }

  // Un golpe de un tambor (por su nombre) desde la carátula, con los parámetros de ahora.
  probar(nombre, velocidad = 100) {
    if (!this._destroyed) this.port.postMessage({ pz: 'probar', nombre, velocidad });
  }

  async getState() {
    const s = (await super.getState()) || {};
    return Object.keys(this.tonos).length ? { ...s, tonos: this.tonos } : s;
  }

  async setState(estado) {
    await super.setState(estado);
    if (estado && typeof estado === 'object') this.ponerTonos(estado.tonos || {});
  }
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
    return crearCaratula(this.audioNode, N.PARAMS, DATOS);
  }

  destroyGui(gui) {
    if (gui && gui._pzSoltar) gui._pzSoltar();
  }
}
