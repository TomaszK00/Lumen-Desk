// Dźwięk (wzmacniacz SC8002B na GPIO26, PWM z LEDC) i dioda RGB WS2812 (GPIO27)
#include "app.h"

const Note MEL_ALARM[] = {{1760, 120}, {0, 60}, {1760, 120}, {0, 60}, {1760, 120}, {0, 60}, {2093, 300}, {0, 500}};
const uint8_t MEL_ALARM_N = sizeof(MEL_ALARM) / sizeof(Note);
const Note MEL_NOTIFY[] = {{1319, 90}, {0, 30}, {1760, 140}};
const uint8_t MEL_NOTIFY_N = sizeof(MEL_NOTIFY) / sizeof(Note);
const Note MEL_DONE[] = {{1047, 150}, {1319, 150}, {1568, 150}, {2093, 350}, {0, 300}};
const uint8_t MEL_DONE_N = sizeof(MEL_DONE) / sizeof(Note);
const Note MEL_CHIME[] = {{1568, 180}, {1175, 260}};
const uint8_t MEL_CHIME_N = sizeof(MEL_CHIME) / sizeof(Note);

static const Note *mel = nullptr;
static uint8_t melN = 0, melIdx = 0, melRep = 0;
static uint32_t noteEnd = 0;
static bool playing = false;

static uint32_t dutyFor() {
  float v = cfg.volume / 100.0f;
  uint32_t d = 512 * v * v;
  return d < 3 ? 3 : d;
}

static void toneOn(uint16_t f) {
  if (f == 0 || cfg.volume == 0) {
    ledcWrite(PIN_SPEAKER, 0);
    return;
  }
  ledcChangeFrequency(PIN_SPEAKER, f, 10);
  ledcWrite(PIN_SPEAKER, dutyFor());
}

void soundBegin() {
  ledcAttach(PIN_SPEAKER, 2000, 10);
  ledcWrite(PIN_SPEAKER, 0);
}

void soundStop() {
  playing = false;
  mel = nullptr;
  ledcWrite(PIN_SPEAKER, 0);
}

bool soundBusy() { return playing; }

void playMelody(const Note *n, uint8_t count, uint8_t repeat) {
  mel = n;
  melN = count;
  melIdx = 0;
  melRep = repeat;
  playing = true;
  toneOn(mel[0].f);
  noteEnd = millis() + mel[0].ms;
}

static Note single[1];
void beep(uint16_t f, uint16_t ms) {
  if (playing && mel != single) return;  // nie przerywaj melodii
  single[0] = {f, ms};
  playMelody(single, 1, 1);
}

void soundLoop() {
  if (!playing) return;
  if ((int32_t)(millis() - noteEnd) < 0) return;
  melIdx++;
  if (melIdx >= melN) {
    melIdx = 0;
    if (melRep != 255 && --melRep == 0) {
      soundStop();
      return;
    }
  }
  toneOn(mel[melIdx].f);
  noteEnd = millis() + mel[melIdx].ms;
}

// ---------------- LED RGB ----------------
static uint32_t flashColor = 0;
static uint16_t flashMs = 0;
static uint8_t flashTimes = 0;
static uint32_t flashStart = 0;
static uint32_t lastRgb = 0xFFFFFFFF;

static void setRgb(uint32_t c) {
  if (c == lastRgb) return;
  lastRgb = c;
  uint8_t r = (c >> 16) & 0xFF, g = (c >> 8) & 0xFF, b = c & 0xFF;
  uint16_t br = cfg.ledBright;
  rgbLedWrite(PIN_RGB, r * br / 255, g * br / 255, b * br / 255);
}

void ledBegin() { setRgb(0); }

void ledFlash(uint32_t color, uint16_t ms, uint8_t times) {
  if (cfg.ledMode == 0) return;
  flashColor = color;
  flashMs = ms;
  flashTimes = times;
  flashStart = millis();
}

static uint32_t hsv(float h) {
  float r = fabsf(fmodf(h * 6, 6) - 3) - 1, g = 2 - fabsf(fmodf(h * 6, 6) - 2), b = 2 - fabsf(fmodf(h * 6, 6) - 4);
  auto cl = [](float v) { return (uint32_t)(constrain(v, 0.f, 1.f) * 255); };
  return (cl(r) << 16) | (cl(g) << 8) | cl(b);
}

void ledLoop() {
  static uint32_t last = 0;
  if (millis() - last < 30) return;
  last = millis();
  // błysk powiadomienia ma pierwszeństwo
  if (flashTimes) {
    uint32_t el = millis() - flashStart;
    uint32_t idx = el / flashMs;
    if (idx >= (uint32_t)flashTimes * 2) {
      flashTimes = 0;
    } else {
      setRgb((idx & 1) ? 0 : flashColor);
      return;
    }
  }
  if (alarmRinging()) {
    setRgb((millis() / 250) & 1 ? 0xFF2000 : 0x000000);
    return;
  }
  if (cfg.ledMode <= 1 || isNight()) {
    setRgb(0);
    return;
  }
  if (cfg.ledMode == 2) {
    uint32_t c = 0x0040FF;
    DATA_LOCK();
    if (weather.valid) {
      uint16_t c5 = tempColor(weather.temp);
      c = ((uint32_t)((c5 >> 11) << 3) << 16) | ((uint32_t)(((c5 >> 5) & 63) << 2) << 8) | ((c5 & 31) << 3);
    }
    DATA_UNLOCK();
    setRgb(c);
  } else if (cfg.ledMode == 3) {
    setRgb(hsv((millis() % 20000) / 20000.0f));
  }
}
