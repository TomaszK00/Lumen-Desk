// Sterownik rezystancyjnego panelu XPT2046 (wspólna magistrala SPI, bez linii IRQ – odpytywanie)
#include "ui2.h"
#include <SPI.h>

static const SPISettings TS_SPI(2000000, MSBFIRST, SPI_MODE0);

static uint16_t xfer(uint8_t cmd) {
  SPI.transfer(cmd);
  uint16_t v = SPI.transfer16(0);
  return (v >> 3) & 0x0FFF;
}

void touchBegin() {
  pinMode(PIN_TOUCH_CS, OUTPUT);
  digitalWrite(PIN_TOUCH_CS, HIGH);
}

static void sort3(uint16_t *a) {
  if (a[0] > a[1]) std::swap(a[0], a[1]);
  if (a[1] > a[2]) std::swap(a[1], a[2]);
  if (a[0] > a[1]) std::swap(a[0], a[1]);
}

bool touchRaw(uint16_t &x, uint16_t &y, uint16_t &z) {
  SPI.beginTransaction(TS_SPI);
  digitalWrite(PIN_TOUCH_CS, LOW);
  uint16_t z1 = xfer(0xB1);
  uint16_t z2 = xfer(0xC1);
  int zz = z1 + 4095 - z2;
  uint16_t xs[3], ys[3];
  for (int i = 0; i < 3; i++) {
    xs[i] = xfer(0xD1);
    ys[i] = xfer(0x91);
  }
  xfer(0x90);  // tryb oszczędny
  digitalWrite(PIN_TOUCH_CS, HIGH);
  SPI.endTransaction();
  sort3(xs);
  sort3(ys);
  x = xs[1];
  y = ys[1];
  z = z1;
  return z1 > 250 && zz > 400;
}

// mapowanie surowe -> ekran (orientacja bazowa), potem ewentualny obrót o 180°
bool touchPoint(int16_t &sx, int16_t &sy) {
  uint16_t rx, ry, rz;
  if (!touchRaw(rx, ry, rz)) return false;
  float u = cfg.tswap ? ry : rx;
  float v = cfg.tswap ? rx : ry;
  int bx = cfg.tax * u + cfg.tbx;
  int by = cfg.tay * v + cfg.tby;
  bx = constrain(bx, 0, SCREEN_W - 1);
  by = constrain(by, 0, SCREEN_H - 1);
  if (cfg.flip) {
    bx = SCREEN_W - 1 - bx;
    by = SCREEN_H - 1 - by;
  }
  sx = bx;
  sy = by;
  return true;
}

// ---------- Gesty ----------
TouchEvent touchPoll() {
  static bool down = false;
  static uint32_t tDown = 0, tLastSeen = 0, tLastPoll = 0;
  static int16_t x0, y0, xl, yl;
  static bool longFired = false;
  static uint8_t hits = 0;
  TouchEvent ev{TE_NONE, 0, 0};
  if (millis() - tLastPoll < 15) return ev;
  tLastPoll = millis();

  int16_t x, y;
  bool p = touchPoint(x, y);
  if (p) {
    if (++hits < 2) return ev;  // eliminacja zakłóceń
    tLastSeen = millis();
    if (!down) {
      down = true;
      tDown = millis();
      x0 = xl = x;
      y0 = yl = y;
      longFired = false;
    } else {
      // proste filtrowanie
      xl = (xl * 2 + x) / 3;
      yl = (yl * 2 + y) / 3;
    }
    if (!longFired && millis() - tDown > 900 && abs(xl - x0) < 25 && abs(yl - y0) < 25) {
      longFired = true;
      ev = {TE_LONG, x0, y0};
    }
    return ev;
  }
  hits = 0;
  if (down && millis() - tLastSeen > 60) {
    down = false;
    if (longFired) return ev;
    int dx = xl - x0, dy = yl - y0;
    if (abs(dx) > 60 && abs(dx) > abs(dy)) ev = {dx < 0 ? TE_SWIPE_L : TE_SWIPE_R, x0, y0};
    else if (abs(dy) > 50 && abs(dy) > abs(dx)) ev = {dy < 0 ? TE_SWIPE_U : TE_SWIPE_D, x0, y0};
    else ev = {TE_TAP, x0, y0};
  }
  return ev;
}

// ---------- Kalibracja 4-punktowa ----------
static bool waitRaw(uint16_t &rx, uint16_t &ry, uint32_t timeoutMs) {
  uint32_t t0 = millis();
  uint16_t x, y, z;
  // czekaj na puszczenie
  while (touchRaw(x, y, z)) {
    delay(10);
    if (millis() - t0 > timeoutMs) return false;
  }
  delay(150);
  while (millis() - t0 < timeoutMs) {
    if (touchRaw(x, y, z)) {
      uint32_t sx = 0, sy = 0;
      int n = 0;
      uint32_t t1 = millis();
      while (millis() - t1 < 400) {
        if (touchRaw(x, y, z)) {
          sx += x;
          sy += y;
          n++;
        }
        delay(10);
      }
      if (n >= 8) {
        rx = sx / n;
        ry = sy / n;
        soundTap();
        return true;
      }
    }
    delay(10);
  }
  return false;
}

void touchCalibrate() {
  LongOp lo;
  const int tx[4] = {30, 290, 30, 290}, ty[4] = {30, 30, 210, 210};
  uint16_t rx[4], ry[4];
  setBacklight(cfg.brightness);
  for (int i = 0; i < 4; i++) {
    UI::bg();
    G::text(I30, IC_SLIDERS, 160, 92, TH.accent, AL_C);
    G::text(F20, tr("Kalibracja dotyku", "Touch calibration"), 160, 124, TH.text, AL_C);
    G::text(F13, tr("Dotknij i przytrzymaj środek celu", "Touch and hold the target centre"), 160, 146, TH.text2, AL_C);
    for (int k = 0; k < 4; k++) G::circle(136 + k * 16, 170, 3, k <= i ? TH.accent : TH.text3);
    G::glow(tx[i], ty[i], 26, TH.accent, 90);
    G::ring(tx[i], ty[i], 12, 2, TH.accent);
    G::line(tx[i] - 20, ty[i], tx[i] + 20, ty[i], 1.5f, TH.text);
    G::line(tx[i], ty[i] - 20, tx[i], ty[i] + 20, 1.5f, TH.text);
    G::circle(tx[i], ty[i], 2.5f, G::hex(0xFFFFFF));
    gfx->flush();
    for (uint32_t t = millis(); millis() - t < 50;) backlightLoop();
    if (!waitRaw(rx[i], ry[i], 30000)) {
      UI::bg();
      G::text(F20, tr("Pominięto kalibrację", "Calibration skipped"), 160, 112, TH.warn, AL_C);
      G::text(F11, tr("Uruchom ją z panelu WWW lub BOOT przy starcie", "Run it from the web panel or hold BOOT at power-up"), 160, 136,
              TH.text2, AL_C);
      gfx->flush();
      // nie pytaj ponownie przy każdym starcie – zostają wartości domyślne
      if (!cfg.tcal) {
        cfg.tcal = true;
        configSave();
      }
      delay(2000);
      return;
    }
  }
  // cele w orientacji bazowej
  float bx[4], by[4];
  for (int i = 0; i < 4; i++) {
    bx[i] = cfg.flip ? SCREEN_W - 1 - tx[i] : tx[i];
    by[i] = cfg.flip ? SCREEN_H - 1 - ty[i] : ty[i];
  }
  // czy osie są zamienione? (lewo->prawo zmienia głównie rawX czy rawY)
  float dX = fabsf((rx[1] + rx[3]) - (rx[0] + rx[2])) / 2;
  float dY = fabsf((ry[1] + ry[3]) - (ry[0] + ry[2])) / 2;
  bool swap = dY > dX;
  auto U = [&](int i) { return (float)(swap ? ry[i] : rx[i]); };
  auto V = [&](int i) { return (float)(swap ? rx[i] : ry[i]); };
  // oś X: punkty 0,2 vs 1,3
  float uA = (U(0) + U(2)) / 2, uB = (U(1) + U(3)) / 2;
  float xA = (bx[0] + bx[2]) / 2, xB = (bx[1] + bx[3]) / 2;
  float vA = (V(0) + V(1)) / 2, vB = (V(2) + V(3)) / 2;
  float yA = (by[0] + by[1]) / 2, yB = (by[2] + by[3]) / 2;
  if (fabsf(uB - uA) < 200 || fabsf(vB - vA) < 200) {
    UI::bg();
    G::text(F16, tr("Błąd kalibracji - spróbuj ponownie", "Calibration error - try again"), 160, 120, TH.bad, AL_C);
    gfx->flush();
    delay(1500);
    return;
  }
  cfg.tswap = swap;
  cfg.tax = (xB - xA) / (uB - uA);
  cfg.tbx = xA - cfg.tax * uA;
  cfg.tay = (yB - yA) / (vB - vA);
  cfg.tby = yA - cfg.tay * vA;
  cfg.tcal = true;
  configSave();
  // test
  UI::bg();
  G::text(I22, IC_CHECK, 160, 40, TH.good, AL_C);
  G::text(F16, tr("Gotowe! Dotknij ekranu, aby sprawdzić", "Done! Touch to test"), 160, 64, TH.text, AL_C);
  G::text(F11, tr("BOOT = wyjście", "BOOT = exit"), 160, 82, TH.text3, AL_C);
  gfx->flush();
  uint32_t t0 = millis();
  while (millis() - t0 < 8000 && digitalRead(PIN_BOOT)) {
    int16_t x, y;
    if (touchPoint(x, y)) {
      G::circle(x, y, 3, TH.accent);
      gfx->flush();
      t0 = millis() - 4000;
    }
    delay(15);
  }
}
