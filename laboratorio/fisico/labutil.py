# Lo común de las pruebas del laboratorio: correr la versión del modelo, tocarla y compararla con una grabación
import os, sys, shutil, subprocess, numpy as np
LAB = os.path.dirname(os.path.abspath(__file__))
from comparar_real import leer_inicio, bandas_senal, Breal, CEN, FM
Bsin = bandas_senal(leer_inicio('/tmp/lab/real_sinlana.wav'))  # la grabación sin tanta lana
ENV = dict(os.environ, PYTHONPATH=LAB); ENV.pop('PYTHONSAFEPATH', None)
def probar(nom, sigma, r0, tau, ref, **var):
    e = dict(ENV, **{k: str(v) for k, v in var.items()})
    r = subprocess.run(['python3', 'v6.py', str(sigma), str(r0), str(tau)], cwd=LAB, capture_output=True, text=True, timeout=800, env=e)
    if r.returncode: raise RuntimeError(r.stderr[-600:])
    shutil.copy(f'{LAB}/fisico_kultrun_v6.parche', f'/tmp/lab/{nom}.parche')
    subprocess.run(['/home/claude/mvtrongvn/bin/tocar', f'/tmp/lab/{nom}.wav', '--parche', f'/tmp/lab/{nom}.parche', '--dur', '2', '--normalizar'], capture_output=True)
    d = (bandas_senal(leer_inicio(f'/tmp/lab/{nom}.wav')) - ref)[:, 1:]
    return float(np.sqrt(np.mean(np.maximum(d, -40)**2))), d
