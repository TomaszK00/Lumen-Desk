// Dźwięk (wzmacniacz SC8002B na GPIO26, PWM z LEDC) i dioda RGB WS2812 (GPIO27)
#include "app.h"

#include "synth.h"
#include <driver/gptimer.h>
#include <driver/sdm.h>
#include <driver/ledc.h>
#include "esp32-hal-periman.h"

// Melodie: {częstotliwość, ms do następnej nuty, barwa}. Nuty wybrzmiewają same (obwiednia), więc się nakładają.
// Barwy: 0 = dzwonek, 1 = miękki ton, 2 = puknięcie, 3 = niskie „bum”.
const Note MEL_BOOT[] = {{523, 110, 0}, {659, 110, 0}, {784, 110, 0}, {1047, 900, 0}};  // C–E–G–C
const uint8_t MEL_BOOT_N = sizeof(MEL_BOOT) / sizeof(Note);
const Note MEL_ALARM[] = {{880, 160, 0}, {1109, 160, 0}, {1319, 160, 0}, {1760, 420, 0}, {1319, 160, 0}, {1760, 900, 0}};
const uint8_t MEL_ALARM_N = sizeof(MEL_ALARM) / sizeof(Note);
const Note MEL_NOTIFY[] = {{988, 120, 1}, {1319, 450, 1}};
const uint8_t MEL_NOTIFY_N = sizeof(MEL_NOTIFY) / sizeof(Note);
const Note MEL_DONE[] = {{784, 150, 0}, {988, 150, 0}, {1175, 150, 0}, {1568, 900, 0}};
const uint8_t MEL_DONE_N = sizeof(MEL_DONE) / sizeof(Note);
const Note MEL_CHIME[] = {{1319, 380, 0}, {988, 900, 0}};  // dwa dzwonki, jak „ding–dong”
const uint8_t MEL_CHIME_N = sizeof(MEL_CHIME) / sizeof(Note);

// ---- wyjście dźwięku: dwa tryby (cfg.soundMode) ----
// 0 = „proste”: ton generuje sprzętowo LEDC (jak w starszych wersjach, bez szumów), a osobne zadanie co 1 ms
//     prowadzi obwiednię (wygasanie), opadanie wysokości i długość – więc zamiast pisku jest „pyk” i dzwonek.
// 1 = „syntezator”: sinusy z 4 głosów przez modulator sigma-delta (SDM) i timer 16 kHz – wymaga czystego toru audio.

// ===== tryb 0: LEDC + obwiednia =====
static volatile bool ledcOn = false;
static TaskHandle_t envTask = nullptr;
static portMUX_TYPE envMux = portMUX_INITIALIZER_UNLOCKED;
static struct {
  float f, amp, dec, maxDuty;
  uint16_t ms;
} ev;
static volatile bool evNew = false;

static void ledcEnsure() {
  if (ledcOn) return;
  ledcAttach(PIN_SPEAKER, 2000, 10);
  ledcWrite(PIN_SPEAKER, 0);
  ledcOn = true;
}

// Zmiana częstotliwości bez pełnej rekonfiguracji timera LEDC (ledcChangeFrequency resetuje timer,
// co przy częstych zmianach dawało trzaski).
static void setFreq(uint32_t f) {
  ledc_channel_handle_t *bus = (ledc_channel_handle_t *)perimanGetPinBus(PIN_SPEAKER, ESP32_BUS_TYPE_LEDC);
  if (!bus || ledc_set_freq((ledc_mode_t)(bus->channel / SOC_LEDC_CHANNEL_NUM), (ledc_timer_t)bus->timer_num, f) != ESP_OK)
    ledcChangeFrequency(PIN_SPEAKER, f, 10);
}

static void envLoop(void *) {
  float amp = 0, dec = 1, maxDuty = 0;
  uint16_t left = 0;
  uint32_t lastDuty = 0;
  for (;;) {
    if (amp <= 0 && !evNew) {
      ledcWrite(PIN_SPEAKER, 0);
      lastDuty = 0;
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
      continue;
    }
    if (evNew) {
      portENTER_CRITICAL(&envMux);
      float f = ev.f;
      amp = ev.amp, dec = ev.dec, left = ev.ms, maxDuty = ev.maxDuty;
      evNew = false;
      portEXIT_CRITICAL(&envMux);
      if (amp > 0) setFreq((uint32_t)f);  // jedna zmiana częstotliwości na nutę
    }
    uint32_t d = (uint32_t)(amp * maxDuty);
    if (d < 6) d = 0, amp = 0;  // bardzo wąskie impulsy dają tylko szum – kończymy nutę
    if (d != lastDuty) ledcWrite(PIN_SPEAKER, d), lastDuty = d;
    vTaskDelay(1);
    amp *= dec;
    if (left && --left == 0) amp = 0;
  }
}

static void ledcHit(uint16_t f, uint8_t patch) {
  float v = cfg.volume / 100.0f;
  float tau = 0.35f, lvl = 0.45f;
  uint16_t ms = 1500;
  switch (patch & 3) {
    case 0: tau = 0.30f; break;                             // dzwonek
    case 1: tau = 0.16f; break;                             // miękki ton
    case 2: tau = 0.014f, ms = 45, lvl = 0.6f; break;       // puknięcie
    case 3: tau = 0.07f, ms = 220, lvl = 0.6f; break;       // „bum”
  }
  portENTER_CRITICAL(&envMux);
  ev.f = f, ev.amp = 1, ev.dec = expf(-0.001f / tau), ev.ms = ms;
  ev.maxDuty = 512 * v * v * lvl;  // 50% wypełnienia = pełna głośność
  evNew = true;
  portEXIT_CRITICAL(&envMux);
  xTaskNotifyGive(envTask);
}

// ===== tryb 1: syntezator przez SDM =====
// Sygnał jednobiegunowy: w ciszy wyjście = 0, w czasie dźwięku średni poziom podąża za obwiednią.
static sdm_channel_handle_t sdm = nullptr;
static gptimer_handle_t tmr = nullptr;
static bool synthOk = false;
static volatile bool outOn = false;
static volatile int32_t gain = 0;  // 0..256 (głośność)
static int32_t qErr = 0;
static uint32_t quietSince = 0;

static bool IRAM_ATTR onSample(gptimer_handle_t, const gptimer_alarm_event_data_t *, void *) {
  int32_t q = ((Synth::sampleU() * gain) >> 8) + qErr;
  int32_t lvl = q >> 8;
  if (lvl > 255) lvl = 255;
  if (lvl < 0) lvl = 0;
  qErr = q - (lvl << 8);
  if (qErr > 1024 || qErr < -1024) qErr = 0;
  sdm_channel_set_pulse_density(sdm, (int8_t)(lvl - 128));
  return false;
}

static bool sdmOpen() {
  sdm_config_t sc = {};
  sc.gpio_num = PIN_SPEAKER;
  sc.clk_src = SDM_CLK_SRC_DEFAULT;
  sc.sample_rate_hz = 1000000;
  if (sdm_new_channel(&sc, &sdm) != ESP_OK) return false;
  sdm_channel_set_pulse_density(sdm, -128);
  return sdm_channel_enable(sdm) == ESP_OK;
}

static void sdmClose() {  // pin z powrotem jako zwykłe wyjście w stanie niskim
  if (sdm) {
    sdm_channel_disable(sdm);
    sdm_del_channel(sdm);
    sdm = nullptr;
  }
  pinMode(PIN_SPEAKER, OUTPUT);
  digitalWrite(PIN_SPEAKER, LOW);
}

static void synthHit(uint16_t f, uint8_t patch) {
  float v = cfg.volume / 100.0f;
  gain = (int32_t)(256 * v * v + 0.5f);
  Synth::strike(f, (Synth::Patch)(patch & 3), patch == 2 ? 0.9f : 0.6f);
  quietSince = 0;
  if (!outOn) {
    if (!sdmOpen()) return;
    qErr = 0;
    outOn = true;
    gptimer_start(tmr);
  }
}

static void outLoop() {
  if (!outOn) return;
  if (Synth::active()) {
    quietSince = 0;
    return;
  }
  if (!quietSince) quietSince = millis() | 1;
  else if (millis() - quietSince > 30) {  // wszystko wybrzmiało – wyłącz wyjście
    gptimer_stop(tmr);
    outOn = false;
    sdmClose();
  }
}

static void hit(uint16_t f, uint8_t patch) {
  if (f == 0 || cfg.volume == 0) return;
  if (cfg.soundMode == 1 && synthOk) {
    if (ledcOn) {  // przełączenie trybu w locie
      ledcDetach(PIN_SPEAKER);
      ledcOn = false;
      sdmClose();
    }
    synthHit(f, patch);
  } else {
    if (outOn) return;  // syntezator jeszcze gra – poczekaj
    ledcEnsure();
    ledcHit(f, patch);
  }
}

void soundBegin() {
  Synth::init();
  xTaskCreate(envLoop, "snd", 3072, nullptr, 5, &envTask);
  gptimer_config_t tc = {};
  tc.clk_src = GPTIMER_CLK_SRC_DEFAULT;
  tc.direction = GPTIMER_COUNT_UP;
  tc.resolution_hz = 1000000;
  tc.intr_priority = 3;
  gptimer_alarm_config_t ac = {};
  ac.alarm_count = 1000000 / Synth::SR;
  ac.reload_count = 0;
  ac.flags.auto_reload_on_alarm = true;
  gptimer_event_callbacks_t cb = {};
  cb.on_alarm = onSample;
  synthOk = gptimer_new_timer(&tc, &tmr) == ESP_OK && gptimer_set_alarm_action(tmr, &ac) == ESP_OK &&
            gptimer_register_event_callbacks(tmr, &cb, nullptr) == ESP_OK && gptimer_enable(tmr) == ESP_OK;
  ledcEnsure();
}

static const Note *mel = nullptr;
static uint8_t melN = 0, melIdx = 0, melRep = 0;
static uint32_t noteEnd = 0;
static bool playing = false;

void soundStop() {
  playing = false;
  mel = nullptr;
  for (int i = 0; i < Synth::NV; i++) Synth::V[i].on = false;
  portENTER_CRITICAL(&envMux);
  ev.amp = 0, ev.ms = 1;
  evNew = true;
  portEXIT_CRITICAL(&envMux);
}

bool soundBusy() { return playing; }

void playMelody(const Note *n, uint8_t count, uint8_t repeat) {
  mel = n;
  melN = count;
  melIdx = 0;
  melRep = repeat;
  playing = true;
  hit(mel[0].f, mel[0].p);
  noteEnd = millis() + mel[0].ms;
}

void soundTap() {
  if (playing) return;  // nie przerywaj melodii
  hit(cfg.soundMode == 1 ? 520 : 1100, 2);
}

void soundError() {
  if (playing) return;
  static const Note E[] = {{392, 140, 3}, {330, 220, 3}};
  playMelody(E, 2, 1);
}

static Note single[1];
void beep(uint16_t f, uint16_t ms) {
  if (playing && mel != single) return;
  single[0] = {f, ms, 1};
  playMelody(single, 1, 1);
}

void soundLoop() {
  outLoop();
  if (!playing) return;
  if ((int32_t)(millis() - noteEnd) < 0) return;
  melIdx++;
  if (melIdx >= melN) {
    melIdx = 0;
    if (melRep != 255 && --melRep == 0) {
      playing = false;
      mel = nullptr;
      return;
    }
  }
  hit(mel[melIdx].f, mel[melIdx].p);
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
