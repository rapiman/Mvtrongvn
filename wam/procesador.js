// EL PROCESADOR DE MÜTRONGÜN (hilo de audio). Va como texto con `mandarConFunciones` junto con
// `nucleoMutrongun` y los parches: tiene que bastarse solo.
//
// Recibe las notas por MIDI (`wam-midi`): 0x90 golpea (con su velocidad); 0x80 no hace nada (un
// tambor no se apaga al soltar la tecla); CC 120/123 calla todo.
export function procesadorMutrongun(moduleId, nucleo, datos) {
  const ambito = globalThis.webAudioModules.getModuleScope(moduleId);
  const { WamProcessor, WamParameterInfo } = ambito;
  const N = nucleo(datos);
  const ids = N.PARAMS.map((p) => p.id);

  class ProcesadorMutrongun extends WamProcessor {
    constructor(options) {
      super(options);
      this._t = N.crear(sampleRate);
      this._p = {};
      for (const p of N.PARAMS) this._p[p.id] = p.defecto;
    }

    _generateWamParameterInfo() {
      const info = {};
      for (const p of N.PARAMS) {
        info[p.id] = new WamParameterInfo(p.id, {
          type: p.tipo || 'float',
          label: p.nombre,
          defaultValue: p.defecto,
          minValue: p.min,
          maxValue: p.max,
          units: p.unidad || '',
          choices: p.opciones,
        });
      }
      return info;
    }

    // Los tonos propios (el editor de tonos de la carátula): los manda el nodo.
    async _onMessage(message) {
      const d = message.data;
      if (d && d.pz === 'tonos') {
        this._t.ponerTonos(d.tonos);
        return;
      }
      if (d && d.pz === 'probar') {
        this._t.probar(d.nombre, d.velocidad || 100, this._p);
        return;
      }
      return super._onMessage(message);
    }

    _onMidi(midi) {
      const b = midi && midi.bytes;
      if (!b) return;
      const tipo = b[0] & 0xf0;
      if (tipo === 0x90 && b[2] > 0) this._t.golpe(b[1], b[2], this._p);
      else if (tipo === 0xb0 && (b[1] === 120 || b[1] === 123)) this._t.callar();
    }

    _process(desde, hasta, inputs, outputs) {
      const sal = outputs[0];
      if (!sal || !sal.length) return;
      const I = this._parameterInterpolators;
      for (let k = 0; k < ids.length; k++) this._p[ids[k]] = I[ids[k]].values[desde];
      this._t.procesar(sal[0], sal[1] || sal[0], desde, hasta);
    }
  }

  try {
    registerProcessor(moduleId, ProcesadorMutrongun);
  } catch (e) {
    // ya estaba registrado
  }
}
