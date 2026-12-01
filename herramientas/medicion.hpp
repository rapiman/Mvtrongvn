// LA MEDICIÓN: de un golpe grabado a un parche. Es lo que hace `medir`, separado para que las
// pruebas lo puedan usar. Sin dependencias: lee el .wav, hace sus propias transformadas y sus
// propios mínimos cuadrados.
//
// Los pasos (los mismos con que se midió a mano el kultrun, 2026-11-29):
//  1. Recorta desde el golpe y normaliza al pico.
//  2. Busca los tonos del cuerpo en el espectro de 30 a 400 ms (los picos más fuertes, separados
//     al menos 8 Hz).
//  3. Mide cuánto cae cada uno por segundo, siguiéndolo en tramos de 120 ms.
//  4. La nota base: el tono que más suena al final.
//  5. Prueba caídas de altura (de 0 a 24 semitonos, de 3 a 60 ms) y se queda con la que mejor calza
//     en los primeros 80 ms.
//  6. Con esa caída, saca el nivel y la fase de cada tono por mínimos cuadrados (primeros 500 ms).
//  7. El golpe: a lo que sobra en los primeros 250 ms le va sacando tonos cortos uno por uno
//     (hasta 40), mientras sigan explicando algo.
//  8. El roce: lo que todavía sobra se toma como ruido; se mide su nivel, su caída y su banda.
//  9. Comprueba: toca el parche con el mismo núcleo del instrumento y lo compara con la grabación.
#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include "../nucleo/mvtrongvn.hpp"

namespace mvtrongvn {
namespace medicion {

struct Audio {
  std::vector<double> x;
  double fm = 0;
};

// Lee un .wav PCM de 16, 24 o 32 bits, o flotante de 32; si es estéreo, lo junta en uno.
inline bool leerWav(const std::string& ruta, Audio& a, std::string& error) {
  std::ifstream f(ruta, std::ios::binary);
  if (!f) {
    error = "no se pudo abrir " + ruta;
    return false;
  }
  std::vector<char> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  auto u16 = [&](size_t i) { return static_cast<uint32_t>(static_cast<uint8_t>(d[i])) | (static_cast<uint32_t>(static_cast<uint8_t>(d[i + 1])) << 8); };
  auto u32 = [&](size_t i) { return u16(i) | (u16(i + 2) << 16); };
  if (d.size() < 12 || std::memcmp(d.data(), "RIFF", 4) || std::memcmp(d.data() + 8, "WAVE", 4)) {
    error = ruta + " no es un .wav";
    return false;
  }
  uint32_t formato = 0, canales = 0, bits = 0, fm = 0;
  size_t i = 12, datos = 0, largo = 0;
  while (i + 8 <= d.size()) {
    const uint32_t tam = u32(i + 4);
    if (!std::memcmp(d.data() + i, "fmt ", 4) && i + 24 <= d.size()) {
      formato = u16(i + 8);
      canales = u16(i + 10);
      fm = u32(i + 12);
      bits = u16(i + 22);
      if (formato == 0xFFFE && tam >= 40 && i + 34 <= d.size()) formato = u16(i + 32);
    } else if (!std::memcmp(d.data() + i, "data", 4)) {
      datos = i + 8;
      largo = std::min<size_t>(tam, d.size() - datos);
    }
    i += 8 + static_cast<size_t>(tam) + (tam & 1);
  }
  if (!datos || !canales || !fm) {
    error = ruta + ": al .wav le falta «fmt» o «data»";
    return false;
  }
  if (!((formato == 1 && (bits == 16 || bits == 24 || bits == 32)) || (formato == 3 && bits == 32))) {
    error = ruta + ": formato no soportado (sirve PCM de 16, 24 o 32 bits, o flotante de 32)";
    return false;
  }
  const size_t bps = bits / 8, marcos = largo / (bps * canales);
  a.fm = fm;
  a.x.assign(marcos, 0.0);
  for (size_t m = 0; m < marcos; m++) {
    double s = 0;
    for (uint32_t c = 0; c < canales; c++) {
      const size_t p = datos + (m * canales + c) * bps;
      double v;
      if (formato == 3) {
        float fl;
        std::memcpy(&fl, d.data() + p, 4);
        v = fl;
      } else if (bits == 16) {
        v = static_cast<int16_t>(u16(p)) / 32768.0;
      } else if (bits == 24) {
        const uint32_t t = (static_cast<uint32_t>(static_cast<uint8_t>(d[p])) << 8) | (static_cast<uint32_t>(static_cast<uint8_t>(d[p + 1])) << 16) |
                           (static_cast<uint32_t>(static_cast<uint8_t>(d[p + 2])) << 24);
        v = static_cast<int32_t>(t) / 2147483648.0;
      } else {
        v = static_cast<int32_t>(u32(p)) / 2147483648.0;
      }
      s += v;
    }
    a.x[m] = s / canales;
  }
  return true;
}

inline void fft(std::vector<std::complex<double>>& a) {
  const size_t n = a.size();
  for (size_t i = 1, j = 0; i < n; i++) {
    size_t bit = n >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) std::swap(a[i], a[j]);
  }
  for (size_t len = 2; len <= n; len <<= 1) {
    const double ang = -2 * PI / static_cast<double>(len);
    for (size_t i = 0; i < n; i += len)
      for (size_t j = 0; j < len / 2; j++) {
        const std::complex<double> w(std::cos(ang * j), std::sin(ang * j));
        const auto u = a[i + j], v = a[i + j + len / 2] * w;
        a[i + j] = u + v;
        a[i + j + len / 2] = u - v;
      }
  }
}

// Magnitud del espectro de x[desde, hasta) con ventana Hann, rellenado a n puntos (potencia de 2).
inline std::vector<double> espectro(const std::vector<double>& x, size_t desde, size_t hasta, size_t n) {
  std::vector<std::complex<double>> a(n);
  const size_t L = hasta - desde;
  for (size_t i = 0; i < L && i < n; i++) a[i] = x[desde + i] * (0.5 - 0.5 * std::cos(2 * PI * i / static_cast<double>(L - 1)));
  fft(a);
  std::vector<double> m(n / 2 + 1);
  for (size_t i = 0; i <= n / 2; i++) m[i] = std::abs(a[i]);
  return m;
}

// Mínimos cuadrados: y ≈ Σ c_i·A_i (cada columna con n muestras). Ecuaciones normales y Cholesky.
inline std::vector<double> minimos(const std::vector<std::vector<double>>& A, const double* y, size_t n) {
  const size_t k = A.size();
  std::vector<double> M(k * k, 0), b(k, 0);
  for (size_t i = 0; i < k; i++) {
    for (size_t j = i; j < k; j++) {
      double s = 0;
      const double *p = A[i].data(), *q = A[j].data();
      for (size_t t = 0; t < n; t++) s += p[t] * q[t];
      M[i * k + j] = M[j * k + i] = s;
    }
    double s = 0;
    for (size_t t = 0; t < n; t++) s += A[i][t] * y[t];
    b[i] = s;
  }
  double tr = 0;
  for (size_t i = 0; i < k; i++) tr += M[i * k + i];
  for (size_t i = 0; i < k; i++) M[i * k + i] += 1e-9 * tr / static_cast<double>(k) + 1e-300;
  for (size_t j = 0; j < k; j++) {
    double s = M[j * k + j];
    for (size_t p = 0; p < j; p++) s -= M[j * k + p] * M[j * k + p];
    s = s > 1e-300 ? std::sqrt(s) : 1e-150;
    M[j * k + j] = s;
    for (size_t i = j + 1; i < k; i++) {
      double t = M[i * k + j];
      for (size_t p = 0; p < j; p++) t -= M[i * k + p] * M[j * k + p];
      M[i * k + j] = t / s;
    }
  }
  std::vector<double> z(k), c(k);
  for (size_t i = 0; i < k; i++) {
    double s = b[i];
    for (size_t p = 0; p < i; p++) s -= M[i * k + p] * z[p];
    z[i] = s / M[i * k + i];
  }
  for (size_t i = k; i-- > 0;) {
    double s = z[i];
    for (size_t p = i + 1; p < k; p++) s -= M[p * k + i] * c[p];
    c[i] = s / M[i * k + i];
  }
  return c;
}

// Cuánto ha girado, en segundos «a la altura de la nota», cada muestra con la caída de altura
// (st semitonos que bajan con constante ms): la fase de un tono de f Hz es 2π·f·I[i].
inline std::vector<double> integralAltura(size_t n, double fm, double st, double ms) {
  std::vector<double> I(n);
  const double tau = std::max(ms, 0.1) * 1e-3;
  double acc = 0;
  for (size_t i = 0; i < n; i++) {
    I[i] = acc;
    acc += std::pow(2.0, st * std::exp(-(i / fm) / tau) / 12.0) / fm;
  }
  return I;
}

inline double energia(const double* x, size_t n) {
  double e = 0;
  for (size_t i = 0; i < n; i++) e += x[i] * x[i];
  return e;
}

// Error relativo (dB) entre a y b en n muestras, con la mejor ganancia para a.
inline double calce(const std::vector<double>& a, const std::vector<double>& b, size_t n) {
  n = std::min({n, a.size(), b.size()});
  double ab = 0, aa = 0;
  for (size_t i = 0; i < n; i++) {
    ab += a[i] * b[i];
    aa += a[i] * a[i];
  }
  const double g = aa > 0 ? ab / aa : 0;
  double e = 0;
  for (size_t i = 0; i < n; i++) e += (g * a[i] - b[i]) * (g * a[i] - b[i]);
  return 10 * std::log10(e / std::max(energia(b.data(), n), 1e-30) + 1e-30);
}

// Toca un golpe del parche (la intensidad de como se midió, sin retumbo agregado, volumen 1) y devuelve n muestras.
inline std::vector<double> tocarParche(const Parche& p, double fm, size_t n, bool conRuido = true) {
  Parche q = p;
  if (!conRuido) q.ruido.nivel = 0;
  Tambor t(fm, q);
  Ajustes a;
  a.volumen = 1;
  t.golpear(q.raiz, a);
  std::vector<float> f(n, 0.0f);
  for (size_t i = 0; i < n; i += 256) t.procesar(f.data() + i, static_cast<int>(std::min<size_t>(256, n - i)));
  return std::vector<double>(f.begin(), f.end());
}

struct Opciones {
  int tonos = 12;          // tonos del cuerpo
  int golpe = 40;          // tonos del golpe, como mucho
  double seg = 2.0;        // cuánto de la grabación se mira
  double minHz = 30, maxHz = 6000;
  bool ruido = true;       // medir el roce
  bool golpeRapido = false; // los tonos del golpe se apagan más rápido que el cuerpo
  int agudos = 0;           // tonos del golpe por octava sobre el cuerpo (0 = no)
  double corte = 99, retumbo = 0;
};

struct Informe {
  double caidaMejora = 0;     // dB que gana la caída de altura (en los primeros 80 ms)
  double cuerpo80 = 0;        // lo que no explica el cuerpo (dB, primeros 80 ms)
  double golpe80 = 0;         // lo que no explican cuerpo y golpe
  double calce80 = 0, calce500 = 0;  // el parche tocado contra la grabación, sin el ruido (que es al azar)
  double duracion = 0;
};

inline bool medir(const Audio& entrada, const Opciones& o, Parche& p, Informe& inf, std::string& error) {
  const double fm = entrada.fm;
  const auto& X = entrada.x;
  // 1. recortar desde el golpe y normalizar
  double pico = 0;
  for (double v : X) pico = std::max(pico, std::fabs(v));
  if (pico <= 0) {
    error = "la grabación está en silencio";
    return false;
  }
  size_t i0 = 0;
  while (i0 < X.size() && std::fabs(X[i0]) < 0.02 * pico) i0++;
  i0 = i0 > 3 ? i0 - 3 : 0;
  const size_t n = std::min(X.size() - i0, static_cast<size_t>(o.seg * fm));
  if (n < static_cast<size_t>(0.05 * fm)) {
    error = "el golpe dura menos de 50 ms";
    return false;
  }
  std::vector<double> x(X.begin() + static_cast<long>(i0), X.begin() + static_cast<long>(i0 + n));
  double pk = 0;
  for (double v : x) pk = std::max(pk, std::fabs(v));
  for (double& v : x) v /= pk;
  const double dur = n / fm;
  inf.duracion = dur;
  const double tope = std::min(o.maxHz, 0.45 * fm);

  // 2. los tonos del cuerpo
  double a0 = 0.03, b0 = std::min(0.4, dur - 0.01);
  if (b0 - a0 < 0.08) a0 = 0;
  const size_t N = 1u << 17;
  const double df = fm / N;
  const auto S = espectro(x, static_cast<size_t>(a0 * fm), static_cast<size_t>(b0 * fm), N);
  const size_t lo = std::max<size_t>(2, static_cast<size_t>(o.minHz / df)), hi = std::min(static_cast<size_t>(tope / df), S.size() - 3);
  double smax = 0;
  for (size_t i = lo; i <= hi; i++) smax = std::max(smax, S[i]);
  const long w = std::max(1L, static_cast<long>(4.0 / df));
  struct Pico {
    double hz, mag;
  };
  std::vector<Pico> picos;
  for (size_t i = lo + w; i + w <= hi; i++) {
    if (S[i] < smax * std::pow(10.0, -35 / 20.0)) continue;
    bool es = true;
    for (long j = 1; j <= w && es; j++)
      if (S[i - j] > S[i] || S[i + j] > S[i]) es = false;
    if (!es) continue;
    const double l = std::log(S[i - 1] + 1e-30), c = std::log(S[i]), r = std::log(S[i + 1] + 1e-30);
    double d = 0.5 * (l - r) / (l - 2 * c + r);
    if (!std::isfinite(d) || std::fabs(d) > 1) d = 0;
    picos.push_back({(i + d) * df, S[i]});
  }
  std::sort(picos.begin(), picos.end(), [](const Pico& u, const Pico& v) { return u.mag > v.mag; });
  std::vector<double> hz;
  for (const auto& q : picos) {
    if (static_cast<int>(hz.size()) >= o.tonos) break;
    bool lejos = true;
    for (double h : hz)
      if (std::fabs(h - q.hz) < 8) lejos = false;
    if (lejos) hz.push_back(q.hz);
  }
  if (hz.empty()) {
    error = "no se encontraron tonos";
    return false;
  }
  std::sort(hz.begin(), hz.end());
  const size_t K = hz.size();

  // 3. cuánto cae cada tono por segundo
  auto amplitudEn = [&](double f, size_t desde, size_t L) {
    double re = 0, im = 0;
    const double paso = 2 * PI * f / fm;
    for (size_t i = 0; i < L; i++) {
      const double v = x[desde + i] * (0.5 - 0.5 * std::cos(2 * PI * i / static_cast<double>(L - 1)));
      re += v * std::cos(paso * i);
      im -= v * std::sin(paso * i);
    }
    return std::hypot(re, im);
  };
  const size_t L = std::max<size_t>(64, std::min(static_cast<size_t>(0.12 * fm), n / 3));
  const size_t hop = std::max<size_t>(1, static_cast<size_t>(0.01 * fm));
  std::vector<double> caidas(K, 300);
  for (size_t k = 0; k < K; k++) {
    std::vector<double> t, db;
    for (size_t d = 0; d + L <= n; d += hop) {
      t.push_back((d + L / 2.0) / fm);
      db.push_back(20 * std::log10(amplitudEn(hz[k], d, L) + 1e-12));
    }
    if (t.size() < 3) continue;
    const size_t m = static_cast<size_t>(std::max_element(db.begin(), db.end()) - db.begin());
    size_t f = m;
    while (f + 1 < db.size() && db[f + 1] > db[m] - 45) f++;
    if (f - m < 2) continue;
    double st = 0, sd = 0, stt = 0, std_ = 0;
    const double cnt = static_cast<double>(f - m + 1);
    for (size_t j = m; j <= f; j++) {
      st += t[j];
      sd += db[j];
      stt += t[j] * t[j];
      std_ += t[j] * db[j];
    }
    const double pend = (cnt * std_ - st * sd) / (cnt * stt - st * st);
    if (std::isfinite(pend)) caidas[k] = std::min(3000.0, std::max(3.0, -pend));
  }

  // 4. la nota base: el tono que más suena al final (entre los que están a menos de 20 dB del más
  // fuerte, para que un zumbido de la grabación que dura más no se lleve la nota)
  const size_t dCola = static_cast<size_t>(std::min(0.3, 0.6 * dur) * fm);
  const size_t lCola = std::max<size_t>(64, std::min(n - dCola, static_cast<size_t>(0.25 * fm)));
  size_t kb = 0;
  double mejor = -1;
  double fuerte = 0;
  std::vector<double> magK(K);
  for (size_t k = 0; k < K; k++) {
    magK[k] = amplitudEn(hz[k], static_cast<size_t>(a0 * fm), std::min(static_cast<size_t>((b0 - a0) * fm), n - static_cast<size_t>(a0 * fm)));
    fuerte = std::max(fuerte, magK[k]);
  }
  for (size_t k = 0; k < K; k++) {
    if (magK[k] < 0.1 * fuerte) continue;
    const double am = amplitudEn(hz[k], dCola, std::min(lCola, n - dCola));
    if (am > mejor) {
      mejor = am;
      kb = k;
    }
  }
  const double base = hz[kb];

  // 5 y 6. la caída de altura, y el nivel y la fase de cada tono
  const size_t nb = std::min(n, static_cast<size_t>(0.5 * fm)), n80 = std::min(nb, static_cast<size_t>(0.08 * fm));
  std::vector<std::vector<double>> A(2 * K, std::vector<double>(nb));
  auto armar = [&](const std::vector<double>& I) {
    for (size_t k = 0; k < K; k++)
      for (size_t i = 0; i < nb; i++) {
        const double e = std::exp(-(i / fm) * caidas[k] / 8.685889638), ph = 2 * PI * hz[k] * I[i];
        A[2 * k][i] = e * std::sin(ph);
        A[2 * k + 1][i] = e * std::cos(ph);
      }
  };
  auto residuo = [&](const std::vector<double>& c, std::vector<double>& r) {
    r.assign(x.begin(), x.begin() + static_cast<long>(nb));
    for (size_t j = 0; j < A.size(); j++)
      for (size_t i = 0; i < nb; i++) r[i] -= c[j] * A[j][i];
  };
  const double sts[] = {0, 0.125, 0.25, 0.5, 1, 2, 3, 4, 6, 9, 12, 18, 24};
  const double mss[] = {3, 6, 10, 15, 20, 30, 45, 60};
  double eMejor = 1e300, eSin = 1e300, stMejor = 0, msMejor = 10;
  std::vector<double> r;
  for (double st : sts)
    for (double ms : mss) {
      if (st == 0 && ms != mss[0]) continue;
      armar(integralAltura(nb, fm, st, ms));
      residuo(minimos(A, x.data(), nb), r);
      const double e = energia(r.data(), n80);
      if (st == 0) eSin = e;
      if (e < eMejor) {
        eMejor = e;
        stMejor = st;
        msMejor = ms;
      }
    }
  inf.caidaMejora = 10 * std::log10(eSin / eMejor);
  // (si la caída casi no mejora nada, no se pone: es más probable que sea casualidad que cuero)
  if (inf.caidaMejora < 0.3) {
    stMejor = 0;
    msMejor = 10;
  }
  const auto I = integralAltura(std::max(nb, static_cast<size_t>(0.25 * fm)), fm, stMejor, msMejor);
  armar(I);
  const auto c = minimos(A, x.data(), nb);
  residuo(c, r);
  const double e80 = energia(x.data(), n80);
  inf.cuerpo80 = 10 * std::log10(energia(r.data(), n80) / e80);

  p = Parche{"", base, std::round(69 + 12 * std::log2(base / 440.0)), o.corte, stMejor, msMejor, {}, {}, o.retumbo, {0, 1000, 200, 2000}, 0};
  for (size_t k = 0; k < K; k++) p.cuerpo.push_back({hz[k] / base, caidas[k], std::hypot(c[2 * k], c[2 * k + 1]), std::atan2(c[2 * k + 1], c[2 * k])});

  // 7. el golpe: tonos cortos sacados uno por uno de lo que sobra
  const size_t ng = std::min(nb, static_cast<size_t>(0.25 * fm)), n50 = std::min(ng, static_cast<size_t>(0.05 * fm));
  r.resize(ng);
  const double cg[] = {60, 120, 200, 350, 600, 1000, 1800, 3000};
  std::vector<std::vector<double>> env(8, std::vector<double>(ng));
  for (int j = 0; j < 8; j++)
    for (size_t i = 0; i < ng; i++) env[j][i] = std::exp(-(i / fm) * cg[j] / 8.685889638);
  // (con --golpe-rapido, un tono del golpe tiene que apagarse al menos 1,5 veces más rápido que el
  // cuerpo: si no, puede quedar sonando pegado a los tonos del cuerpo, batirse y oírse como un
  // zumbido o un ruido, como en el quinto. No va siempre: en el kultrun y las tumbas les quitaba el
  // golpe, y el kultrun pasaba a sonar como una caja)
  std::vector<double> ordenadas(caidas);
  std::sort(ordenadas.begin(), ordenadas.end());
  const double minGolpe = o.golpeRapido ? 1.5 * ordenadas[ordenadas.size() / 2] : 0;
  const size_t N2 = 1u << 16;
  const double df2 = fm / N2;
  double eAntes = energia(r.data(), n80);
  std::vector<double> sn(ng), cs(ng);
  std::vector<std::vector<double>> B(2, std::vector<double>(ng));
  for (int it = 0; it < o.golpe; it++) {
    const auto R = espectro(r, 0, n50, N2);
    size_t im = 0;
    double mm = -1;
    for (size_t i = static_cast<size_t>(std::max(40.0, o.minHz) / df2); i < R.size() && i * df2 < tope; i++)
      if (R[i] > mm) {
        mm = R[i];
        im = i;
      }
    const double f0 = im * df2;
    double eB = 1e300, fB = f0, cB = 60, sB = 0, oB = 0;
    for (int dh = -6; dh <= 6; dh++) {
      const double f = f0 + dh;
      if (f <= 20) continue;
      for (size_t i = 0; i < ng; i++) {
        sn[i] = std::sin(2 * PI * f * I[i]);
        cs[i] = std::cos(2 * PI * f * I[i]);
      }
      for (int j = 0; j < 8; j++) {
        if (cg[j] < minGolpe && j < 7) continue;
        for (size_t i = 0; i < ng; i++) {
          B[0][i] = env[j][i] * sn[i];
          B[1][i] = env[j][i] * cs[i];
        }
        const auto cc = minimos(B, r.data(), ng);
        double e = 0;
        for (size_t i = 0; i < ng; i++) {
          const double d = r[i] - cc[0] * B[0][i] - cc[1] * B[1][i];
          e += d * d;
        }
        if (e < eB) {
          eB = e;
          fB = f;
          cB = cg[j];
          sB = cc[0];
          oB = cc[1];
        }
      }
    }
    for (size_t i = 0; i < ng; i++) {
      const double e = std::exp(-(i / fm) * cB / 8.685889638), ph = 2 * PI * fB * I[i];
      r[i] -= e * (sB * std::sin(ph) + oB * std::cos(ph));
    }
    p.golpe.push_back({fB / base, cB, std::hypot(sB, oB), std::atan2(oB, sB)});
    const double eAhora = energia(r.data(), n80);
    if (eAhora > eAntes * 0.998) break;
    eAntes = eAhora;
  }
  // 7b. los agudos del golpe (--agudos N): lo de arriba del golpe son muchos tonos chicos, que
  // uno por uno no se alcanzan a medir. Por cada octava desde 2,5 veces la nota se mide cuánto
  // suena lo que sobra al partir y cómo se apaga, y se reparten N tonos fijos en esa octava con esa
  // energía y esa caída. Siempre suena igual (no es ruido), y llena el golpe de arriba
  if (o.agudos > 0) {
    auto biquad = [&](std::vector<double>& v, double fc, bool alto) {
      const double w = 2 * PI * fc / fm, al = std::sin(w) / (2 * 0.7071), a0 = 1 + al, cw = std::cos(w);
      const double b0 = (alto ? (1 + cw) / 2 : (1 - cw) / 2) / a0, b1 = (alto ? -(1 + cw) : (1 - cw)) / a0, a1 = -2 * cw / a0, a2 = (1 - al) / a0;
      for (int vez = 0; vez < 2; vez++) {
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        for (size_t i = 0; i < v.size(); i++) {
          const double y = b0 * v[i] + b1 * x1 + b0 * x2 - a1 * y1 - a2 * y2;
          x2 = x1; x1 = v[i]; y2 = y1; y1 = y; v[i] = y;
        }
      }
    };
    uint32_t semilla = 12345;
    auto azar = [&]() { semilla ^= semilla << 13; semilla ^= semilla >> 17; semilla ^= semilla << 5; return (semilla & 0xFFFFFF) / 16777216.0; };
    const size_t h = std::max<size_t>(1, static_cast<size_t>(0.005 * fm));
    for (double lo = std::max(o.minHz, 2.5 * base); lo < tope; lo *= 2) {
      const double hi = std::min(tope, 2 * lo);
      std::vector<double> rb(r);
      biquad(rb, lo, true);
      if (hi < tope) biquad(rb, hi, false);
      // la envolvente de la octava cada 5 ms, y la recta de su caída en los primeros 60 ms
      std::vector<double> tt, dd;
      for (size_t d = 0; d + h <= std::min(rb.size(), static_cast<size_t>(0.06 * fm)); d += h) {
        tt.push_back((d + h / 2.0) / fm);
        dd.push_back(10 * std::log10(energia(rb.data() + d, h) / h + 1e-20));
      }
      if (tt.size() < 3) continue;
      double st = 0, sd = 0, stt = 0, std_ = 0;
      const double cnt = static_cast<double>(tt.size());
      for (size_t j = 0; j < tt.size(); j++) { st += tt[j]; sd += dd[j]; stt += tt[j] * tt[j]; std_ += tt[j] * dd[j]; }
      const double pend = (cnt * std_ - st * sd) / (cnt * stt - st * st), corte0 = (sd - pend * st) / cnt;
      const double caida = std::min(3000.0, std::max(30.0, -pend));
      const double rmsAlPartir = std::sqrt(std::pow(10.0, corte0 / 10));  // potencia media al partir
      const double nivel = rmsAlPartir * std::sqrt(2.0 / o.agudos);
      for (int k = 0; k < o.agudos; k++) {
        const double f = lo * std::pow(hi / lo, (k + azar()) / o.agudos);
        p.golpe.push_back({f / base, caida, nivel, 2 * PI * azar()});
      }
    }
  }
  std::sort(p.golpe.begin(), p.golpe.end(), [](const Tono& u, const Tono& v) { return u.razon < v.razon; });
  inf.golpe80 = 10 * std::log10(energia(r.data(), n80) / e80);

  // 8. el roce: lo que todavía sobra, como ruido
  if (o.ruido) {
    const size_t h5 = std::max<size_t>(1, static_cast<size_t>(0.005 * fm));
    std::vector<double> t, db;
    for (size_t d = 0; d + h5 <= ng; d += h5) {
      t.push_back((d + h5 / 2.0) / fm);
      db.push_back(10 * std::log10(energia(r.data() + d, h5) / h5 + 1e-30));
    }
    // Lo que sobra tiene dos partes: el roce, que sobresale al principio y se apaga rápido, y lo
    // que los tonos no alcanzan a explicar, que queda parejo. Ese piso se mide de 100 a 250 ms y
    // el roce es solo lo que pasa por encima.
    std::vector<double> resto;
    for (size_t j = 0; j < t.size(); j++)
      if (t[j] >= 0.1) resto.push_back(db[j]);
    std::sort(resto.begin(), resto.end());
    const double piso = resto.empty() ? -200 : resto[resto.size() / 2];
    const size_t m = static_cast<size_t>(std::max_element(db.begin(), db.end()) - db.begin());
    const bool hay = db[m] > piso + 6;
    for (double& v : db) v = 10 * std::log10(std::max(std::pow(10.0, v / 10) - std::pow(10.0, piso / 10), 1e-30));
    size_t f = m;
    while (f + 1 < db.size() && db[f + 1] > db[m] - 30 && db[f + 1] > piso - 3) f++;
    double caida = 1000;
    if (f > m + 1) {
      double st = 0, sd = 0, stt = 0, std_ = 0;
      const double cnt = static_cast<double>(f - m + 1);
      for (size_t j = m; j <= f; j++) {
        st += t[j];
        sd += db[j];
        stt += t[j] * t[j];
        std_ += t[j] * db[j];
      }
      const double pend = (cnt * std_ - st * sd) / (cnt * stt - st * st);
      if (std::isfinite(pend)) caida = std::min(8000.0, std::max(30.0, -pend));
    }
    const size_t n60 = std::min(ng, static_cast<size_t>(0.06 * fm));
    const auto P = espectro(r, 0, n60, 1u << 14);
    const double df3 = fm / (1u << 14);
    double tot = 0;
    for (size_t i = 0; i < P.size(); i++)
      if (i * df3 >= o.minHz && i * df3 < tope) tot += P[i] * P[i];
    double acc = 0, fb = o.minHz, fa = tope;
    bool vb = false, va = false;
    for (size_t i = 0; i < P.size(); i++) {
      if (i * df3 < o.minHz || i * df3 >= tope) continue;
      acc += P[i] * P[i];
      if (!vb && acc >= 0.1 * tot) {
        fb = i * df3;
        vb = true;
      }
      if (!va && acc >= 0.9 * tot) {
        fa = i * df3;
        va = true;
      }
    }
    if (fa < fb * 1.5) fa = fb * 1.5;
    // el nivel: el que tiene el ruido del núcleo, con este mismo filtro, para dar lo medido al partir
    PasaBanda pb;
    pb.poner(fb, fa, fm);
    Azar az;
    double eu = 0;
    const size_t nu = static_cast<size_t>(fm);
    for (size_t i = 0; i < nu; i++) {
      const double v = pb(az());
      if (i > nu / 10) eu += v * v;
    }
    const double rmsUnidad = std::sqrt(eu / (nu - nu / 10)), rmsMedido = std::sqrt(std::pow(10.0, db[m] / 10));
    p.ruido = {hay && rmsUnidad > 0 ? rmsMedido / rmsUnidad : 0, caida, fb, fa};
  }

  // 9. comprobar con el mismo núcleo
  const auto y = tocarParche(p, fm, n, false);
  inf.calce80 = calce(y, x, n80);
  inf.calce500 = calce(y, x, nb);
  return true;
}

}  // namespace medicion
}  // namespace mvtrongvn
