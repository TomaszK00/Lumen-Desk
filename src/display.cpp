#include "app.h"
#include <SD.h>
#include <qrcode.h>
#include "gfx2.h"

// Zegar SPI wyświetlacza. Jeśli pojawiają się zakłócenia obrazu, ustaw 20000000 w platformio.ini (-DTFT_SPI_HZ=20000000)
#ifndef TFT_SPI_HZ
#define TFT_SPI_HZ 40000000
#endif

static Arduino_DataBus *bus = new Arduino_HWSPI(PIN_TFT_DC, PIN_TFT_CS, PIN_SCK, PIN_MOSI, PIN_MISO, &SPI, true);
Arduino_GFX *tft = new Arduino_ST7789(bus, GFX_NOT_DEFINED, 1 /*poziomo*/, false /*bez inwersji*/, 240, 320);
Arduino_Canvas *gfx = new Arduino_Canvas(SCREEN_W, SCREEN_H, tft);
bool sdOk = false;
Theme T;

static const uint16_t ACCENTS[][2] = {
    {C565(0, 200, 255), C565(255, 165, 0)},    // 0 cyjan
    {C565(255, 140, 0), C565(0, 190, 255)},    // 1 pomarańcz
    {C565(40, 230, 120), C565(255, 210, 0)},   // 2 zieleń
    {C565(185, 115, 255), C565(255, 120, 200)},// 3 fiolet
    {C565(255, 75, 75), C565(255, 200, 60)},   // 4 czerwień
    {C565(255, 180, 0), C565(255, 120, 40)},   // 5 bursztyn (retro)
};

void applyTheme(uint8_t i) {
  if (i >= sizeof(ACCENTS) / sizeof(ACCENTS[0])) i = 0;
  T.bg = COL_BLACK;
  T.card = C565(20, 24, 32);
  T.card2 = C565(36, 42, 56);
  T.text = C565(236, 240, 246);
  T.dim = C565(128, 138, 154);
  T.accent = ACCENTS[i][0];
  T.accent2 = ACCENTS[i][1];
  T.good = C565(60, 220, 120);
  T.bad = C565(255, 85, 85);
  T.warn = C565(255, 195, 0);
  if (i == 5) {  // retro: ciepłe tło
    T.card = C565(30, 20, 8);
    T.card2 = C565(50, 34, 12);
    T.text = C565(255, 214, 150);
    T.dim = C565(170, 120, 60);
  }
}

// ---------------- Podświetlenie (płynne) ----------------
static uint8_t blTarget = 0;
static float blNow = 0;

void setBacklight(uint8_t v) { blTarget = v; }

void backlightLoop() {
  static uint32_t last = 0;
  if (millis() - last < 15) return;
  last = millis();
  float d = blTarget - blNow;
  if (fabsf(d) < 0.5f) blNow = blTarget;
  else blNow += d * 0.15f;
  ledcWrite(PIN_TFT_BL, (uint8_t)blNow);
}

void displayApplyOrientation() {
  tft->setRotation(cfg.flip ? 3 : 1);
  tft->invertDisplay(cfg.invert);
}

void displayBegin() {
  ledcAttach(PIN_TFT_BL, 5000, 8);
  ledcWrite(PIN_TFT_BL, 0);
  if (!gfx->begin(TFT_SPI_HZ)) Serial.println("[tft] brak pamięci na bufor ramki!");
  displayApplyOrientation();
  gfx->setUTF8Print(true);
  gfx->setTextWrap(false);
  gfx->fillScreen(COL_BLACK);
  gfx->flush();
  applyTheme(cfg.theme);
  // karta SD na tej samej magistrali SPI
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);
  sdOk = SD.begin(PIN_SD_CS, SPI, 20000000);
  Serial.printf("[sd] %s\n", sdOk ? "OK" : "brak karty");
}

// ---------------- Tekst ----------------
// szerokość tekstu = przesunięcie kursora (dokładniejsze niż getTextBounds dla czcionek u8g2)
int textW(const char *s, const uint8_t *font) {
  gfx->setFont(font);
  gfx->setTextWrap(false);
  gfx->setCursor(0, -1000);
  gfx->print(s);
  return gfx->getCursorX();
}

void textL(const char *s, int x, int y, const uint8_t *font, uint16_t c) {
  gfx->setFont(font);
  gfx->setTextColor(c);
  gfx->setCursor(x, y);
  gfx->print(s);
}

void textC(const char *s, int cx, int y, const uint8_t *font, uint16_t c) {
  int w = textW(s, font);
  gfx->setTextColor(c);
  gfx->setCursor(cx - w / 2, y);
  gfx->print(s);
}

void textR(const char *s, int rx, int y, const uint8_t *font, uint16_t c) {
  int w = textW(s, font);
  gfx->setTextColor(c);
  gfx->setCursor(rx - w, y);
  gfx->print(s);
}

// Zawijanie tekstu po słowach. Zwraca liczbę narysowanych linii.
int textWrap(const char *s, int x, int y, int w, int lineH, const uint8_t *font, uint16_t c, int maxLines) {
  String rest(s), line;
  int lines = 0;
  while (rest.length() && lines < maxLines) {
    int nl = rest.indexOf('\n');
    String para = nl >= 0 ? rest.substring(0, nl) : rest;
    rest = nl >= 0 ? rest.substring(nl + 1) : "";
    line = "";
    int i = 0;
    while (i <= (int)para.length() && lines < maxLines) {
      int sp = para.indexOf(' ', i);
      if (sp < 0) sp = para.length();
      String word = para.substring(i, sp);
      String test = line.length() ? line + " " + word : word;
      if (textW(test.c_str(), font) > w && line.length()) {
        textL(line.c_str(), x, y + lines * lineH, font, c);
        lines++;
        line = word;
      } else {
        line = test;
      }
      i = sp + 1;
    }
    if (line.length() && lines < maxLines) {
      textL(line.c_str(), x, y + lines * lineH, font, c);
      lines++;
    }
  }
  return lines;
}

void card(int x, int y, int w, int h, uint16_t c) { gfx->fillRoundRect(x, y, w, h, 10, c); }

uint16_t lerpColor(uint16_t a, uint16_t b, float t) {
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  return ((int)(ar + (br - ar) * t) << 11) | ((int)(ag + (bg - ag) * t) << 5) | (int)(ab + (bb - ab) * t);
}

uint16_t tempColor(float t) {
  if (t <= -10) return C565(120, 160, 255);
  if (t <= 0) return lerpColor(C565(120, 160, 255), C565(90, 220, 255), (t + 10) / 10);
  if (t <= 15) return lerpColor(C565(90, 220, 255), C565(120, 230, 120), t / 15);
  if (t <= 25) return lerpColor(C565(120, 230, 120), C565(255, 200, 0), (t - 15) / 10);
  if (t <= 35) return lerpColor(C565(255, 200, 0), C565(255, 70, 50), (t - 25) / 10);
  return C565(255, 60, 60);
}

// ---------------- Ikony pogody (rysowane wektorowo) ----------------
static void sunShape(int cx, int cy, int r) {
  uint16_t y = C565(255, 200, 30);
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4;
    int x0 = cx + cosf(a) * (r + 3), y0 = cy + sinf(a) * (r + 3);
    int x1 = cx + cosf(a) * (r * 1.55f), y1 = cy + sinf(a) * (r * 1.55f);
    for (int t = -1; t <= 1; t++) gfx->drawLine(x0 + t, y0, x1 + t, y1, y);
  }
  gfx->fillCircle(cx, cy, r, y);
  gfx->fillCircle(cx - r / 3, cy - r / 3, r / 3, C565(255, 230, 120));
}

static void moonShape(int cx, int cy, int r, uint16_t bg) {
  gfx->fillCircle(cx, cy, r, C565(240, 230, 170));
  gfx->fillCircle(cx + r * 0.55f, cy - r * 0.35f, r * 0.85f, bg);
}

static void cloudShape(int cx, int cy, int s, uint16_t c) {
  int r1 = s * 0.30f, r2 = s * 0.42f, r3 = s * 0.32f;
  gfx->fillCircle(cx - s * 0.42f, cy + s * 0.08f, r1, c);
  gfx->fillCircle(cx - s * 0.05f, cy - s * 0.12f, r2, c);
  gfx->fillCircle(cx + s * 0.40f, cy + s * 0.04f, r3, c);
  gfx->fillRoundRect(cx - s * 0.72f, cy + s * 0.02f, s * 1.42f, s * 0.36f, s * 0.18f, c);
}

void drawWeatherIcon(int cx, int cy, int s, int code, bool day, uint16_t bg) {
  // s ~ połowa szerokości ikony
  uint16_t cloudC = C565(200, 210, 225), darkC = C565(130, 140, 160), rainC = C565(70, 160, 255);
  bool clear = code == 0, partly = code == 1 || code == 2;
  bool fog = code == 45 || code == 48;
  bool rain = (code >= 51 && code <= 67) || (code >= 80 && code <= 82);
  bool snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
  bool storm = code >= 95;
  if (clear) {
    if (day) sunShape(cx, cy, s * 0.55f);
    else moonShape(cx, cy, s * 0.65f, bg);
    return;
  }
  if (partly) {
    if (day) sunShape(cx + s * 0.28f, cy - s * 0.28f, s * 0.38f);
    else moonShape(cx + s * 0.3f, cy - s * 0.3f, s * 0.42f, bg);
    cloudShape(cx - s * 0.1f, cy + s * 0.15f, s * 0.95f, cloudC);
    return;
  }
  uint16_t cc = (rain || storm) ? darkC : cloudC;
  int cyc = (rain || snow || storm) ? cy - s * 0.2f : cy;
  cloudShape(cx, cyc, s * 1.1f, cc);
  if (fog) {
    for (int i = 0; i < 3; i++)
      gfx->fillRoundRect(cx - s * 0.8f + i * 6, cy + s * 0.45f + i * s * 0.18f, s * 1.5f - i * 8, 3, 1, C565(170, 175, 190));
  }
  if (rain) {
    for (int i = 0; i < 4; i++) {
      int x = cx - s * 0.55f + i * s * 0.36f, y = cy + s * 0.38f;
      for (int t = 0; t < 2; t++) gfx->drawLine(x + t, y, x - s * 0.12f + t, y + s * 0.32f, rainC);
    }
  }
  if (snow) {
    for (int i = 0; i < 4; i++) {
      int x = cx - s * 0.5f + i * s * 0.34f, y = cy + s * 0.45f + (i & 1) * s * 0.15f;
      gfx->fillCircle(x, y, max(2, s / 12), COL_WHITE);
    }
  }
  if (storm) {
    int x = cx, y = cy + s * 0.25f;
    uint16_t yc = C565(255, 210, 0);
    gfx->fillTriangle(x + s * 0.05f, y, x - s * 0.25f, y + s * 0.35f, x, y + s * 0.35f, yc);
    gfx->fillTriangle(x + s * 0.12f, y + s * 0.28f, x - s * 0.08f, y + s * 0.75f, x - s * 0.12f, y + s * 0.28f, yc);
  }
}

// ---------------- Wykres ----------------
void drawSparkline(const float *v, int n, int x, int y, int w, int h, uint16_t c, bool fill) {
  if (n < 2) return;
  float mn = v[0], mx = v[0];
  for (int i = 1; i < n; i++) {
    mn = min(mn, v[i]);
    mx = max(mx, v[i]);
  }
  if (mx - mn < 1e-9f) {
    mx += 1;
    mn -= 1;
  }
  uint16_t fc = lerpColor(T.bg, c, 0.25f);
  int px = 0, py = 0;
  for (int i = 0; i < n; i++) {
    int xx = x + (long)i * (w - 1) / (n - 1);
    int yy = y + h - 1 - (int)((v[i] - mn) / (mx - mn) * (h - 1));
    if (fill && i > 0) {
      for (int k = px; k <= xx; k++) {
        int ky = py + (yy - py) * (k - px) / max(1, xx - px);
        gfx->drawFastVLine(k, ky, y + h - ky, fc);
      }
    }
    if (i > 0) {
      gfx->drawLine(px, py, xx, yy, c);
      gfx->drawLine(px, py + 1, xx, yy + 1, c);
    }
    px = xx;
    py = yy;
  }
}

// ---------------- Kod QR ----------------
static int qrX, qrY, qrMax;
static uint16_t qrFg, qrBg;
static void qrDraw(esp_qrcode_handle_t q) {
  int n = esp_qrcode_get_size(q);
  // skala ułamkowa: kod wypełnia całe pole (z marginesem 1 modułu), krawędzie modułów zaokrąglone do pikseli
  float sc = (float)qrMax / (n + 2);
  G::rrect(qrX, qrY, qrMax, qrMax, max(4, qrMax / 14), qrBg);
  for (int yy = 0; yy < n; yy++) {
    int y0 = qrY + (int)lroundf((yy + 1) * sc), y1 = qrY + (int)lroundf((yy + 2) * sc);
    for (int xx = 0; xx < n; xx++) {
      if (!esp_qrcode_get_module(q, xx, yy)) continue;
      int x0 = qrX + (int)lroundf((xx + 1) * sc), x1 = qrX + (int)lroundf((xx + 2) * sc);
      G::rect(x0, y0, x1 - x0, y1 - y0, qrFg);
    }
  }
}
// rysuje kod QR w kwadracie (x, y, size) – wypełnia go w całości
void drawQR(const char *text, int x, int y, int maxSize, uint16_t fg, uint16_t bg) {
  qrX = x;
  qrY = y;
  qrMax = maxSize;
  qrFg = fg;
  qrBg = bg;
  esp_qrcode_config_t c = ESP_QRCODE_CONFIG_DEFAULT();
  c.display_func = qrDraw;
  c.max_qrcode_version = 6;
  c.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;
  esp_qrcode_generate(&c, text);
}

void drawWifiBars(int x, int y, int rssi, uint16_t c) {
  int lvl = rssi >= -55 ? 4 : rssi >= -65 ? 3 : rssi >= -75 ? 2 : rssi >= -85 ? 1 : 0;
  for (int i = 0; i < 4; i++) {
    int h = 3 + i * 3;
    gfx->fillRect(x + i * 4, y - h, 3, h, i < lvl ? c : T.card2);
  }
}
