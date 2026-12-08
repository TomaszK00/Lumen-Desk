// Mały syntezator dźwięku: 4 głosy, sinus z alikwotem, obwiednia wykładnicza, opadanie wysokości.
// Czysta arytmetyka całkowita w pętli próbek (ESP32-C5 nie ma FPU); float tylko przy uderzeniu nuty.
#pragma once
#include <math.h>
#include <stdint.h>

namespace Synth {

static const int SR = 16000;  // częstotliwość próbkowania
static const int NV = 4;      // liczba głosów

enum Patch : uint8_t { P_BELL, P_SOFT, P_TAP, P_THUD };

struct Voice {
  volatile bool on;
  uint32_t ph, inc, ph2, inc2;
  int32_t env, env2;     // Q15
  uint32_t dec, dec2;    // Q16 mnożnik na próbkę
  uint32_t glide;        // Q16 mnożnik przyrostu fazy (65536 = bez zmiany)
  uint32_t glideLeft;    // ile próbek jeszcze opadać
  uint16_t att, attN;    // narastanie (bez trzasku)
};

static int16_t SINE[256];
static Voice V[NV];
static uint8_t nextV = 0;

static inline void init() {
  for (int i = 0; i < 256; i++) SINE[i] = (int16_t)lrintf(32767.0f * sinf(i * 6.2831853f / 256));
  for (int i = 0; i < NV; i++) V[i].on = false;
}

static inline uint32_t decFor(float tauSec) { return (uint32_t)(65536.0 * exp(-1.0 / (tauSec * SR))); }
static inline uint32_t incFor(float hz) { return (uint32_t)(hz * 4294967296.0 / SR); }

// Uderzenie nuty. level 0..1
static inline void strike(float hz, Patch p, float level = 1.0f) {
  Voice &v = V[nextV];
  nextV = (nextV + 1) % NV;
  v.on = false;
  float r2 = 2.0f, l2 = 0.25f, tau = 0.6f, tau2 = 0.12f, att = 0.003f, glideTo = 1.0f, glideT = 0;
  switch (p) {
    case P_BELL:  // miękki dzwonek / wibrafon
      r2 = 4.0f, l2 = 0.22f, tau = 0.55f, tau2 = 0.09f, att = 0.008f;
      break;
    case P_SOFT:  // łagodny ton, prawie czysty sinus
      r2 = 2.0f, l2 = 0.10f, tau = 0.32f, tau2 = 0.08f, att = 0.010f;
      break;
    case P_TAP:  // drewniane „tuk”: krótki, z szybkim opadaniem wysokości
      r2 = 2.7f, l2 = 0.35f, tau = 0.018f, tau2 = 0.006f, att = 0.0008f, glideTo = 0.55f, glideT = 0.025f;
      break;
    case P_THUD:  // niskie „bum” – odmowa
      r2 = 2.0f, l2 = 0.2f, tau = 0.09f, tau2 = 0.03f, att = 0.002f, glideTo = 0.8f, glideT = 0.06f;
      break;
  }
  v.ph = v.ph2 = 0;
  v.inc = incFor(hz);
  v.inc2 = incFor(hz * r2);
  v.env = (int32_t)(32767 * level);
  v.env2 = (int32_t)(32767 * level * l2);
  v.dec = decFor(tau);
  v.dec2 = decFor(tau2);
  v.glideLeft = (uint32_t)(glideT * SR);
  v.glide = v.glideLeft ? (uint32_t)(65536.0 * pow(glideTo, 1.0 / v.glideLeft)) : 65536;
  v.attN = (uint16_t)(att * SR) + 1;
  v.att = 0;
  v.on = true;
}

static inline bool active() {
  for (int i = 0; i < NV; i++)
    if (V[i].on) return true;
  return false;
}

// Jedna próbka „jednobiegunowa”: 0 = cisza (linia w stanie niskim), średni poziom rośnie i maleje razem z obwiednią.
// Dzięki temu wyjście nie musi stać na połowie napięcia między dźwiękami (to przenosiło szumy z zasilania).
// Zakres 0..około 65000.
static inline int32_t sampleU() {
  int32_t s = 0;
  for (int i = 0; i < NV; i++) {
    Voice &v = V[i];
    if (!v.on) continue;
    int32_t e = v.env + v.env2;
    int32_t osc = (SINE[v.ph >> 24] * v.env + SINE[v.ph2 >> 24] * v.env2) >> 15;
    int32_t a = e + osc - (osc >> 3);  // 0.125·e … 1.875·e
    if (v.att < v.attN) a = a * v.att / v.attN, v.att++;
    s += a;
    v.ph += v.inc;
    v.ph2 += v.inc2;
    if (v.glideLeft) {
      v.inc = (uint32_t)(((uint64_t)v.inc * v.glide) >> 16);
      v.inc2 = (uint32_t)(((uint64_t)v.inc2 * v.glide) >> 16);
      v.glideLeft--;
    }
    v.env = (int32_t)(((uint32_t)v.env * v.dec) >> 16);
    v.env2 = (int32_t)(((uint32_t)v.env2 * v.dec2) >> 16);
    if (v.env < 40) v.on = false;
  }
  if (s > 52000) s = 52000 + (s - 52000) / 4;  // miękkie ograniczenie
  if (s > 65000) s = 65000;
  return s;
}

}  // namespace Synth
