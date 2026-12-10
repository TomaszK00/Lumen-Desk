/*
 * Lumen Desk — inteligentny wyświetlacz biurkowy dla płytki RockBase NM-CYD-C5 (ESP32-C5)
 *
 * Sprzęt: ESP32-C5 (RISC-V 240 MHz, Wi-Fi 6 2.4/5 GHz), 16 MB flash, 8 MB PSRAM,
 *         TFT 2.8" 320x240 ST7789, dotyk XPT2046, karta microSD, LED WS2812, wzmacniacz audio SC8002B.
 *
 * Sterowanie:  dotknij lewej/prawej krawędzi lub przesuń palcem = poprzednia/następna strona,
 *              przytrzymaj ekran (lub BOOT 1,5 s) = menu stron i jasności,
 *              BOOT krótko = następna strona, BOOT przy starcie = kalibracja dotyku.
 */
#include "app.h"
#include "gfx2.h"
#include <LittleFS.h>
#include <SPI.h>
#include <esp_heap_caps.h>
#include <mbedtls/platform.h>

// TLS (HTTPS) domyślnie trzyma bufory ~2×16 kB w pamięci wewnętrznej, której jest mało (~200 kB na wszystko).
// Duże bloki dajemy do PSRAM (8 MB), małe zostają w szybkiej pamięci wewnętrznej.
static void *tlsCalloc(size_t n, size_t sz) {
  if (sz && n > SIZE_MAX / sz) return nullptr;
  size_t t = n * sz;
  void *p = t >= 1024 ? heap_caps_calloc(n, sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) : nullptr;
  if (!p) p = heap_caps_calloc(n, sz, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!p) p = heap_caps_calloc(n, sz, MALLOC_CAP_8BIT);
  return p;
}
static void tlsFree(void *p) { heap_caps_free(p); }

// Sprawdzanie i instalacja aktualizacji (TLS z weryfikacją certyfikatu) potrzebują więcej niż domyślne 8 kB stosu
SET_LOOP_TASK_STACK_SIZE(20 * 1024);

volatile uint32_t loopBeat = 0;
volatile int longOps = 0;

// Strażnik: gdy pętla główna nie ruszy się przez 45 s (a nie trwa aktualizacja ani kalibracja), uruchom ponownie
static void watchdogTask(void *) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(2000));
    if (loopBeat && longOps <= 0 && millis() - loopBeat > 45000) {
      Serial0.println("[wdt] pętla główna stoi – restart");
      esp_restart();
    }
  }
}

void setup() {
  Serial.begin(115200);
  // USB CDC: nie czekaj na komputer, który nie odbiera (np. po zamknięciu strony USB) – logi nie blokują programu
  Serial.setTxTimeoutMs(10);
  delay(200);
  Serial.printf("\n=== %s v%s ===\n", FW_NAME, FW_VERSION);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  mbedtls_platform_set_calloc_free(tlsCalloc, tlsFree);  // zanim powstanie pierwsze połączenie TLS
  dataMutex = xSemaphoreCreateMutex();

  if (!LittleFS.begin(true)) Serial.println("[fs] błąd LittleFS");
  if (!LittleFS.exists("/photos")) LittleFS.mkdir("/photos");
  configLoad();

  soundBegin();
  ledBegin();
  displayBegin();
  G::bind(gfx->getFramebuffer());
  themeChanged();
  touchBegin();
  Serial.printf("[mem] PSRAM %u B wolne, RAM %u B wolne\n", ESP.getFreePsram(), ESP.getFreeHeap());

  setBacklight(cfg.brightness);
  bootIntro();
  drawSplash(tr("Uruchamianie...", "Starting..."), nullptr, 10);

  // BOOT wciśnięty przy starcie lub brak kalibracji = kalibracja dotyku
  if (!digitalRead(PIN_BOOT) || !cfg.tcal) touchCalibrate();

  drawSplash(tr("Wi-Fi", "Wi-Fi"), tr("Łączenie...", "Connecting..."), 30);
  netBegin();
  webBegin();
  usbConfigBegin();
  netStartTask();
  xTaskCreate(watchdogTask, "wdt", 3072, nullptr, 5, nullptr);
  pagesBegin();
  if (!apMode) {
    String l2 = "http://" + ipString() + "  ·  " + bandName();
    drawSplash(tr("Połączono", "Connected"), l2.c_str(), 100);
    playMelody(MEL_BOOT, MEL_BOOT_N);
    uint32_t t0 = millis();
    while (millis() - t0 < 1500) {
      backlightLoop();
      soundLoop();
      delay(10);
    }
  }
  needRedraw = true;
}

void loop() {
  loopBeat = millis();
  webLoop();
  netLoop();
  soundLoop();
  ledLoop();
  backlightLoop();
  pagesLoop();
  delay(2);
}
