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

// Sprawdzanie i instalacja aktualizacji (TLS z weryfikacją certyfikatu) potrzebują więcej niż domyślne 8 kB stosu
SET_LOOP_TASK_STACK_SIZE(20 * 1024);

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n=== %s v%s ===\n", FW_NAME, FW_VERSION);
  pinMode(PIN_BOOT, INPUT_PULLUP);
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
  webLoop();
  netLoop();
  soundLoop();
  ledLoop();
  backlightLoop();
  pagesLoop();
  delay(2);
}
