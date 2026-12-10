// Lumen Desk – strony (ekrany), nakładki, przejścia i logika interfejsu
#include "ui2.h"
#include <WiFi.h>
#include <LittleFS.h>
#include <SD.h>
#include <JPEGDEC.h>
#include <sys/time.h>
#include <vector>
#include <algorithm>

using namespace G;
extern bool calibRequested;

uint8_t curPage = P_CLOCK;
volatile bool needRedraw = true;
static uint32_t pageShownAt = 0, lastInteraction = 0;
static int lastSec = -1;

// ---------- nakładki ----------
static bool launcherOpen = false;
static uint32_t launcherAt = 0;
static bool notifOn = false;
static String notifTitle, notifText;
static uint16_t notifColor;
static uint32_t notifUntil = 0;
static bool alarmOn = false;
static uint32_t alarmStarted = 0;
static bool showApInfo = false;

// ---------- przejścia ----------
static int8_t transDir = 0;  // 1 = w lewo (następna), -1 = w prawo, 2 = przenikanie
static uint16_t *prevBuf = nullptr, *nextBuf = nullptr;
static int lastView = -1;  // co było ostatnio na ekranie (strona lub nakładka)

// ---------- notowania ----------
static uint8_t tickIdx = 0;
static uint32_t tickAt = 0;

// ---------- minutnik ----------
static uint8_t tmMode = 0;  // 0 minutnik, 1 stoper, 2 pomodoro
static bool tmRunning = false;
static uint32_t tmStart = 0, tmAcc = 0;
static uint32_t tmSet = 5 * 60000UL;
static bool pomoBreak = false;
static uint8_t pomoCount = 0;

// ---------- zdjęcia ----------
static std::vector<String> photos;
static bool photosDirty = true;
static int photoIdx = -1;
static uint32_t photoShownAt = 0;
static uint16_t *photoBuf = nullptr;
static bool photoLoaded = false;
static bool photoNext = false;

// ---------- skaner Wi-Fi ----------
struct ScanNet {
  String ssid;
  int rssi, ch;
  bool open;
};
static std::vector<ScanNet> scanNets;
static uint32_t lastScan = 0;
static bool scanning = false;

// ---------- pamięć podręczna tarczy zegara ----------
static uint16_t *dialBuf = nullptr;
static int dialKey = -1;

static const char *PAGE_PL[] = {"Zegar", "Alarmy", "Pogoda", "Prognoza", "Kryptowaluty", "Kursy walut", "Album",
                                "Odliczanie", "Monitor PC", "Minutnik", "Skaner Wi-Fi", "System", "Spółki"};
static const char *PAGE_EN[] = {"Clock", "Alarms", "Weather", "Forecast", "Crypto", "Currencies", "Photos",
                                "Countdown", "PC monitor", "Timer", "Wi-Fi scanner", "System", "Stocks"};
static const char *PAGE_SHORT_PL[] = {"Zegar", "Alarmy", "Pogoda", "Prognoza", "Krypto", "Waluty", "Album",
                                      "Odliczanie", "PC", "Minutnik", "Wi-Fi", "System", "Spółki"};
static const char *PAGE_SHORT_EN[] = {"Clock", "Alarms", "Weather", "Forecast", "Crypto", "FX", "Photos",
                                      "Countdown", "PC", "Timer", "Wi-Fi", "System", "Stocks"};
static const char *PAGE_ICON[] = {IC_CLOCK, IC_ALARM, IC_SUN, IC_UMBRELLA, IC_BITCOIN, IC_BANKNOTE, IC_IMAGE,
                                  IC_GIFT, IC_MONITOR, IC_TIMER, IC_RADIO, IC_INFO, IC_TRENDUP};
static const uint32_t PAGE_COL[][2] = {{0x38BDF8, 0x6366F1}, {0xF472B6, 0x8B5CF6}, {0xFBBF24, 0xF97316}, {0x22D3EE, 0x3B82F6},
                                       {0xF7931A, 0xEAB308}, {0x34D399, 0x059669}, {0xF472B6, 0xDB2777}, {0xF87171, 0xE11D48},
                                       {0x60A5FA, 0x2563EB}, {0xFB923C, 0xEA580C}, {0x2DD4BF, 0x0D9488}, {0x94A3B8, 0x475569},
                                       {0x10B981, 0x0EA5E9}};
// kolejność stron na ekranie (indeksy stron są stałe ze względu na zgodność ustawień)
static const uint8_t ORDER[P_COUNT] = {P_CLOCK, P_ALARMS,    P_WEATHER, P_FORECAST, P_CRYPTO,   P_STOCKS, P_FX,
                                       P_PHOTO, P_COUNTDOWN, P_PCMON,   P_TIMER,    P_WIFISCAN, P_SYSTEM};
static int orderPos(int p) {
  for (int i = 0; i < P_COUNT; i++)
    if (ORDER[i] == p) return i;
  return 0;
}

const char *pageName(uint8_t p) { return cfg.lang == 1 ? PAGE_EN[p % P_COUNT] : PAGE_PL[p % P_COUNT]; }
bool pageEnabled(uint8_t p) { return (cfg.pages >> p) & 1; }
void photosChanged() { photosDirty = true; }

static struct tm nowTm() {
  time_t n = time(nullptr);
  struct tm t;
  localtime_r(&n, &t);
  return t;
}

bool isNight() {
  if (!cfg.nightOn || !timeValid()) return false;
  struct tm t = nowTm();
  int m = t.tm_hour * 60 + t.tm_min;
  if (cfg.nightStart == cfg.nightEnd) return false;
  if (cfg.nightStart < cfg.nightEnd) return m >= cfg.nightStart && m < cfg.nightEnd;
  return m >= cfg.nightStart || m < cfg.nightEnd;
}

static const char *unitW() { return cfg.fahrenheit ? "mph" : "km/h"; }
static float toC(float t) { return cfg.fahrenheit ? (t - 32) / 1.8f : t; }

void gotoPage(int p) {
  if (p < 0 || p >= P_COUNT) return;
  if (p != curPage && !transDir) transDir = 2;
  curPage = p;
  pageShownAt = millis();
  needRedraw = true;
  if (p == P_PHOTO) photoShownAt = 0;
  if (p == P_WIFISCAN) lastScan = 0;
  tickIdx = 0;
  tickAt = millis();
}

void nextPage(int dir) {
  int pos = orderPos(curPage);
  for (int i = 1; i <= P_COUNT; i++) {
    int p = ORDER[(pos + dir * i + P_COUNT * 2) % P_COUNT];
    if (pageEnabled(p)) {
      if (p != curPage) transDir = dir > 0 ? 1 : -1;
      gotoPage(p);
      return;
    }
  }
}

// ---------- karuzela (powiązane ekrany) ----------
static bool inGroup(int p) { return cfg.groupOn && ((cfg.groupMask >> p) & 1) && pageEnabled(p); }
static int groupCount() {
  int n = 0;
  for (int i = 0; i < P_COUNT; i++) n += inGroup(i);
  return n;
}
static int firstGroupPage() {
  for (int i = 0; i < P_COUNT; i++)
    if (inGroup(ORDER[i])) return ORDER[i];
  return -1;
}
// automatyczne przejście dalej z uwzględnieniem karuzeli
static void autoNext() {
  bool grp = groupCount() > 1;
  int pos = orderPos(curPage);
  auto go = [&](int p) {
    if (p != curPage) transDir = 1;
    gotoPage(p);
  };
  if (grp && inGroup(curPage)) {
    // następna strona karuzeli (bez zawijania, jeśli działa też zwykłe przełączanie)
    for (int i = 1; i < P_COUNT; i++) {
      int q = pos + i;
      if (q >= P_COUNT && cfg.autoRotate) break;
      int p = ORDER[q % P_COUNT];
      if (inGroup(p)) return go(p);
    }
    if (!cfg.autoRotate) return;
    // koniec bloku karuzeli – pierwsza zwykła strona za początkiem karuzeli
    int fpos = orderPos(firstGroupPage());
    for (int i = 1; i <= P_COUNT; i++) {
      int p = ORDER[(fpos + i) % P_COUNT];
      if (pageEnabled(p) && !inGroup(p)) return go(p);
    }
    return;
  }
  for (int i = 1; i <= P_COUNT; i++) {
    int p = ORDER[(pos + i) % P_COUNT];
    if (!pageEnabled(p)) continue;
    if (grp && inGroup(p)) {
      if (p != firstGroupPage()) continue;  // strony karuzeli pokazywane razem, od pierwszej
    }
    return go(p);
  }
}

static void fmtPrice(double p, char *out, size_t n) {
  char raw[32];
  if (p >= 1000) snprintf(raw, sizeof(raw), "%.0f", p);
  else if (p >= 1) snprintf(raw, sizeof(raw), "%.2f", p);
  else if (p > 0) {
    int dec = constrain(3 - (int)floor(log10(p)), 2, 10);
    snprintf(raw, sizeof(raw), "%.*f", dec, p);
  } else snprintf(raw, sizeof(raw), "0");
  if (p < 1000) {
    strlcpy(out, raw, n);
    return;
  }
  int len = strlen(raw), o = 0;
  for (int i = 0; i < len && o < (int)n - 2; i++) {
    out[o++] = raw[i];
    int rem = len - i - 1;
    if (rem > 0 && rem % 3 == 0) out[o++] = ' ';
  }
  out[o] = 0;
}

static bool in(int x, int y, int bx, int by, int bw, int bh) { return x >= bx && x < bx + bw && y >= by && y < by + bh; }

// ======================================================================
//  Ekran startowy / konfiguracja
// ======================================================================
// Logo Lumen Desk: zaokrąglony kwadrat z gradientem, świecący pierścień („soczewka”) i punkt światła
static void lumenLogo(float cx, float cy, float s, uint8_t a = 255) {
  if (s < 2) return;
  glow(cx, cy, s * 2.2f, TH.accent, (uint8_t)(55 * a / 255));
  rrectV(cx - s, cy - s, 2 * s, 2 * s, s * 0.48f, TH.accent, TH.accent2, a);
  rrectStroke(cx - s, cy - s, 2 * s, 2 * s, s * 0.48f, hex(0xFFFFFF), (uint8_t)(70 * a / 255));
  ring(cx, cy, s * 0.46f, max(1.5f, s * 0.13f), hex(0xFFFFFF), (uint8_t)(235 * a / 255));
  glow(cx, cy, s * 0.5f, hex(0xFFFFFF), (uint8_t)(120 * a / 255));
  circle(cx, cy, s * 0.15f, hex(0xFFFFFF), a);
  arc(cx, cy, s * 0.72f, max(1.0f, s * 0.06f), 300, 345, hex(0xFFFFFF), (uint8_t)(150 * a / 255));
}

static const float LOGO_Y = 82, LOGO_S = 30;

static void wordmark(int y, uint8_t a) {
  int w = textW(F26, "Lumen Desk");
  int x = text(F26, "Lumen ", 160 - w / 2, y, TH.text, AL_L, a);
  text(F26, "Desk", x, y, TH.accent, AL_L, a);
}

void drawSplash(const char *l1, const char *l2, int progress) {
  UI::bg();
  lumenLogo(160, LOGO_Y, LOGO_S);
  ring(160, LOGO_Y, 48, 1.5f, TH.accent, 70);
  wordmark(148, 255);
  text(F11, "v" FW_VERSION "  ·  ESP32-C5  ·  Wi-Fi 6", 160, 166, TH.text3, AL_C);
  if (l1) text(F16, l1, 160, 196, TH.text, AL_C);
  if (l2) text(F13, l2, 160, 214, TH.text2, AL_C);
  if (progress >= 0) UI::progress(90, 226, 140, 4, progress / 100.0f, TH.accent);
  gfx->flush();
}

volatile bool uiHold = false;

// Ekran aktualizacji: źródło, etap, postęp (pierścień wokół ikony i pasek), rozmiar, ostrzeżenie
void drawUpdateScreen(uint8_t src, uint8_t stage, int pct, uint32_t done, uint32_t total, const char *info) {
  UI::bg();
  bool err = stage == UPD_ST_ERROR, ok = stage == UPD_ST_DONE;
  uint16_t col = err ? TH.bad : ok ? TH.good : TH.accent;
  const float cx = 160, cy = 62, R = 36;
  glow(cx, cy, 70, col, 70);
  circle(cx, cy, R - 4, TH.card1, 230);
  ring(cx, cy, R, 3, TH.stroke, 60);
  if (!err && pct > 0) arc(cx, cy, R, 3.5f, 0, 360.0f * min(pct, 100) / 100, col, 255);
  const char *ic = err ? IC_CIRCLEX : ok ? IC_CIRCLECHECK : src == UPD_SRC_GITHUB ? IC_DOWNLOAD : src == UPD_SRC_USB ? IC_USB : IC_CLOUDUP;
  iconC(I30, ic, cx, cy, col);
  text(F20, tr("Aktualizacja oprogramowania", "Software update"), 160, 128, TH.text, AL_C);
  char b[64];
  const char *from = src == UPD_SRC_GITHUB ? tr("z GitHuba", "from GitHub") : src == UPD_SRC_USB ? tr("przez kabel USB", "over USB") : tr("z panelu www", "from the web panel");
  if (src == UPD_SRC_GITHUB && info && !err) snprintf(b, sizeof b, "%s  ·  v%s  →  %s", from, FW_VERSION, info);
  else snprintf(b, sizeof b, "%s  ·  %s v%s", from, tr("obecnie", "now"), FW_VERSION);
  text(F13, b, 160, 148, TH.text2, AL_C);
  // etap
  switch (stage) {
    case UPD_ST_CONNECT: snprintf(b, sizeof b, "%s", tr("Łączenie…", "Connecting…")); break;
    case UPD_ST_DOWNLOAD:
      snprintf(b, sizeof b, "%s  %d%%", src == UPD_SRC_GITHUB ? tr("Pobieranie", "Downloading") : tr("Odbieranie pliku", "Receiving the file"), pct);
      break;
    case UPD_ST_VERIFY: snprintf(b, sizeof b, "%s", tr("Sprawdzanie pliku…", "Verifying the file…")); break;
    case UPD_ST_WRITE: snprintf(b, sizeof b, "%s", tr("Zapisywanie…", "Saving…")); break;
    case UPD_ST_DONE: snprintf(b, sizeof b, "%s", tr("Gotowe – uruchamiam ponownie", "Done – restarting")); break;
    default: snprintf(b, sizeof b, "%s", info && *info ? info : tr("Aktualizacja nieudana", "Update failed")); break;
  }
  text(F16, b, 160, 176, col, AL_C);
  if (!err) {
    UI::progress(40, 188, 240, 6, (stage >= UPD_ST_VERIFY ? 100 : pct) / 100.0f, col);
    if (total) {
      snprintf(b, sizeof b, "%.1f / %.1f MB", done / 1048576.0f, total / 1048576.0f);
      text(F11, b, 160, 210, TH.text3, AL_C);
    }
  } else text(F13, tr("Urządzenie działa dalej na obecnej wersji.", "The device keeps running the current version."), 160, 200, TH.text2, AL_C);
  if (!err && !ok) {
    const char *w = tr("Nie wyłączaj zasilania i nie odłączaj kabla", "Do not power off or unplug");
    int tw = textW(F11, w) + 20;
    text(I16, IC_ALERT, 160 - tw / 2, 232, TH.warn);
    text(F11, w, 160 - tw / 2 + 20, 230, TH.warn);
  }
  gfx->flush();
  if (ok) uiHold = true;
}

static float easeOutBack(float t) {
  const float c1 = 1.70158f, c3 = c1 + 1;
  float u = t - 1;
  return 1 + c3 * u * u * u + c1 * u * u;
}

// Animowane intro przy starcie (~1,4 s)
void bootIntro() {
  const int N = 34;
  for (int k = 0; k <= N; k++) {
    uint32_t t0 = millis();
    float t = (float)k / N;
    auto seg = [&](float a, float b) { return constrain((t - a) / (b - a), 0.0f, 1.0f); };
    UI::bg();
    float e0 = seg(0.0f, 0.45f);
    glow(160, LOGO_Y, 40 + 90 * e0, TH.accent, (uint8_t)(60 * e0));
    float sc = easeOutBack(seg(0.05f, 0.5f));
    lumenLogo(160, LOGO_Y, LOGO_S * sc, (uint8_t)(255 * seg(0.05f, 0.3f)));
    float e1 = seg(0.25f, 0.75f);
    if (e1 > 0) {
      float ee = 1 - (1 - e1) * (1 - e1) * (1 - e1);
      arc(160, LOGO_Y, 48, 2, 0, 360 * ee, TH.accent, 200);
      float an = 360 * ee * 0.0174533f;
      glow(160 + sinf(an) * 48, LOGO_Y - cosf(an) * 48, 12, TH.accent, (uint8_t)(200 * (1 - seg(0.75f, 1.0f))));
      if (e1 >= 1) ring(160, LOGO_Y, 48, 1.5f, TH.accent, 70);
    }
    float e2 = seg(0.45f, 0.8f);
    if (e2 > 0) wordmark(148 + (int)(8 * (1 - e2)), (uint8_t)(255 * e2));
    float e3 = seg(0.65f, 0.95f);
    if (e3 > 0) text(F11, "v" FW_VERSION "  ·  ESP32-C5  ·  Wi-Fi 6", 160, 166, TH.text3, AL_C, (uint8_t)(255 * e3));
    gfx->flush();
    while (millis() - t0 < 40) {
      backlightLoop();
      delay(2);
    }
  }
}

static void stepNum(int cx, int cy, const char *n) {
  circle(cx, cy, 10, TH.accent, 60);
  text(F13B, n, cx, cy + 5, TH.accent, AL_C);
}

static void drawSetup() {
  UI::bg();
  UI::status(IC_WIFI, tr("Konfiguracja Wi-Fi", "Wi-Fi setup"));
  UI::card(10, 36, 196, 194);
  stepNum(30, 58, "1");
  text(F13, tr("Połącz telefon z siecią", "Connect your phone to"), 48, 55, TH.text2);
  text(F13B, apSsid.c_str(), 48, 73, TH.text);
  stepNum(30, 108, "2");
  text(F13, tr("Otwórz w przeglądarce", "Open in your browser"), 48, 105, TH.text2);
  text(F16, "192.168.4.1", 48, 125, TH.accent);
  stepNum(30, 158, "3");
  text(F13, tr("Wybierz sieć domową", "Choose your network"), 48, 155, TH.text2);
  text(F13, tr("i zapisz – gotowe", "and save – done"), 48, 173, TH.text2);
  if (cfg.ssid.length()) {
    String s = String(tr("Brak połączenia: ", "Can't connect: ")) + cfg.ssid;
    text(F11, s.c_str(), 22, 205, TH.warn);
    text(F11, tr("Ponawiam co minutę", "Retrying every minute"), 22, 220, TH.text3);
  }
  UI::card(214, 36, 96, 194);
  rrect(220, 50, 84, 84, 10, hex(0xFFFFFF));
  String q = "WIFI:S:" + apSsid + ";T:nopass;;";
  drawQR(q.c_str(), 222, 52, 80, COL_BLACK, COL_WHITE);
  text(F13B, tr("Zeskanuj", "Scan"), 262, 160, TH.text, AL_C);
  text(F11, tr("aby połączyć", "to connect"), 262, 176, TH.text3, AL_C);
}

// ======================================================================
//  Zegar cyfrowy
// ======================================================================
static void clockSlide(int &kind, int &idx);
static void clockTicker(int kind, int idx);

static void drawClock() {
  if (!timeValid()) {
    text(F20, tr("Synchronizacja czasu…", "Syncing time…"), 160, 120, TH.text2, AL_C);
    return;
  }
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  struct tm t = nowTm();
  char b[64];
  snprintf(b, sizeof(b), "%s, %d %s", dayName(t.tm_wday), t.tm_mday, monthGen(t.tm_mon));
  if (b[0] >= 'a' && b[0] <= 'z') b[0] -= 32;
  text(F16, b, 16, 32, TH.text2);
  int dateEnd = 16 + textW(F16, b);
  bool on = WiFi.status() == WL_CONNECTED;
  text(I16, IC_WIFI, 304, 33, on ? TH.text3 : TH.bad, AL_R);
  int rx = 284;
  if (svcApOn) {  // hotspot włączony – ikona obok Wi-Fi
    text(I16, IC_RADIO, rx, 33, TH.accent, AL_R);
    rx -= 22;
  }
  if (anyAlarmOn()) {
    text(I16, IC_ALARM, rx, 33, TH.text3, AL_R);
    rx -= 22;
  }
  // miasto w prawym górnym rogu
  String city = cfg.city;
  while (city.length() > 2 && textW(F13, city.c_str()) > rx - dateEnd - 34) city.remove(city.length() - 1);
  if (city.length()) {
    int cw = textW(F13, city.c_str());
    text(F13, city.c_str(), rx, 31, TH.text2, AL_R);
    text(I16, IC_PIN, rx - cw - 3, 33, TH.accent, AL_R);
  }

  int h = cfg.h24 ? t.tm_hour : (t.tm_hour % 12 ? t.tm_hour % 12 : 12);
  char hm[8];
  snprintf(hm, sizeof(hm), "%02d:%02d", h, t.tm_min);
  if (!cfg.h24 && h < 10) memmove(hm, hm + 1, strlen(hm));
  textV(N104, hm, 160, 130, hex(0xFFFFFF), mix(TH.text, TH.accent, 150), AL_C);
  if (!cfg.h24) text(F13B, t.tm_hour < 12 ? "AM" : "PM", 300, 58, TH.text3, AL_R);

  // pasek sekund
  if (cfg.showSeconds) {
    float p = (t.tm_sec + tv.tv_usec / 1e6f) / 60.0f;
    int bx = 40, bw = 240, by = 146;
    rrect(bx, by, bw, 3, 1, TH.stroke, 22);
    int fw = max(3, (int)(bw * p));
    hgrad(bx, by, fw, 3, mix(TH.accent, TH.bg0, 120), TH.accent);
    glow(bx + fw, by + 1, 10, TH.accent, 120);
    circle(bx + fw, by + 1.5f, 3, hex(0xFFFFFF));
  }

  // karta pod zegarem: pogoda albo notowania (cfg.clockCard), zmiana co cfg.clockCardSec
  int kind = 0, idx = 0;
  clockSlide(kind, idx);
  if (kind) {
    clockTicker(kind, idx);
    return;
  }
  // karta pogody z wybranymi informacjami (cfg.clockInfo)
  DATA_LOCK();
  WeatherData w = weather;
  DATA_UNLOCK();
  UI::card(12, 162, 296, 68);
  if (w.valid) {
    struct Item {
      const char *icon;
      char txt[24];
      uint16_t col;
    } it[9];
    int n = 0;
    auto add = [&](uint16_t bit, const char *icon, uint16_t col, const char *fmt, ...) {
      if (!(cfg.clockInfo & bit) || n >= 9) return;
      va_list ap;
      va_start(ap, fmt);
      vsnprintf(it[n].txt, sizeof(it[n].txt), fmt, ap);
      va_end(ap);
      it[n].icon = icon;
      it[n].col = col;
      n++;
    };
    add(CI_MAXMIN, nullptr, TH.text2, "↑%.0f°  ↓%.0f°", w.dMax[0], w.dMin[0]);
    add(CI_FEELS, IC_THERMO, TH.text2, "%s %.0f°", tr("odczuwalna", "feels"), w.feels);
    add(CI_HUM, IC_DROPLET, TH.text2, "%.0f%%", w.hum);
    add(CI_WIND, IC_WIND, TH.text2, "%.0f %s", w.wind, unitW());
    add(CI_PRESS, IC_GAUGE, TH.text2, "%.0f hPa", w.pressure);
    if (w.aqValid) add(CI_AQI, IC_LEAF, w.aqi <= 40 ? TH.good : w.aqi <= 60 ? TH.warn : TH.bad, "AQI %d", w.aqi);
    add(CI_UV, IC_SUNDIM, w.uv < 3 ? TH.good : w.uv < 6 ? TH.warn : TH.bad, "UV %.1f", w.uv);
    if (cfg.clockInfo & CI_SUN) {
      char now5[6];
      snprintf(now5, sizeof(now5), "%02d:%02d", t.tm_hour, t.tm_min);
      bool beforeSet = strcmp(now5, w.sunset) < 0 && strcmp(now5, w.sunrise) >= 0;
      add(CI_SUN, beforeSet ? IC_SUNSET : IC_SUNRISE, hex(0xFFB020), "%s", beforeSet ? w.sunset : w.sunrise);
    }
    add(CI_RAIN, IC_UMBRELLA, TH.blue, "%d%%", w.dPrec[0]);
    // więcej niż 3 – przewijaj po 3 co 4 s
    int first = 0;
    if (n > 3) first = ((time(nullptr) / 4) % ((n + 2) / 3)) * 3;
    int shown = min(3, n - first), colW = 0;
    for (int i = 0; i < shown; i++) colW = max(colW, textW(F13, it[first + i].txt) + (it[first + i].icon ? 20 : 0));
    int ly0 = shown == 1 ? 202 : shown == 2 ? 193 : 186;
    for (int i = 0; i < shown; i++) {
      Item &x = it[first + i];
      int y = ly0 + i * 17;
      text(F13, x.txt, 298, y, x.col, AL_R);
      if (x.icon) text(I16, x.icon, 298 - textW(F13, x.txt) - 4, y + 2, x.col == TH.text2 ? TH.text3 : x.col, AL_R);
    }
    UI::wicon(46, 196, 22, w.code, w.isDay);
    char tb[16];
    snprintf(tb, sizeof(tb), "%.0f°", w.temp);
    text(F26, tb, 80, 200, TH.text);
    String desc = weatherDesc(w.code);
    int maxW = 298 - colW - 12 - 80;
    if (textW(F13, desc.c_str()) > maxW) {
      while (desc.length() > 2 && textW(F13, (desc + "…").c_str()) > maxW) desc.remove(desc.length() - 1);
      desc += "…";
    }
    text(F13, desc.c_str(), 80, 219, TH.text2);
  } else {
    const char *msg = apMode ? tr("Brak sieci", "No network") : w.err[0] ? w.err : tr("Pobieranie pogody…", "Loading weather…");
    text(F13, msg, 160, 201, w.err[0] && !apMode ? TH.warn : TH.text2, AL_C);
  }
}

// ======================================================================
//  Zegar analogowy (tarcza w pamięci podręcznej, płynna wskazówka sekundowa)
// ======================================================================
static const float ACX = 112, ACY = 121, AR = 102;

static void drawDialStatic(const struct tm &t) {
  UI::bg();
  glow(ACX, ACY, AR + 26, TH.accent, 26);
  circleV(ACX, ACY, AR, hex(0x1B2540), hex(0x0D1322));
  ring(ACX, ACY, AR - 0.5f, 1.2f, TH.stroke, 40);
  for (int i = 0; i < 60; i++) {
    float a = i * 6 * 0.0174533f, s = sinf(a), c = -cosf(a);
    if (i % 5 == 0) {
      bool q = i % 15 == 0;
      float r0 = AR - (q ? 17 : 13), r1 = AR - 6;
      line(ACX + s * r0, ACY + c * r0, ACX + s * r1, ACY + c * r1, q ? 3.2f : 2.4f, q ? TH.accent : TH.text);
    } else {
      circle(ACX + s * (AR - 7), ACY + c * (AR - 7), 1.0f, TH.text3);
    }
  }
  const char *num[] = {"12", "3", "6", "9"};
  text(F16, num[0], ACX, ACY - AR + 40, TH.text2, AL_C);
  text(F16, num[1], ACX + AR - 32, ACY + 6, TH.text2, AL_C);
  text(F16, num[2], ACX, ACY + AR - 26, TH.text2, AL_C);
  text(F16, num[3], ACX - AR + 32, ACY + 6, TH.text2, AL_C);
  // panel boczny
  char b[32];
  strlcpy(b, dayName(t.tm_wday), sizeof(b));
  if (b[0] >= 'a' && b[0] <= 'z') b[0] -= 32;
  text(F13B, b, 268, 48, TH.text2, AL_C);
  snprintf(b, sizeof(b), "%d", t.tm_mday);
  textV(N48, b, 268, 100, hex(0xFFFFFF), TH.accent, AL_C);
  text(F13, monthGen(t.tm_mon), 268, 120, TH.text2, AL_C);
  DATA_LOCK();
  WeatherData w = weather;
  DATA_UNLOCK();
  if (w.valid) {
    UI::card(226, 140, 84, 88);
    UI::wicon(268, 170, 18, w.code, w.isDay);
    snprintf(b, sizeof(b), "%.0f°", w.temp);
    text(F20, b, 268, 216, TH.text, AL_C);
  }
}

static void hand(float ang, float len, float tail, float w, uint16_t c, bool shadow) {
  float s = sinf(ang), co = -cosf(ang);
  if (shadow) line(ACX - s * tail + 2, ACY - co * tail + 3, ACX + s * len + 2, ACY + co * len + 3, w + 1, hex(0x000000), 90);
  line(ACX - s * tail, ACY - co * tail, ACX + s * len, ACY + co * len, w, c);
}

static void drawAnalog() {
  if (!timeValid()) {
    UI::bg();
    text(F20, tr("Synchronizacja czasu…", "Syncing time…"), 160, 120, TH.text2, AL_C);
    return;
  }
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  struct tm t = nowTm();
  int key = t.tm_yday * 10000 + cfg.theme * 1000 + (weather.valid ? weather.code : 999) + (int)weather.temp * 7;
  if (!dialBuf) dialBuf = (uint16_t *)ps_malloc(320 * 240 * 2);
  if (dialBuf && key != dialKey) {
    drawDialStatic(t);
    memcpy(dialBuf, G::fb, 320 * 240 * 2);
    dialKey = key;
  } else if (dialBuf) memcpy(G::fb, dialBuf, 320 * 240 * 2);
  else drawDialStatic(t);
  float sec = t.tm_sec + tv.tv_usec / 1e6f;
  float ma = (t.tm_min + sec / 60.0f) * 6 * 0.0174533f;
  float ha = ((t.tm_hour % 12) + t.tm_min / 60.0f) * 30 * 0.0174533f;
  float sa = sec * 6 * 0.0174533f;
  hand(ha, 54, 10, 7, TH.text, true);
  hand(ma, 82, 12, 5, TH.text, true);
  hand(sa, 90, 20, 2, TH.accent2, false);
  circle(ACX, ACY, 5.5f, TH.accent2);
  circle(ACX, ACY, 2, TH.bg0);
}

// ======================================================================
//  Pogoda
// ======================================================================
static const char *windDirName(float d) {
  static const char *n[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  return n[(int)((d + 22.5f) / 45) % 8];
}

static void tile(int x, int y, int w, int h, const char *icon, uint16_t ic, const char *val, const char *lbl) {
  UI::card(x, y, w, h, 12);
  text(I16, icon, x + 9, y + 21, ic);
  text(F13B, val, x + 30, y + 19, TH.text);
  text(F11, lbl, x + 10, y + 35, TH.text3);
}

static void drawWeather() {
  DATA_LOCK();
  WeatherData w = weather;
  DATA_UNLOCK();
  UI::status(IC_PIN, cfg.city.c_str());
  if (!w.valid) {
    text(F20, tr("Brak danych pogodowych", "No weather data"), 160, 115, TH.text2, AL_C);
    text(F13, w.err[0] ? w.err : tr("Pobieranie… (miasto ustawisz w panelu WWW)", "Loading… (set the city in the web panel)"), 160, 140, w.err[0] ? TH.warn : TH.text3, AL_C);
    return;
  }
  glow(64, 82, 70, TH.accent, 30);
  UI::wicon(64, 82, 40, w.code, w.isDay);
  char b[48];
  snprintf(b, sizeof(b), "%.0f°", w.temp);
  textV(N64, b, 124, 96, hex(0xFFFFFF), UI::tempCol(toC(w.temp)));
  text(F16, weatherDesc(w.code), 126, 118, TH.text);
  snprintf(b, sizeof(b), "%s %.0f°   ↑%.0f°  ↓%.0f°", tr("Odczuwalna", "Feels"), w.feels, w.dMax[0], w.dMin[0]);
  text(F11, b, 126, 135, TH.text2);

  char v[24];
  snprintf(v, sizeof(v), "%.0f%%", w.hum);
  tile(12, 146, 94, 42, IC_DROPLET, TH.blue, v, tr("wilgotność", "humidity"));
  snprintf(v, sizeof(v), "%.0f %s", w.wind, unitW());
  snprintf(b, sizeof(b), "%s %s", tr("wiatr", "wind"), windDirName(w.windDir));
  tile(113, 146, 94, 42, IC_WIND, TH.accent, v, b);
  snprintf(v, sizeof(v), "%.0f hPa", w.pressure);
  tile(214, 146, 94, 42, IC_GAUGE, TH.accent2, v, tr("ciśnienie", "pressure"));
  snprintf(v, sizeof(v), "%.1f", w.uv);
  uint16_t uvc = w.uv < 3 ? TH.good : w.uv < 6 ? TH.warn : TH.bad;
  const char *uvl = w.uv < 3 ? tr("UV niski", "UV low") : w.uv < 6 ? tr("UV średni", "UV moderate") : tr("UV wysoki", "UV high");
  tile(12, 192, 94, 42, IC_SUNDIM, uvc, v, uvl);
  if (w.aqValid) {
    uint16_t c = w.aqi <= 40 ? TH.good : w.aqi <= 60 ? TH.warn : TH.bad;
    const char *l = w.aqi <= 20 ? tr("b. dobre", "very good")
                    : w.aqi <= 40 ? tr("dobre", "good")
                    : w.aqi <= 60 ? tr("umiarkowane", "moderate")
                    : w.aqi <= 80 ? tr("złe", "poor")
                                  : tr("b. złe", "very poor");
    snprintf(v, sizeof(v), "AQI %d", w.aqi);
    snprintf(b, sizeof(b), "%s", l);
    tile(113, 192, 94, 42, IC_LEAF, c, v, b);
  } else tile(113, 192, 94, 42, IC_LEAF, TH.text3, "–", tr("powietrze", "air"));
  // najbliższe wydarzenie słońca
  struct tm t = nowTm();
  char now5[6];
  snprintf(now5, sizeof(now5), "%02d:%02d", t.tm_hour, t.tm_min);
  bool beforeSet = strcmp(now5, w.sunset) < 0 && strcmp(now5, w.sunrise) >= 0;
  tile(214, 192, 94, 42, beforeSet ? IC_SUNSET : IC_SUNRISE, hex(0xFFB020), beforeSet ? w.sunset : w.sunrise,
       beforeSet ? tr("zachód", "sunset") : tr("wschód", "sunrise"));
}

// ======================================================================
//  Prognoza
// ======================================================================
static void drawForecast() {
  DATA_LOCK();
  WeatherData w = weather;
  DATA_UNLOCK();
  UI::status(IC_UMBRELLA, tr("Prognoza", "Forecast"), cfg.city.c_str());
  if (!w.valid) {
    text(F20, tr("Brak danych", "No data"), 160, 120, TH.text2, AL_C);
    if (w.err[0]) text(F13, w.err, 160, 144, TH.warn, AL_C);
    return;
  }
  UI::card(10, 32, 300, 84);
  const int gx = 22, gy = 46, gw = 276, gh = 40;
  float mn = w.hT[0], mx = w.hT[0];
  int imn = 0, imx = 0;
  for (int i = 1; i < 24; i++) {
    if (w.hT[i] < mn) mn = w.hT[i], imn = i;
    if (w.hT[i] > mx) mx = w.hT[i], imx = i;
  }
  // opady
  for (int i = 0; i < 24; i++)
    if (w.hP[i] >= 5) {
      int bh = w.hP[i] * 14 / 100 + 2, bx = gx + i * gw / 24;
      rrect(bx + 2, gy + gh + 12 - bh, gw / 24 - 4, bh, 2, TH.blue, 110);
    }
  float pad = max(1.0f, (mx - mn) * 0.15f);
  uint16_t lc = UI::tempCol(toC((mx + mn) / 2));
  chart(w.hT, 24, gx, gy, gw, gh, lc, true, 2.4f, mn - pad, mx + pad);
  auto PX = [&](int i) { return gx + (float)i * (gw - 1) / 23; };
  auto PY = [&](int i) { return gy + (gh - 1) * (1 - (w.hT[i] - (mn - pad)) / ((mx + pad) - (mn - pad))); };
  char b[16];
  snprintf(b, sizeof(b), "%.0f°", mx);
  text(F11, b, constrain((int)PX(imx), 30, 290), PY(imx) - 6, TH.text, AL_C);
  snprintf(b, sizeof(b), "%.0f°", mn);
  text(F11, b, constrain((int)PX(imn), 30, 290), PY(imn) + 16, TH.text2, AL_C);
  glow(PX(0), PY(0), 9, lc, 140);
  circle(PX(0), PY(0), 3.5f, hex(0xFFFFFF));
  for (int i = 0; i < 24; i += 6) {
    snprintf(b, sizeof(b), i == 0 ? tr("teraz", "now") : "%02d", (w.hStart + i) % 24);
    text(F11, b, i == 0 ? gx : gx + i * gw / 24 + 6, 110, TH.text3, i == 0 ? AL_L : AL_C);
  }
  // 5 dni – paski zakresu temperatur
  float gMin = w.dMin[0], gMax = w.dMax[0];
  for (int i = 1; i < 5; i++) gMin = min(gMin, w.dMin[i]), gMax = max(gMax, w.dMax[i]);
  if (gMax - gMin < 1) gMax = gMin + 1;
  for (int i = 0; i < 5; i++) {
    int y = 122 + i * 23, by = y + 11;
    if (i) rect(18, y, 284, 1, TH.stroke, 14);
    text(F13B, i == 0 ? tr("Dziś", "Today") : dayShort(w.dWday[i]), 18, by + 5, i == 0 ? TH.text : TH.text2);
    UI::wicon(76, by, 9, w.dCode[i], true);
    if (w.dPrec[i] >= 20) {
      snprintf(b, sizeof(b), "%d%%", w.dPrec[i]);
      text(F11, b, 94, by + 4, TH.blue);
    }
    snprintf(b, sizeof(b), "%.0f°", w.dMin[i]);
    text(F13, b, 156, by + 5, TH.text2, AL_R);
    int bx = 164, bw = 100;
    rrect(bx, by - 2, bw, 5, 2, TH.stroke, 22);
    int s0 = bx + (int)((w.dMin[i] - gMin) / (gMax - gMin) * bw), s1 = bx + (int)((w.dMax[i] - gMin) / (gMax - gMin) * bw);
    s1 = max(s1, s0 + 6);
    G::setClip(s0, 0, s1 - s0, 240);
    hgrad(s0, by - 2, s1 - s0, 5, UI::tempCol(toC(w.dMin[i])), UI::tempCol(toC(w.dMax[i])));
    G::resetClip();
    circle(s0 + 2.5f, by + 0.5f, 2.5f, UI::tempCol(toC(w.dMin[i])));
    circle(s1 - 2.5f, by + 0.5f, 2.5f, UI::tempCol(toC(w.dMax[i])));
    snprintf(b, sizeof(b), "%.0f°", w.dMax[i]);
    text(F13B, b, 300, by + 5, TH.text, AL_R);
  }
}

// ======================================================================
//  Notowania (krypto + waluty)
// ======================================================================
static int perFor(uint8_t page) {
  return constrain(page == P_CRYPTO ? cfg.cryptoPer : page == P_STOCKS ? cfg.stocksPer : cfg.fxPer, 1, 4);
}
// czas jednego kroku notowań: w karuzeli z własnym czasem – czas karuzeli
static uint32_t stepMs(uint8_t page) {
  bool carousel = groupCount() > 1 && inGroup(page);
  return (carousel && cfg.groupSec ? cfg.groupSec : cfg.tickerSec) * 1000UL;
}

static int tickCount(uint8_t page) {
  int n;
  DATA_LOCK();
  n = page == P_CRYPTO ? crypto.n : page == P_STOCKS ? stocks.n : fx.n;
  DATA_UNLOCK();
  if (n <= 0) return 1;
  int per = perFor(page);
  return per == 1 ? n : (n + per - 1) / per;
}

static void tickAdvance(uint8_t page, bool force) {
  if (force || millis() - tickAt > stepMs(page)) {
    int c = tickCount(page);
    int old = tickIdx;
    tickIdx = (tickIdx + 1) % max(1, c);
    tickAt = millis();
    if (tickIdx != old) {
      transDir = 2;
      needRedraw = true;
    }
  }
}

static void noData(const char *err, const char *loading) {
  bool e = err && *err;
  text(I30, e ? IC_INFO : IC_REFRESH, 160, 104, e ? TH.warn : TH.text3, AL_C);
  text(F16, e ? err : loading, 160, 134, e ? TH.warn : TH.text2, AL_C);
  if (e) text(F13, tr("Ponawiam automatycznie", "Retrying automatically"), 160, 154, TH.text3, AL_C);
}

static const char *ccySym(const String &vs, bool &suffix) {
  suffix = false;
  if (vs == "usd") return "$";
  if (vs == "eur") return "€";
  if (vs == "gbp") return "£";
  suffix = true;
  if (vs == "pln") return "zł";
  return nullptr;
}

// widok pojedynczej pozycji
static void tickerHero(bool isFx, const char *sym, const char *name, const char *priceStr, const char *pre, const char *suf, float ch,
                       const char *chLbl, const float *sp, int spN, const char *hi, const char *lo, const char *rangeLbl,
                       const char *note = nullptr) {
  if (isFx) UI::flagBadge(30, 56, 17, sym);
  else UI::coinBadge(30, 56, 17, sym);
  text(F20, sym, 56, 54, TH.text);
  text(F11, name, 57, 70, TH.text2);
  UI::changePill(ch, 308, 42, chLbl);
  // cena
  const AAFont *pf = &N48;
  int pw = UI::priceW(*pf, priceStr) + (pre ? textW(*pf, pre) : 0);
  if (pw > 280) pf = &N34;
  int x = 14;
  if (pre) x = text(*pf, pre, x, 122, TH.text2) + 2;
  x = UI::price(*pf, priceStr, x, 122, TH.text);
  if (suf) text(F16, suf, x + 6, 122, TH.text2);
  // wykres
  UI::card(10, 134, 300, 76);
  if (spN > 1) {
    uint16_t lc = sp[spN - 1] >= sp[0] ? TH.good : TH.bad;
    chart(sp, spN, 18, 157, 284, 46, lc, true, 2.2f);
    float mn = sp[0], mx = sp[0];
    for (int i = 1; i < spN; i++) mn = min(mn, sp[i]), mx = max(mx, sp[i]);
    float pad = (mx - mn) * 0.08f;
    float ly = 157 + 45 * (1 - (sp[spN - 1] - (mn - pad)) / max(1e-9f, (mx + pad) - (mn - pad)));
    glow(301, ly, 10, lc, 150);
    circle(301, ly, 3.2f, hex(0xFFFFFF));
  }
  UI::pill(18, 140, textW(F11, rangeLbl) + 12, 15, TH.stroke, 22);
  text(F11, rangeLbl, 24, 151, TH.text2);
  if (note) text(F11, note, 302, 151, TH.text3, AL_R);
  // max / min
  int y = 228;
  x = text(F11, "MAX ", 14, y, TH.text3);
  text(F13B, hi, x, y, TH.text);
  int wl = textW(F13B, lo);
  text(F13B, lo, 306, y, TH.text, AL_R);
  text(F11, "MIN ", 306 - wl, y, TH.text3, AL_R);
}

static void tickerRow(int y, int rh, bool isFx, const char *sym, const char *name, const char *priceStr, float ch, const float *sp, int spN) {
  UI::card(10, y, 300, rh - 5, 12);
  int h = rh - 5, my = y + h / 2;
  char b[16];
  snprintf(b, sizeof(b), "%+.2f%%", ch);
  uint16_t cc = ch >= 0 ? TH.good : TH.bad;
  if (h >= 80) {  // 2 pozycje: duży wiersz z szerokim wykresem
    if (isFx) UI::flagBadge(34, y + 26, 17, sym);
    else UI::coinBadge(34, y + 26, 17, sym);
    text(F20, sym, 60, y + 25, TH.text);
    text(F11, name, 61, y + 40, TH.text3);
    UI::price(F26, priceStr, 300, y + 30, TH.text, AL_R);
    int pw = textW(F13B, b) + 34;
    UI::pill(300 - pw, y + 37, pw, 20, cc, 45);
    iconC(I16, ch >= 0 ? IC_TRENDUP : IC_TRENDDOWN, 300 - pw + 14, y + 47, cc);
    text(F13B, b, 300 - 8, y + 52, cc, AL_R);
    if (spN > 1) chart(sp, spN, 20, y + 60, 280, h - 66, cc, true, 1.8f);
  } else if (h >= 56) {  // 3 pozycje
    if (isFx) UI::flagBadge(32, my, 15, sym);
    else UI::coinBadge(32, my, 15, sym);
    text(F20, sym, 56, my + 1, TH.text);
    text(F11, name, 57, my + 16, TH.text3);
    if (spN > 1) chart(sp, spN, 150, my - 16, 64, 32, cc, true, 1.8f);
    UI::price(F16, priceStr, 302, my + 1, TH.text, AL_R);
    text(F13B, b, 302, my + 18, cc, AL_R);
  } else {  // 4 pozycje
    if (isFx) UI::flagBadge(30, my, 13, sym);
    else UI::coinBadge(30, my, 13, sym);
    text(F16, sym, 50, my - 1, TH.text);
    text(F11, name, 50, my + 13, TH.text3);
    if (spN > 1) chart(sp, spN, 140, my - 12, 64, 24, cc, true, 1.6f);
    UI::price(F13B, priceStr, 302, my - 1, TH.text, AL_R);
    text(F11, b, 302, my + 13, cc, AL_R);
  }
}

static void drawCrypto() {
  static CryptoData c;
  DATA_LOCK();
  c = crypto;
  DATA_UNLOCK();
  String vs = cfg.vs;
  vs.toLowerCase();
  String VS = vs;
  VS.toUpperCase();
  if (!c.valid) {
    UI::status(IC_BITCOIN, tr("Kryptowaluty", "Crypto"));
    noData(c.err, tr("Pobieranie kursów…", "Loading prices…"));
    return;
  }
  bool d7 = cfg.cryptoChart == 1;
  bool suffix;
  const char *cs = ccySym(vs, suffix);
  if (perFor(P_CRYPTO) == 1) {
    int i = tickIdx % c.n;
    Coin &k = c.c[i];
    char sub[12];
    snprintf(sub, sizeof(sub), "%d / %d", i + 1, c.n);
    UI::status(IC_BITCOIN, tr("Kryptowaluty", "Crypto"), c.n > 1 ? sub : nullptr);
    const float *sp = d7 ? k.s7 : k.s24;
    int spN = d7 ? k.n7 : k.n24;
    double hi = k.high, lo = k.low;
    if (d7 && spN > 1) {
      hi = lo = sp[0];
      for (int j = 1; j < spN; j++) hi = max(hi, (double)sp[j]), lo = min(lo, (double)sp[j]);
    }
    char p[32], h[32], l[32];
    fmtPrice(k.price, p, sizeof(p));
    fmtPrice(hi, h, sizeof(h));
    fmtPrice(lo, l, sizeof(l));
    tickerHero(false, k.sym, k.name, p, suffix ? nullptr : cs, suffix ? (cs ? cs : VS.c_str()) : nullptr, k.change, "24h", sp, spN, h, l,
               d7 ? tr("7 DNI", "7D") : "24H");
    UI::dots(c.n, i, 238, TH.accent2);
    return;
  }
  int per = perFor(P_CRYPTO), pages = (c.n + per - 1) / per, pg = tickIdx % pages;
  UI::status(IC_BITCOIN, tr("Kryptowaluty", "Crypto"), VS.c_str());
  int first = pg * per, cnt = min(per, c.n - first), top = 34, rh = (232 - top) / per;
  for (int j = 0; j < cnt; j++) {
    Coin &k = c.c[first + j];
    char p[32];
    fmtPrice(k.price, p, sizeof(p));
    tickerRow(top + j * rh, rh, false, k.sym, k.name, p, k.change, d7 ? k.s7 : k.s24, d7 ? k.n7 : k.n24);
  }
  if (pages > 1) UI::dots(pages, pg);
}

static void drawStocks() {
  static StockData d;
  DATA_LOCK();
  d = stocks;
  DATA_UNLOCK();
  static const char *RL[] = {"1D", "5D", "1M"};
  const char *rl = RL[cfg.stocksRange > 2 ? 0 : cfg.stocksRange];
  if (!d.valid) {
    UI::status(IC_TRENDUP, tr("Spółki", "Stocks"));
    noData(d.err, tr("Pobieranie notowań…", "Loading quotes…"));
    return;
  }
  auto pre = [](const char *c, bool &suf) -> const char * {
    suf = false;
    if (!strcmp(c, "USD")) return "$";
    if (!strcmp(c, "EUR")) return "€";
    if (!strcmp(c, "GBP")) return "£";
    suf = true;
    if (!strcmp(c, "PLN")) return "zł";
    return c;
  };
  if (perFor(P_STOCKS) == 1) {
    int i = tickIdx % d.n;
    Stock &k = d.st[i];
    char sub[12];
    snprintf(sub, sizeof(sub), "%d / %d", i + 1, d.n);
    UI::status(IC_TRENDUP, tr("Spółki", "Stocks"), d.n > 1 ? sub : nullptr);
    char p[32], h[32], l[32];
    fmtPrice(k.price, p, sizeof(p));
    fmtPrice(k.high, h, sizeof(h));
    fmtPrice(k.low, l, sizeof(l));
    bool suf;
    const char *c = pre(k.ccy, suf);
    String nm = k.name;
    while (nm.length() > 2 && textW(F11, nm.c_str()) > 140) nm.remove(nm.length() - 1);
    tickerHero(false, k.sym, nm.c_str(), p, suf ? nullptr : c, suf ? c : nullptr, k.change, rl, k.s, k.n, h, l, rl,
               k.closed ? tr("rynek zamknięty", "market closed") : nullptr);
    UI::dots(d.n, i, 238, TH.accent2);
    return;
  }
  int per = perFor(P_STOCKS), pages = (d.n + per - 1) / per, pg = tickIdx % pages;
  UI::status(IC_TRENDUP, tr("Spółki", "Stocks"), rl);
  int first = pg * per, cnt = min(per, d.n - first), top = 34, rh = (232 - top) / per;
  for (int j = 0; j < cnt; j++) {
    Stock &k = d.st[first + j];
    char p[32];
    fmtPrice(k.price, p, sizeof(p));
    String nm = k.name;
    while (nm.length() > 2 && textW(F11, nm.c_str()) > 80) nm.remove(nm.length() - 1);
    tickerRow(top + j * rh, rh, false, k.sym, nm.c_str(), p, k.change, k.s, k.n);
  }
  if (pages > 1) UI::dots(pages, pg);
}

static void drawFx() {
  static FxData f;
  DATA_LOCK();
  f = fx;
  DATA_UNLOCK();
  String base = cfg.fxBase;
  base.toUpperCase();
  if (!f.valid) {
    UI::status(IC_BANKNOTE, tr("Kursy walut", "Exchange rates"));
    noData(f.err, tr("Pobieranie kursów…", "Loading rates…"));
    return;
  }
  char sub[32], note[24];
  snprintf(sub, sizeof(sub), "1 %s =", base.c_str());
  snprintf(note, sizeof(note), "%s %.2s.%.2s", tr("EBC", "ECB"), f.date + 8, f.date + 5);
  UI::status(IC_BANKNOTE, tr("Kursy walut", "Exchange rates"), sub);
  if (perFor(P_FX) == 1) {
    int i = tickIdx % f.n;
    float ch = f.prev[i] ? (f.rate[i] / f.prev[i] - 1) * 100 : 0;
    float hi = f.hist[i][0], lo = f.hist[i][0];
    for (int j = 1; j < f.histN; j++) hi = max(hi, f.hist[i][j]), lo = min(lo, f.hist[i][j]);
    char p[24], h[24], l[24];
    const char *fmt = f.rate[i] >= 100 ? "%.2f" : "%.4f";
    snprintf(p, sizeof(p), fmt, f.rate[i]);
    snprintf(h, sizeof(h), fmt, hi);
    snprintf(l, sizeof(l), fmt, lo);
    char rl[16];
    snprintf(rl, sizeof(rl), "%d %s", f.histN, tr("DNI", "DAYS"));
    tickerHero(true, f.sym[i], UI::ccyName(f.sym[i]), p, nullptr, f.sym[i], ch, tr("1 dzień", "1 day"), f.hist[i], f.histN, h, l, rl, note);
    UI::dots(f.n, i, 238, TH.accent2);
    return;
  }
  int per = perFor(P_FX), pages = (f.n + per - 1) / per, pg = tickIdx % pages;
  int first = pg * per, cnt = min(per, f.n - first), top = 34, rh = (232 - top) / per;
  for (int j = 0; j < cnt; j++) {
    int i = first + j;
    float ch = f.prev[i] ? (f.rate[i] / f.prev[i] - 1) * 100 : 0;
    char p[24];
    snprintf(p, sizeof(p), f.rate[i] >= 100 ? "%.2f" : "%.4f", f.rate[i]);
    tickerRow(top + j * rh, rh, true, f.sym[i], UI::ccyName(f.sym[i]), p, ch, f.hist[i], f.histN);
  }
  if (pages > 1) UI::dots(pages, pg);
}

// ---------- karta pod zegarem: krypto / spółki / waluty ----------
static void clockSlide(int &kind, int &idx) {
  DATA_LOCK();
  int nc = crypto.valid ? crypto.n : 0, ns = stocks.valid ? stocks.n : 0, nf = fx.valid ? fx.n : 0;
  DATA_UNLOCK();
  int cnt[4] = {(cfg.clockCard & 1) ? 1 : 0, (cfg.clockCard & 2) ? nc : 0, (cfg.clockCard & 4) ? ns : 0, (cfg.clockCard & 8) ? nf : 0};
  int total = cnt[0] + cnt[1] + cnt[2] + cnt[3];
  kind = idx = 0;
  if (!total) return;  // nic gotowego – pogoda (albo „pobieranie…”)
  int slot = (int)((time(nullptr) / max<int>(1, cfg.clockCardSec)) % total);
  for (int k = 0; k < 4; k++) {
    if (slot < cnt[k]) {
      kind = k, idx = slot;
      return;
    }
    slot -= cnt[k];
  }
}

static void clockTicker(int kind, int idx) {
  const int y = 162, rh = 73;  // karta 68 px – układ „3 pozycje”
  if (kind == 1) {
    DATA_LOCK();
    Coin k = crypto.c[idx % max<int>(1, crypto.n)];
    DATA_UNLOCK();
    char p[32];
    fmtPrice(k.price, p, sizeof(p));
    bool d7 = cfg.cryptoChart == 1;
    tickerRow(y, rh, false, k.sym, k.name, p, k.change, d7 ? k.s7 : k.s24, d7 ? k.n7 : k.n24);
  } else if (kind == 2) {
    DATA_LOCK();
    Stock k = stocks.st[idx % max<int>(1, stocks.n)];
    DATA_UNLOCK();
    char p[32];
    fmtPrice(k.price, p, sizeof(p));
    String nm = k.name;
    while (nm.length() > 2 && textW(F11, nm.c_str()) > 80) nm.remove(nm.length() - 1);
    tickerRow(y, rh, false, k.sym, nm.c_str(), p, k.change, k.s, k.n);
  } else {
    static FxData f;
    DATA_LOCK();
    f = fx;
    DATA_UNLOCK();
    int i = idx % max<int>(1, f.n);
    float ch = f.prev[i] ? (f.rate[i] / f.prev[i] - 1) * 100 : 0;
    char p[24];
    snprintf(p, sizeof(p), f.rate[i] >= 100 ? "%.2f" : "%.4f", f.rate[i]);
    tickerRow(y, rh, true, f.sym[i], UI::ccyName(f.sym[i]), p, ch, f.hist[i], f.histN);
  }
}

// ======================================================================
//  Album
// ======================================================================
static void scanPhotos() {
  photos.clear();
  auto scan = [](fs::FS &fs, const char *pre) {
    File d = fs.open("/photos");
    if (!d || !d.isDirectory()) return;
    File f;
    while ((f = d.openNextFile())) {
      String n = f.name();
      String l = n;
      l.toLowerCase();
      if (!f.isDirectory() && (l.endsWith(".jpg") || l.endsWith(".jpeg"))) photos.push_back(String(pre) + "/photos/" + n);
      f.close();
    }
  };
  scan(LittleFS, "fs:");
  if (sdOk) scan(SD, "sd:");
  photosDirty = false;
  photoLoaded = false;
  if (photoIdx >= (int)photos.size()) photoIdx = -1;
}

static JPEGDEC jpeg;
static int jOffX, jOffY;
// Odczyt strumieniowy omija wariant JPEGDEC::open(File&), który może nie być
// dostępny w bibliotece skompilowanej dla ESP32-C5.
static int32_t jpegRead(JPEGFILE *handle, uint8_t *buffer, int32_t length) {
  return ((File *)handle->fHandle)->read(buffer, length);
}
static int32_t jpegSeek(JPEGFILE *handle, int32_t position) {
  return ((File *)handle->fHandle)->seek(position);
}
static int jpegDraw(JPEGDRAW *p) {
  int w = p->iWidthUsed ? p->iWidthUsed : p->iWidth;
  for (int yy = 0; yy < p->iHeight; yy++) {
    int dy = p->y + yy + jOffY;
    if (dy < 0 || dy >= SCREEN_H) continue;
    for (int xx = 0; xx < w; xx++) {
      int dx = p->x + xx + jOffX;
      if (dx < 0 || dx >= SCREEN_W) continue;
      photoBuf[dy * SCREEN_W + dx] = p->pPixels[yy * p->iWidth + xx];
    }
  }
  return 1;
}

static bool loadPhoto(const String &p) {
  if (!photoBuf) photoBuf = (uint16_t *)ps_malloc(SCREEN_W * SCREEN_H * 2);
  if (!photoBuf) return false;
  memset(photoBuf, 0, SCREEN_W * SCREEN_H * 2);
  fs::FS &fs = p.startsWith("sd:") ? (fs::FS &)SD : (fs::FS &)LittleFS;
  File f = fs.open(p.substring(3), "r");
  if (!f) return false;
  bool ok = false;
  if (jpeg.open((void *)&f, f.size(), nullptr, jpegRead, jpegSeek, jpegDraw)) {
    int w = jpeg.getWidth(), h = jpeg.getHeight(), opt = 0, s = 1;
    while (s < 8 && (w / (s * 2) >= SCREEN_W && h / (s * 2) >= SCREEN_H)) s *= 2;
    opt = s == 2 ? JPEG_SCALE_HALF : s == 4 ? JPEG_SCALE_QUARTER : s == 8 ? JPEG_SCALE_EIGHTH : 0;
    jOffX = (SCREEN_W - w / s) / 2;
    jOffY = (SCREEN_H - h / s) / 2;
    jpeg.setPixelType(RGB565_LITTLE_ENDIAN);
    ok = jpeg.decode(0, 0, opt);
    jpeg.close();
  }
  f.close();
  return ok;
}

static void drawPhoto() {
  if (photosDirty) scanPhotos();
  if (photos.empty()) {
    UI::status(IC_IMAGE, tr("Album", "Photos"));
    UI::card(40, 50, 240, 160);
    text(I30, IC_IMAGE, 160, 104, TH.text3, AL_C);
    text(F16, tr("Brak zdjęć", "No photos yet"), 160, 136, TH.text, AL_C);
    text(F13, tr("Wgraj je w panelu WWW", "Upload them in the web panel"), 160, 158, TH.text2, AL_C);
    String u = ipString();
    text(F13B, u.c_str(), 160, 184, TH.accent, AL_C);
    return;
  }
  if (!photoLoaded || photoShownAt == 0 || photoNext) {
    photoNext = false;
    photoIdx = (photoIdx + 1) % photos.size();
    photoLoaded = loadPhoto(photos[photoIdx]);
    photoShownAt = millis();
  }
  if (photoLoaded) memcpy(G::fb, photoBuf, SCREEN_W * SCREEN_H * 2);
  else {
    UI::bg();
    text(F16, tr("Błąd odczytu zdjęcia", "Cannot read photo"), 160, 120, TH.bad, AL_C);
  }
  if (cfg.photoClock && timeValid()) {
    struct tm t = nowTm();
    for (int i = 0; i < 72; i++) rect(0, 168 + i, 320, 1, hex(0x000000), i * 150 / 72);
    char b[8], d[40];
    snprintf(b, sizeof(b), "%02d:%02d", cfg.h24 ? t.tm_hour : (t.tm_hour % 12 ? t.tm_hour % 12 : 12), t.tm_min);
    text(N34, b, 16, 222, hex(0xFFFFFF));
    snprintf(d, sizeof(d), "%s, %d %s", dayName(t.tm_wday), t.tm_mday, monthGen(t.tm_mon));
    text(F13, d, 304, 220, hex(0xE5E7EB), AL_R);
  }
}

// ======================================================================
//  Odliczanie
// ======================================================================
static void drawCountdown() {
  UI::status(IC_GIFT, tr("Odliczanie", "Countdown"));
  struct tm tg = {};
  int Y, M, D, h = 0, m = 0;
  if (sscanf(cfg.cdDate.c_str(), "%d-%d-%dT%d:%d", &Y, &M, &D, &h, &m) < 3 || !timeValid()) {
    text(F16, tr("Ustaw datę w panelu WWW", "Set a date in the web panel"), 160, 120, TH.text2, AL_C);
    return;
  }
  tg.tm_year = Y - 1900;
  tg.tm_mon = M - 1;
  tg.tm_mday = D;
  tg.tm_hour = h;
  tg.tm_min = m;
  tg.tm_isdst = -1;
  time_t target = mktime(&tg);
  long diff = (long)difftime(target, time(nullptr));
  text(F20, cfg.cdLabel.length() ? cfg.cdLabel.c_str() : tr("Wigilia", "Christmas Eve"), 160, 58, TH.text, AL_C);
  char b[48];
  snprintf(b, sizeof(b), "%d %s %04d, %02d:%02d", D, monthGen(M - 1), Y, h, m);
  text(F13, b, 160, 76, TH.text2, AL_C);
  if (diff <= 0) {
    glow(160, 150, 110, TH.accent, 60);
    text(I30, IC_PARTY, 160, 140, TH.accent2, AL_C);
    text(F26, tr("To już!", "It's time!"), 160, 180, TH.text, AL_C);
    return;
  }
  long days = diff / 86400;
  snprintf(b, sizeof(b), "%ld", days);
  glow(150, 130, 100, TH.accent, 36);
  int wn = textW(N104, b);
  const char *dl = days == 1 ? tr("dzień", "day") : tr("dni", "days");
  int wd = textW(F20, dl);
  int x0 = 160 - (wn + 8 + wd) / 2;
  textV(N104, b, x0, 166, hex(0xFFFFFF), TH.accent);
  text(F20, dl, x0 + wn + 8, 166, TH.text2);
  long hh = (diff % 86400) / 3600, mm = (diff % 3600) / 60, ss = diff % 60;
  const char *lbl[] = {tr("godz.", "hrs"), tr("min", "min"), tr("sek", "sec")};
  long val[] = {hh, mm, ss};
  for (int i = 0; i < 3; i++) {
    int x = 40 + i * 84;
    UI::card(x, 180, 72, 50, 12);
    snprintf(b, sizeof(b), "%02ld", val[i]);
    text(F26, b, x + 36, 210, i == 2 ? TH.accent : TH.text, AL_C);
    text(F11, lbl[i], x + 36, 224, TH.text3, AL_C);
  }
}

// ======================================================================
//  Monitor PC
// ======================================================================
static void gaugeV2(int cx, int cy, int r, float pct, const char *label, const char *sub) {
  float p = constrain(pct, 0.f, 100.f);
  uint16_t c = UI::loadCol(p);
  arc(cx, cy, r, 8, 225, 495, TH.stroke, 26);
  if (p > 0.5f) arc(cx, cy, r, 8, 225, 225 + 270 * p / 100, c);
  char v[8];
  snprintf(v, sizeof(v), "%.0f", p);
  int w = textW(F26, v);
  text(F26, v, cx - 4, cy + 9, TH.text, AL_C);
  text(F11, "%", cx - 4 + w / 2 + 1, cy + 9, TH.text2);
  text(F11, label, cx, cy + r - 2, TH.text2, AL_C);
  if (sub) text(F11, sub, cx, cy + r + 13, TH.text3, AL_C);
}

static void drawPc() {
  DATA_LOCK();
  PcData p = pc;
  DATA_UNLOCK();
  bool fresh = p.ever && millis() - p.lastMs < 15000;
  UI::status(IC_MONITOR, tr("Monitor PC", "PC monitor"), fresh ? p.name : nullptr);
  if (!fresh) {
    UI::card(20, 44, 280, 180);
    text(I30, IC_MONITOR, 160, 92, TH.text3, AL_C);
    text(F16, tr("Brak danych z komputera", "No data from your PC"), 160, 122, TH.text, AL_C);
    text(F13, tr("Uruchom na komputerze:", "Run on your computer:"), 160, 146, TH.text2, AL_C);
    rrect(56, 156, 208, 26, 8, hex(0x000000), 90);
    text(F13B, "python pc_monitor.py", 160, 174, TH.accent, AL_C);
    String a = ipString();
    text(F13, a.c_str(), 160, 204, TH.text2, AL_C);
    return;
  }
  char s1[24], s2[24], s3[24];
  if (p.cpuT >= 0) snprintf(s1, sizeof(s1), "%.0f°C", p.cpuT);
  if (p.ramTotalGb > 0) snprintf(s2, sizeof(s2), "%.1f / %.0f GB", p.ramUsedGb, p.ramTotalGb);
  gaugeV2(58, 80, 40, p.cpu, "CPU", p.cpuT >= 0 ? s1 : nullptr);
  gaugeV2(160, 80, 40, p.ram, "RAM", p.ramTotalGb > 0 ? s2 : nullptr);
  if (p.gpu >= 0) {
    if (p.gpuT >= 0) snprintf(s3, sizeof(s3), "%.0f°C", p.gpuT);
    gaugeV2(262, 80, 40, p.gpu, "GPU", p.gpuT >= 0 ? s3 : nullptr);
  } else if (p.disk >= 0) gaugeV2(262, 80, 40, p.disk, tr("Dysk", "Disk"), nullptr);
  UI::card(10, 146, 300, 86);
  text(F11, tr("OBCIĄŻENIE CPU", "CPU LOAD"), 20, 162, TH.text3);
  if (p.histN > 1) chart(p.hist, p.histN, 20, 168, 186, 56, TH.accent, true, 2.0f, 0, 100);
  auto spd = [](float kb, char *o) {
    if (kb >= 1024) sprintf(o, "%.1f MB/s", kb / 1024);
    else sprintf(o, "%.0f kB/s", kb);
  };
  char a[20];
  rect(216, 156, 1, 66, TH.stroke, 18);
  text(I16, IC_DOWN, 224, 178, TH.good);
  spd(p.down, a);
  text(F13B, a, 244, 176, TH.text);
  text(F11, tr("pobieranie", "download"), 244, 190, TH.text3);
  text(I16, IC_UP, 224, 212, TH.accent2);
  spd(p.up, a);
  text(F13B, a, 244, 210, TH.text);
  text(F11, tr("wysyłanie", "upload"), 244, 224, TH.text3);
}

// ======================================================================
//  Minutnik / stoper / pomodoro
// ======================================================================
static uint32_t tmElapsed() { return tmAcc + (tmRunning ? millis() - tmStart : 0); }
static uint32_t pomoLen() { return (pomoBreak ? cfg.pomoBreak : cfg.pomoWork) * 60000UL; }

static void tmFinished() {
  tmRunning = false;
  playMelody(MEL_DONE, MEL_DONE_N, 3);
  ledFlash(0x00FF40, 200, 10);
  if (tmMode == 2) {
    if (!pomoBreak) pomoCount++;
    pomoBreak = !pomoBreak;
    tmAcc = 0;
    tmStart = millis();
    tmRunning = true;
    showNotification("Pomodoro", pomoBreak ? tr("Czas na przerwę!", "Break time!") : tr("Wracamy do pracy!", "Back to work!"),
                     TH.accent2, 8, false);
  } else {
    tmAcc = 0;
    showNotification(tr("Minutnik", "Timer"), tr("Czas minął!", "Time is up!"), TH.accent2, 30, false);
  }
}

static void timerTick() {
  if (!tmRunning || tmMode == 1) return;
  uint32_t len = tmMode == 0 ? tmSet : pomoLen();
  if (tmElapsed() >= len) tmFinished();
}

// przyciski: x środka
static const int TB_Y = 212;
static const int TB_RESET = 48, TB_MINUS = 104, TB_PLAY = 160, TB_PLUS = 216, TB_SKIP = 272;

static void roundBtn(int cx, int cy, int r, const char *icon, bool primary, bool enabled = true) {
  if (primary) {
    glow(cx, cy, r + 14, TH.accent, 70);
    circleV(cx, cy, r, mix(TH.accent, hex(0xFFFFFF), 40), TH.accent);
    iconC(I22, icon, cx, cy, TH.bg0);
  } else {
    circle(cx, cy, r, TH.card0, 235);
    ring(cx, cy, r - 0.5f, 1, TH.stroke, 30);
    iconC(I16, icon, cx, cy, enabled ? TH.text : TH.text3);
  }
}

static void drawTimer() {
  // przełącznik trybów
  const char *modes[] = {tr("Minutnik", "Timer"), tr("Stoper", "Stopwatch"), "Pomodoro"};
  rrect(12, 6, 296, 28, 14, TH.card0, 230);
  rrect(14 + tmMode * 98, 8, 96, 24, 12, TH.accent);
  for (int i = 0; i < 3; i++) text(F13B, modes[i], 62 + i * 98, 25, i == tmMode ? TH.bg0 : TH.text2, AL_C);

  uint32_t el = tmElapsed(), len = 0, show;
  if (tmMode == 1) show = el;
  else {
    len = tmMode == 0 ? tmSet : pomoLen();
    show = el >= len ? 0 : len - el + 999;
  }
  // pierścień postępu
  const int cx = 160, cy = 112, r = 70;
  ring(cx, cy, r, 7, TH.stroke, 24);
  float p = tmMode == 1 ? (el % 60000) / 60000.0f : (len ? min(1.0f, (float)el / len) : 0);
  uint16_t rc = tmMode == 2 && pomoBreak ? TH.good : TH.accent;
  if (p > 0.002f) {
    arc(cx, cy, r, 7, 0, 360 * p, rc);
    float a = 360 * p * 0.0174533f;
    glow(cx + sinf(a) * r, cy - cosf(a) * r, 12, rc, 140);
    circle(cx + sinf(a) * r, cy - cosf(a) * r, 3, hex(0xFFFFFF));
  }
  uint32_t s = show / 1000;
  char b[16];
  if (s >= 3600) snprintf(b, sizeof(b), "%lu:%02lu:%02lu", s / 3600, (s / 60) % 60, s % 60);
  else snprintf(b, sizeof(b), "%02lu:%02lu", s / 60, s % 60);
  text(s >= 3600 ? N34 : N40, b, cx, cy + 14, tmRunning ? TH.text : TH.text2, AL_C);
  char l[32];
  if (tmMode == 1) snprintf(l, sizeof(l), ".%lu", (show % 1000) / 100);
  else if (tmMode == 2)
    snprintf(l, sizeof(l), "%s  ·  %d", pomoBreak ? tr("przerwa", "break") : tr("skupienie", "focus"), pomoCount);
  else snprintf(l, sizeof(l), "%s", tmRunning ? tr("odliczanie", "running") : tr("ustaw czas", "set time"));
  text(F13, l, cx, cy + 36, tmMode == 2 && pomoBreak ? TH.good : TH.text3, AL_C);
  // przyciski
  roundBtn(TB_RESET, TB_Y, 18, IC_RESET, false);
  if (tmMode == 0) {
    roundBtn(TB_MINUS, TB_Y, 18, IC_MINUS, false, !tmRunning);
    roundBtn(TB_PLUS, TB_Y, 18, IC_PLUS, false, !tmRunning);
  }
  if (tmMode == 2) roundBtn(TB_SKIP, TB_Y, 18, IC_SKIP, false);
  roundBtn(TB_PLAY, TB_Y, 22, tmRunning ? IC_PAUSE : IC_PLAY, true);
}

static bool timerTap(int x, int y) {
  if (y < 40) {
    int m = constrain((x - 14) / 98, 0, 2);
    if (m != tmMode) {
      tmMode = m;
      tmRunning = false;
      tmAcc = 0;
      pomoBreak = false;
    }
    return true;
  }
  if (y < 186) return false;
  auto hit = [&](int cx) { return abs(x - cx) < 27; };
  if (hit(TB_PLAY)) {
    if (tmRunning) {
      tmAcc += millis() - tmStart;
      tmRunning = false;
    } else {
      tmStart = millis();
      tmRunning = true;
    }
  } else if (hit(TB_RESET)) {
    tmRunning = false;
    tmAcc = 0;
    if (tmMode == 2) pomoBreak = false, pomoCount = 0;
  } else if (tmMode == 0 && !tmRunning && hit(TB_MINUS)) {
    if (tmSet > 60000) tmSet -= 60000;
  } else if (tmMode == 0 && !tmRunning && hit(TB_PLUS)) {
    if (tmSet < 180 * 60000UL) tmSet += 60000;
  } else if (tmMode == 2 && hit(TB_SKIP)) {
    tmAcc = pomoLen();
    tmStart = millis();
    timerTick();
  }
  return true;
}

// ======================================================================
//  Skaner Wi-Fi
// ======================================================================
static void scanTick() {
  if (curPage != P_WIFISCAN || apMode) return;
  int r = WiFi.scanComplete();
  if (scanning && r >= 0) {
    scanNets.clear();
    for (int i = 0; i < r; i++) scanNets.push_back({WiFi.SSID(i), WiFi.RSSI(i), WiFi.channel(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN});
    std::sort(scanNets.begin(), scanNets.end(), [](const ScanNet &a, const ScanNet &b) { return a.rssi > b.rssi; });
    WiFi.scanDelete();
    scanning = false;
    needRedraw = true;
  } else if (scanning && r == WIFI_SCAN_FAILED) {
    scanning = false;
  }
  if (!scanning && (lastScan == 0 || millis() - lastScan > 20000)) {
    if (WiFi.scanNetworks(true, true) == WIFI_SCAN_RUNNING) scanning = true;
    lastScan = millis();
  }
}

static void sigBars(int x, int y, int rssi, uint16_t c) {
  int lvl = rssi >= -55 ? 4 : rssi >= -65 ? 3 : rssi >= -75 ? 2 : rssi >= -85 ? 1 : 0;
  for (int i = 0; i < 4; i++) {
    int h = 4 + i * 3;
    rrect(x + i * 5, y - h, 3, h, 1, i < lvl ? c : TH.stroke, i < lvl ? 255 : 40);
  }
}

static void drawWifiScan() {
  int n24 = 0, n5 = 0;
  for (auto &n : scanNets) (n.ch > 14 ? n5 : n24)++;
  char sub[40];
  snprintf(sub, sizeof(sub), "2.4 GHz: %d  ·  5 GHz: %d%s", n24, n5, scanning ? "  ·  …" : "");
  UI::status(IC_RADIO, tr("Wi-Fi", "Wi-Fi"), sub);
  if (scanNets.empty()) {
    text(I30, IC_RADIO, 160, 110, TH.text3, AL_C);
    text(F16, scanning ? tr("Skanowanie…", "Scanning…") : tr("Brak sieci", "No networks"), 160, 140, TH.text2, AL_C);
    return;
  }
  UI::card(10, 32, 300, 200);
  String cur = WiFi.SSID();
  int y = 54;
  for (size_t i = 0; i < scanNets.size() && i < 9; i++, y += 21) {
    auto &n = scanNets[i];
    if (i) rect(20, y - 15, 280, 1, TH.stroke, 12);
    uint16_t c = n.rssi > -60 ? TH.good : n.rssi > -75 ? TH.warn : TH.bad;
    sigBars(20, y + 1, n.rssi, c);
    String s = n.ssid.length() ? n.ssid : String(tr("(ukryta)", "(hidden)"));
    while (s.length() > 2 && textW(F13, s.c_str()) > 140) s.remove(s.length() - 1);
    bool mine = n.ssid == cur && n.ssid.length();
    int x = text(mine ? F13B : F13, s.c_str(), 46, y, mine ? TH.accent : TH.text);
    if (mine) text(I16, IC_CHECK, x + 4, y + 2, TH.accent);
    bool g5 = n.ch > 14;
    UI::pill(196, y - 11, 32, 15, g5 ? TH.accent2 : TH.stroke, g5 ? 70 : 30);
    text(F11, g5 ? "5G" : "2.4", 212, y, g5 ? TH.text : TH.text2, AL_C);
    char b[16];
    snprintf(b, sizeof(b), "%d", n.ch);
    text(F11, b, 246, y, TH.text3, AL_C);
    snprintf(b, sizeof(b), "%d", n.rssi);
    text(F13B, b, 300, y, c, AL_R);
  }
}

// ======================================================================
//  System
// ======================================================================
static void drawSystem() {
  UI::status(IC_INFO, tr("System", "System"));
  char b[64];
  // karta Wi-Fi (przytrzymanie = hotspot)
  UI::card(10, 32, 200, 96);
  text(I16, IC_WIFI, 20, 54, TH.accent);
  String ss = apMode ? apSsid : WiFi.SSID();
  while (ss.length() > 2 && textW(F16, ss.c_str()) > 118) ss.remove(ss.length() - 1);
  text(F16, ss.c_str(), 42, 52, TH.text);
  // przycisk hotspotu obok Wi-Fi (dotknij)
  UI::pill(166, 39, 38, 20, svcApOn ? TH.accent : TH.stroke, svcApOn ? 255 : 36);
  iconC(I16, IC_RADIO, 185, 49, svcApOn ? TH.bg0 : TH.text2);
  snprintf(b, sizeof(b), "%d dBm  ·  %s %d  ·  %s", WiFi.RSSI(), tr("kanał", "ch"), WiFi.channel(), bandName());
  text(F11, b, 20, 69, TH.text2);
  String ip = ipString();
  text(F20, ip.c_str(), 20, 94, TH.accent);
  snprintf(b, sizeof(b), "%s.local", cfg.hostname.c_str());
  text(F11, b, 20, 109, TH.text3);
  // link do hotspotu: ikona + nazwa + stan + strzałka (dotknij)
  rect(20, 113, 180, 1, TH.stroke, 16);
  circle(28, 121, 7, svcApOn ? TH.accent : TH.stroke, svcApOn ? 255 : 40);
  iconC(I16, IC_RADIO, 28, 121, svcApOn ? TH.bg0 : TH.text2);
  text(F11, tr("Hotspot serwisowy", "Service hotspot"), 41, 125, TH.text);
  const char *st = svcApOn ? tr("wł.", "on") : tr("wył.", "off");
  line(195, 117, 199, 121, 1.4f, TH.text2);  // strzałka ›
  line(199, 121, 195, 125, 1.4f, TH.text2);
  text(F11, st, 189, 125, svcApOn ? TH.good : TH.text3, AL_R);

  UI::card(10, 134, 200, 98);
  uint32_t up = millis() / 1000;
  snprintf(b, sizeof(b), "%lud %luh %lum", (unsigned long)(up / 86400), (unsigned long)((up / 3600) % 24), (unsigned long)((up / 60) % 60));
  text(F11, tr("CZAS PRACY", "UPTIME"), 20, 152, TH.text3);
  text(F13B, b, 200, 152, TH.text, AL_R);
  struct Bar {
    const char *l;
    float used, tot;
    const char *u;
  } bars[] = {{"RAM", (float)(ESP.getHeapSize() - ESP.getFreeHeap()) / 1024, (float)ESP.getHeapSize() / 1024, "kB"},
              {"PSRAM", (float)(ESP.getPsramSize() - ESP.getFreePsram()) / 1048576, (float)ESP.getPsramSize() / 1048576, "MB"},
              {tr("PLIKI", "FILES"), LittleFS.usedBytes() / 1048576.0f, LittleFS.totalBytes() / 1048576.0f, "MB"}};
  int y = 172;
  for (auto &br : bars) {
    text(F11, br.l, 20, y, TH.text3);
    snprintf(b, sizeof(b), br.tot > 20 ? "%.0f / %.0f %s" : "%.1f / %.1f %s", br.used, br.tot, br.u);
    text(F11, b, 200, y, TH.text2, AL_R);
    UI::progress(20, y + 4, 180, 4, br.tot > 0 ? br.used / br.tot : 0, TH.accent);
    y += 20;
  }

  // karta QR panelu WWW
  UI::card(216, 32, 94, 200);
  String u = "http://" + ip + "/";
  drawQR(u.c_str(), 221, 37, 84, COL_BLACK, COL_WHITE);
  text(F13B, tr("Panel WWW", "Web panel"), 263, 140, TH.text, AL_C);
  text(F11, tr("zeskanuj", "scan with"), 263, 155, TH.text3, AL_C);
  text(F11, tr("telefonem", "your phone"), 263, 168, TH.text3, AL_C);
  iconC(I16, sdOk ? IC_DISK : IC_X, 236, 191, sdOk ? TH.good : TH.text3);
  text(F11, sdOk ? tr("karta SD", "SD card") : tr("brak SD", "no SD"), 248, 195, TH.text3);
  snprintf(b, sizeof(b), "%.0f°C · v%s", temperatureRead(), FW_VERSION);
  text(F11, b, 263, 222, TH.text3, AL_C);
}

// ======================================================================
//  Nakładki: menu, hotspot, powiadomienia, budzik
// ======================================================================
static void toggle(int x, int y, const char *icon, const char *lbl, bool on) {
  int w = textW(F11, lbl) + 34;
  UI::pill(x - w, y, w, 22, on ? TH.accent : TH.stroke, on ? 255 : 30);
  text(I16, icon, x - w + 8, y + 17, on ? TH.bg0 : TH.text2);
  text(F11, lbl, x - w + 27, y + 15, on ? TH.bg0 : TH.text2);
}

static const int LCOLS = 4, LCW = 72, LX0 = 52, LY0 = 70, LRH = 76, LT = 18;  // LT = pół boku kafelka
static const int LPER = 8;                       // 8 kafelków na stronę menu (2 rzędy po 4)
static const int LTILES = P_COUNT + 3;           // ekrany + Ekran, Dźwięk, Karuzela
static const int LPAGES = (LTILES + LPER - 1) / LPER;
static int launcherPg = 0;
static int setPage = -1;  // ekran, którego ustawienia są otwarte w menu (-1 = siatka)
static int setSub = 0;     // strona listy ustawień (po 4 wiersze)
static const int SET_DISPLAY = 100, SET_AUDIO = 101, SET_CAROUSEL = 102;  // ustawienia ogólne: ekran i dźwięk

static int tileAt(int x, int y) {
  if (y < 40 || y > 188 || x < LX0 - LCW / 2) return -1;
  int c = (x - (LX0 - LCW / 2)) / LCW, r = (y - (LY0 - 30)) / LRH;
  if (c < 0 || c >= LCOLS || r < 0 || r > 1) return -1;
  int k = launcherPg * LPER + r * LCOLS + c;
  if (k >= LTILES) return -1;
  return k < P_COUNT ? ORDER[k] : SET_DISPLAY + (k - P_COUNT);
}

static void drawLauncher() {
  UI::bg();
  rect(0, 0, 320, 240, TH.bg0, 120);
  text(F16, "Menu", 14, 23, TH.text);
  toggle(306, 6, IC_WIFI, "Hotspot", svcApOn);
  toggle(306 - textW(F11, "Hotspot") - 42, 6, IC_REFRESH, "Auto", cfg.autoRotate);
  if (launcherPg >= LPAGES) launcherPg = 0;
  for (int slot = 0; slot < LPER; slot++) {
    int k = launcherPg * LPER + slot;
    if (k >= LTILES) break;
    int c = slot % LCOLS, r = slot / LCOLS;
    int cx = LX0 + c * LCW, cy = LY0 + r * LRH;
    if (k >= P_COUNT) {  // kafelki ustawień ogólnych: Ekran, Dźwięk, Karuzela
      int j = k - P_COUNT;
      rrect(cx - LT, cy - LT, 2 * LT, 2 * LT, 10, TH.card1, 230);
      rrectStroke(cx - LT, cy - LT, 2 * LT, 2 * LT, 10, TH.accent, 200);
      iconC(I16, j == 0 ? IC_SUNMOON : j == 1 ? IC_VOLUME : IC_REFRESH, cx, cy, TH.accent);
      text(F11, j == 0 ? tr("Ekran", "Display") : j == 1 ? tr("Dźwięk", "Sound") : tr("Karuzela", "Carousel"), cx, cy + LT + 14, TH.text2, AL_C);
      continue;
    }
    int i = ORDER[k];
    bool en = pageEnabled(i);
    uint16_t a = hex(PAGE_COL[i][0]), b = hex(PAGE_COL[i][1]);
    if (i == curPage && en) glow(cx, cy, 32, a, 80);
    rrectV(cx - LT, cy - LT, 2 * LT, 2 * LT, 10, en ? a : TH.card0, en ? b : TH.card1, en ? 255 : 200);
    if (i == curPage) rrectStroke(cx - LT - 2, cy - LT - 2, 2 * LT + 4, 2 * LT + 4, 12, hex(0xFFFFFF), 200);
    iconC(I16, PAGE_ICON[i], cx, cy, en ? hex(0xFFFFFF) : TH.text3);
    if (!en) line(cx - 9, cy + 9, cx + 9, cy - 9, 1.6f, TH.text3, 200);  // przekreślenie = wyłączony
    if (inGroup(i) && groupCount() > 1) circle(cx + LT - 2, cy - LT + 2, 3.5f, TH.accent2), ring(cx + LT - 2, cy - LT + 2, 3.5f, 1.2f, TH.bg0);
    text(F11, cfg.lang == 1 ? PAGE_SHORT_EN[i] : PAGE_SHORT_PL[i], cx, cy + LT + 14, en ? TH.text2 : TH.text3, AL_C);
  }
  // przewijanie stron menu: strzałki i kropki
  for (int d = 0; d < 2; d++) {
    float x0 = d ? 266 : 14;
    UI::pill(x0, 196, 40, 26, TH.stroke, 60);
    float mx = x0 + 20, my = 209;
    float sx = d ? 1 : -1;
    line(mx - 3 * sx, my - 6, mx + 3 * sx, my, 2.0f, TH.text);
    line(mx + 3 * sx, my, mx - 3 * sx, my + 6, 2.0f, TH.text);
  }
  for (int p = 0; p < LPAGES; p++) {
    float dx = 160 + (p - (LPAGES - 1) / 2.0f) * 14;
    if (p == launcherPg) UI::pill(dx - 7, 205, 14, 6, TH.accent, 255);
    else circle(dx, 208, 3, TH.text3, 200);
  }
  text(F11, tr("Dotknij: wł. / wył.  ·  Przytrzymaj: ustawienia", "Tap: on / off  ·  Hold: settings"), 160, 234, TH.text3, AL_C);
}

static bool launcherTap(int x, int y) {
  if (y < 32) {
    int hsW = textW(F11, "Hotspot") + 34;
    if (x >= 306 - hsW) {
      if (svcApOn) serviceApSet(false);
      else {
        serviceApSet(true);
        launcherOpen = false;
        showApInfo = true;
        lastInteraction = millis();
      }
    } else if (x >= 306 - hsW - 8 - textW(F11, "Auto") - 34) {
      cfg.autoRotate = !cfg.autoRotate;
      configSave();
    }
    launcherAt = millis();
    return true;
  }
  if (y >= 190 && y <= 228 && (x < 70 || x > 250)) {  // strzałki stron menu
    launcherPg = (launcherPg + (x > 250 ? 1 : LPAGES - 1)) % LPAGES;
    transDir = x > 250 ? 1 : -1;
    launcherAt = millis();
    return true;
  }
  int i = tileAt(x, y);
  if (i >= SET_DISPLAY) {
    setPage = i;
    setSub = 0;
    transDir = 2;
    launcherAt = millis();
    return true;
  }
  if (i >= 0) {  // dotknięcie = włącz / wyłącz ekran
    bool en = pageEnabled(i);
    int cnt = 0;
    for (int k = 0; k < P_COUNT; k++) cnt += pageEnabled(k);
    if (en && cnt <= 1) soundError();  // ostatni włączony – nie wyłączaj
    else {
      cfg.pages ^= 1u << i;
      configSave();
    }
    launcherAt = millis();
    return true;
  }
  return true;
}

// ---------- ustawienia pojedynczego ekranu (przytrzymanie ikony w menu) ----------
struct SRow {
  const char *pl, *en;
  int (*get)();
  void (*set)(int);
  const int *vals;           // nullptr = przełącznik
  const char *const *lpl;    // podpisy wartości (PL)
  const char *const *len;    // podpisy wartości (EN)
  int n;
  void (*after)();
  uint8_t kind = 0;                 // 0 = przełącznik/wybór, 1 = suwak, 2 = krokowo (− wartość +)
  int lo = 0, hi = 100, step = 1;   // zakres dla suwaka i kroków
  bool wrap = false;                // kroki zawijane (np. godziny)
  bool time = false;                // wartość w minutach doby (HH:MM)
  const char *unit = nullptr;       // dopisek do wartości kroków (np. " s")
};
enum { K_TOG = 0, K_SLIDE = 1, K_STEP = 2, K_ACT = 3 };

static const int V_PER[] = {1, 2, 3, 4};
static const char *const L_PER_PL[] = {"duży widok", "2 na ekranie", "3 na ekranie", "4 na ekranie"};
static const char *const L_PER_EN[] = {"large view", "2 per screen", "3 per screen", "4 per screen"};
static const int V_REF[] = {1, 2, 5, 10, 15, 30, 60};
static const char *const L_REF[] = {"1 min", "2 min", "5 min", "10 min", "15 min", "30 min", "60 min"};
static const int V_FXREF[] = {30, 60, 180, 360, 720};
static const char *const L_FXREF_PL[] = {"30 min", "1 godz.", "3 godz.", "6 godz.", "12 godz."};
static const char *const L_FXREF_EN[] = {"30 min", "1 hour", "3 hours", "6 hours", "12 hours"};
static const int V_C7[] = {0, 1};
static const char *const L_C7_PL[] = {"24 godziny", "7 dni"};
static const char *const L_C7_EN[] = {"24 hours", "7 days"};
static const char *const L_SND_PL[] = {"proste", "syntezator"};
static const char *const L_SND_EN[] = {"simple", "synthesizer"};
static const int V_CARD[] = {1, 2, 4, 8, 3, 5, 9, 15};
static const char *const L_CARD_PL[] = {"pogoda", "krypto", "spółki", "waluty", "pogoda + krypto", "pogoda + spółki", "pogoda + waluty", "wszystko"};
static const char *const L_CARD_EN[] = {"weather", "crypto", "stocks", "currencies", "weather + crypto", "weather + stocks", "weather + FX", "everything"};
static const char *const L_FACE_PL[] = {"cyfrowy", "tarcza"};
static const char *const L_FACE_EN[] = {"digital", "analog"};
static const int V_SR[] = {0, 1, 2};
static const char *const L_SR_PL[] = {"1 dzień", "5 dni", "1 miesiąc"};
static const char *const L_SR_EN[] = {"1 day", "5 days", "1 month"};
static const int V_FD[] = {7, 30, 90};
static const char *const L_FD_PL[] = {"7 dni", "30 dni", "90 dni"};
static const char *const L_FD_EN[] = {"7 days", "30 days", "90 days"};
static const int V_UNIT[] = {0, 1};
static const char *const L_UNIT[] = {"°C, km/h", "°F, mph"};
static const int V_CI[] = {CI_MAXMIN, CI_MAXMIN | CI_FEELS | CI_AQI, CI_MAXMIN | CI_FEELS | CI_HUM | CI_WIND | CI_AQI, 0x1FF};
static const char *const L_CI_PL[] = {"minimalne", "standard", "szczegółowe", "wszystkie"};
static const char *const L_CI_EN[] = {"minimal", "standard", "detailed", "all"};
static const int V_PH[] = {5, 10, 15, 30, 60, 300};
static const char *const L_PH[] = {"5 s", "10 s", "15 s", "30 s", "60 s", "5 min"};
static const int V_PW[] = {15, 20, 25, 30, 45, 50, 60};
static const char *const L_PW[] = {"15 min", "20 min", "25 min", "30 min", "45 min", "50 min", "60 min"};
static const int V_PB[] = {3, 5, 10, 15, 20};
static const char *const L_PB[] = {"3 min", "5 min", "10 min", "15 min", "20 min"};

static const int V_THEME[] = {0, 1, 2, 3, 4, 5};
static const char *const L_THEME_PL[] = {"ocean", "zachód słońca", "mięta", "ametyst", "rubin", "retro bursztyn"};
static const char *const L_THEME_EN[] = {"ocean", "sunset", "mint", "amethyst", "ruby", "retro amber"};
static const int V_DAYS[] = {0x7F, 0x1F, 0x60};
static const char *const L_DAYS_PL[] = {"codziennie", "pon.–pt.", "weekend"};
static const char *const L_DAYS_EN[] = {"every day", "Mon–Fri", "weekend"};

static SRow mkSlide(const char *pl, const char *en, int (*g)(), void (*st)(int), int lo, int hi, int step, void (*after)() = nullptr) {
  SRow r = {pl, en, g, st, nullptr, nullptr, nullptr, 0, after};
  r.kind = K_SLIDE, r.lo = lo, r.hi = hi, r.step = step;
  return r;
}
static SRow mkTime(const char *pl, const char *en, int (*g)(), void (*st)(int), int step) {
  SRow r = {pl, en, g, st, nullptr, nullptr, nullptr, 0, nullptr};
  r.kind = K_STEP, r.lo = 0, r.hi = 1440 - step, r.step = step, r.wrap = true, r.time = true;
  return r;
}

// krok zależny od wartości: 1 s do 10 s, potem 5 s, od 60 s co 10 s
static int smartStep(int v, bool up) {
  if (up) return v < 10 ? 1 : v < 60 ? 5 : 10;
  return v <= 10 ? 1 : v <= 60 ? 5 : 10;
}

// zapisane lokalizacje jako lista wyboru (nazwy budowane przy rysowaniu)
static int V_LOC[MAX_LOCS];
static char L_LOCB[MAX_LOCS][20];
static const char *L_LOC[MAX_LOCS];
static int locPrep() {
  for (int i = 0; i < cfg.locCount; i++) {
    V_LOC[i] = i;
    const String &nm = cfg.locs[i].n;
    if (nm.length() <= 16) snprintf(L_LOCB[i], sizeof L_LOCB[i], "%s", nm.c_str());
    else {  // przytnij po pełnym znaku UTF-8
      int k = 15;
      while (k > 0 && (nm[k] & 0xC0) == 0x80) k--;
      snprintf(L_LOCB[i], sizeof L_LOCB[i], "%.*s…", k, nm.c_str());
    }
    L_LOC[i] = L_LOCB[i];
  }
  return cfg.locCount;
}
static int locCurrent() {
  for (int i = 0; i < cfg.locCount; i++)
    if (fabsf(cfg.locs[i].a - cfg.lat) < 0.0005f && fabsf(cfg.locs[i].o - cfg.lon) < 0.0005f) return i;
  return -1;
}
static void locUse(int i) {
  if (i < 0 || i >= cfg.locCount) return;
  cfg.city = cfg.locs[i].n, cfg.lat = cfg.locs[i].a, cfg.lon = cfg.locs[i].o;
  weather.valid = false;  // stare dane dotyczą innego miejsca
  netRequestRefresh();
}

// karuzela: przełącznik dla każdego ekranu (funkcje bez przechwytywania, więc szablon po numerze strony)
template <int P> static int grpGet() { return (int)((cfg.groupMask >> ORDER[P]) & 1); }
template <int P> static void grpSet(int v) {
  if (v) cfg.groupMask |= 1u << ORDER[P];
  else cfg.groupMask &= ~(1u << ORDER[P]);
}
typedef int (*GetFn)();
typedef void (*SetFn)(int);
static const GetFn GRP_GET[] = {grpGet<0>, grpGet<1>, grpGet<2>, grpGet<3>, grpGet<4>,  grpGet<5>, grpGet<6>,
                                grpGet<7>, grpGet<8>, grpGet<9>, grpGet<10>, grpGet<11>, grpGet<12>};
static const SetFn GRP_SET[] = {grpSet<0>, grpSet<1>, grpSet<2>, grpSet<3>, grpSet<4>,  grpSet<5>, grpSet<6>,
                                grpSet<7>, grpSet<8>, grpSet<9>, grpSet<10>, grpSet<11>, grpSet<12>};
static_assert(sizeof(GRP_GET) / sizeof(GRP_GET[0]) == P_COUNT, "karuzela: liczba ekranów");
static const int V_GSEC[] = {0, 5, 8, 10, 15, 20, 30, 45, 60, 90, 120};
static const char *const L_GSEC_PL[] = {"jak strony", "5 s", "8 s", "10 s", "15 s", "20 s", "30 s", "45 s", "60 s", "90 s", "120 s"};
static const char *const L_GSEC_EN[] = {"as pages", "5 s", "8 s", "10 s", "15 s", "20 s", "30 s", "45 s", "60 s", "90 s", "120 s"};

static int rowsGeneral(int p, SRow *r) {
  int n = 0;
  if (p == SET_CAROUSEL) {
    r[n++] = {"Karuzela włączona", "Carousel on", [] { return (int)cfg.groupOn; }, [](int v) { cfg.groupOn = v; }, nullptr, nullptr, nullptr, 0, nullptr};
    r[n++] = {"Przewijaj co", "Step every", [] { return (int)cfg.groupSec; }, [](int v) { cfg.groupSec = v; }, V_GSEC, L_GSEC_PL, L_GSEC_EN, 11, nullptr};
    for (int k = 0; k < P_COUNT; k++)
      r[n++] = {PAGE_PL[ORDER[k]], PAGE_EN[ORDER[k]], GRP_GET[k], GRP_SET[k], nullptr, nullptr, nullptr, 0, nullptr};
    return n;
  }
  if (p == SET_DISPLAY) {
    r[n++] = mkSlide("Jasność", "Brightness", [] { return (cfg.brightness * 100 + 127) / 255; },
                     [](int v) { cfg.brightness = max(5, v * 255 / 100); }, 5, 100, 5);
    r[n++] = {"Motyw kolorów", "Colour theme", [] { return (int)cfg.theme; }, [](int v) { cfg.theme = v; }, V_THEME, L_THEME_PL, L_THEME_EN, 6,
              [] { applyTheme(cfg.theme), themeChanged(); }};
    r[n++] = {"Animacje przejść", "Transitions", [] { return (int)cfg.anim; }, [](int v) { cfg.anim = v; }, nullptr, nullptr, nullptr, 0, nullptr};
    r[n++] = {"Obrót o 180°", "Rotate 180°", [] { return (int)cfg.flip; }, [](int v) { cfg.flip = v; }, nullptr, nullptr, nullptr, 0, displayApplyOrientation};
    r[n++] = {"Tryb nocny", "Night mode", [] { return (int)cfg.nightOn; }, [](int v) { cfg.nightOn = v; }, nullptr, nullptr, nullptr, 0, nullptr};
    r[n++] = mkTime("Noc od", "Night from", [] { return (int)cfg.nightStart; }, [](int v) { cfg.nightStart = v; }, 30);
    r[n++] = mkTime("Noc do", "Night until", [] { return (int)cfg.nightEnd; }, [](int v) { cfg.nightEnd = v; }, 30);
    r[n++] = mkSlide("Jasność w nocy", "Night brightness", [] { return (cfg.nightBrightness * 100 + 127) / 255; },
                     [](int v) { cfg.nightBrightness = v * 255 / 100; }, 0, 100, 5);
  } else {
    r[n++] = mkSlide("Głośność", "Volume", [] { return (int)cfg.volume; }, [](int v) { cfg.volume = v; }, 0, 100, 10, [] { soundTap(); });
    r[n++] = {"Rodzaj dźwięków", "Sound style", [] { return (int)cfg.soundMode; }, [](int v) { cfg.soundMode = v; }, V_C7, L_SND_PL, L_SND_EN, 2,
              [] { playMelody(MEL_NOTIFY, MEL_NOTIFY_N); }};
    r[n++] = {"Dźwięk dotyku", "Touch sound", [] { return (int)cfg.touchBeep; }, [](int v) { cfg.touchBeep = v; }, nullptr, nullptr, nullptr, 0, nullptr};
    r[n++] = {"Sygnał co godzinę", "Hourly chime", [] { return (int)cfg.chime; }, [](int v) { cfg.chime = v; }, nullptr, nullptr, nullptr, 0,
              [] { if (cfg.chime) playMelody(MEL_CHIME, MEL_CHIME_N); }};
  }
  return n;
}

static int rowsFor(int p, SRow *r) {
  if (p >= SET_DISPLAY) return rowsGeneral(p, r);
  int n = 0;
  r[n++] = {"Ekran włączony", "Screen enabled", [] { return (int)pageEnabled(setPage); },
            [](int v) {
              if (v) cfg.pages |= 1u << setPage;
              else cfg.pages &= ~(1u << setPage);
            },
            nullptr, nullptr, nullptr, 0, nullptr};
  switch (p) {
    case P_CLOCK:
      r[n++] = {"Wygląd", "Style", [] { return (int)cfg.clockFace; }, [](int v) { cfg.clockFace = v; }, V_C7, L_FACE_PL, L_FACE_EN, 2, nullptr};
      r[n++] = {"Pod zegarem", "Below the clock", [] { return (int)cfg.clockCard; }, [](int v) { cfg.clockCard = v; }, V_CARD, L_CARD_PL, L_CARD_EN, 8,
                [] { netRequestRefresh(); }};
      {
        SRow c = {"Zmiana co", "Switch every", [] { return (int)cfg.clockCardSec; }, [](int v) { cfg.clockCardSec = v; }, nullptr, nullptr, nullptr, 0, nullptr};
        c.kind = K_STEP, c.lo = 1, c.hi = 120, c.step = 0, c.unit = " s";
        r[n++] = c;
      }
      r[n++] = {"Format 24-godzinny", "24-hour clock", [] { return (int)cfg.h24; }, [](int v) { cfg.h24 = v; }, nullptr, nullptr, nullptr, 0, nullptr};
      r[n++] = {"Pasek sekund", "Seconds bar", [] { return (int)cfg.showSeconds; }, [](int v) { cfg.showSeconds = v; }, nullptr, nullptr, nullptr, 0, nullptr};
      r[n++] = {"Informacje o pogodzie", "Weather details", [] { return (int)cfg.clockInfo; }, [](int v) { cfg.clockInfo = v; }, V_CI, L_CI_PL, L_CI_EN, 4, nullptr};
      break;
    case P_WEATHER:
    case P_FORECAST:
      if (locPrep() >= 2)
        r[n++] = {"Lokalizacja", "Location", [] { return locCurrent(); }, [](int v) { locUse(v); }, V_LOC, L_LOC, L_LOC, cfg.locCount, nullptr};
      r[n++] = {"Jednostki", "Units", [] { return (int)cfg.fahrenheit; }, [](int v) { cfg.fahrenheit = v; }, V_UNIT, L_UNIT, L_UNIT, 2, netRequestRefresh};
      break;
    case P_CRYPTO:
      r[n++] = {"Pozycji na ekranie", "Items per screen", [] { return (int)cfg.cryptoPer; }, [](int v) { cfg.cryptoPer = v; }, V_PER, L_PER_PL, L_PER_EN, 4, nullptr};
      r[n++] = {"Wykres", "Chart", [] { return (int)cfg.cryptoChart; }, [](int v) { cfg.cryptoChart = v; }, V_C7, L_C7_PL, L_C7_EN, 2, nullptr};
      r[n++] = {"Odświeżanie co", "Refresh every", [] { return (int)cfg.cryptoRefresh; }, [](int v) { cfg.cryptoRefresh = v; }, V_REF, L_REF, L_REF, 7, nullptr};
      break;
    case P_STOCKS:
      r[n++] = {"Pozycji na ekranie", "Items per screen", [] { return (int)cfg.stocksPer; }, [](int v) { cfg.stocksPer = v; }, V_PER, L_PER_PL, L_PER_EN, 4, nullptr};
      r[n++] = {"Wykres", "Chart", [] { return (int)cfg.stocksRange; }, [](int v) { cfg.stocksRange = v; }, V_SR, L_SR_PL, L_SR_EN, 3, netRefreshStocks};
      r[n++] = {"Odświeżanie co", "Refresh every", [] { return (int)cfg.stocksRefresh; }, [](int v) { cfg.stocksRefresh = v; }, V_REF, L_REF, L_REF, 7, nullptr};
      break;
    case P_FX:
      r[n++] = {"Pozycji na ekranie", "Items per screen", [] { return (int)cfg.fxPer; }, [](int v) { cfg.fxPer = v; }, V_PER, L_PER_PL, L_PER_EN, 4, nullptr};
      r[n++] = {"Wykres", "Chart", [] { return (int)cfg.fxDays; }, [](int v) { cfg.fxDays = v; }, V_FD, L_FD_PL, L_FD_EN, 3, netRefreshFx};
      r[n++] = {"Odświeżanie co", "Refresh every", [] { return (int)cfg.fxRefresh; }, [](int v) { cfg.fxRefresh = v; }, V_FXREF, L_FXREF_PL, L_FXREF_EN, 5, nullptr};
      break;
    case P_PHOTO:
      r[n++] = {"Zmiana zdjęcia co", "Change photo every", [] { return (int)cfg.photoInterval; }, [](int v) { cfg.photoInterval = v; }, V_PH, L_PH, L_PH, 6, nullptr};
      r[n++] = {"Zegar na zdjęciach", "Clock on photos", [] { return (int)cfg.photoClock; }, [](int v) { cfg.photoClock = v; }, nullptr, nullptr, nullptr, 0, nullptr};
      break;
    case P_TIMER:
      r[n++] = {"Pomodoro: praca", "Pomodoro: focus", [] { return (int)cfg.pomoWork; }, [](int v) { cfg.pomoWork = v; }, V_PW, L_PW, L_PW, 7, nullptr};
      r[n++] = {"Pomodoro: przerwa", "Pomodoro: break", [] { return (int)cfg.pomoBreak; }, [](int v) { cfg.pomoBreak = v; }, V_PB, L_PB, L_PB, 5, nullptr};
      break;
    case P_SYSTEM:
      r[n++] = {"Hotspot zawsze wł.", "Hotspot always on", [] { return (int)cfg.svcAlways; }, [](int v) { cfg.svcAlways = v; }, nullptr, nullptr, nullptr, 0, nullptr};
      r[n++] = {"Sprawdzaj aktualizacje", "Check for updates", [] { return (int)cfg.updCheck; }, [](int v) { cfg.updCheck = v; }, nullptr, nullptr, nullptr, 0,
                [] { if (cfg.updCheck) updateRequestCheck(); }};
      {
        SRow a = {"Aktualizacja", "Update", [] { return 0; }, [](int) {
                    if (upd.avail) updInstallReq = true;
                    else updateRequestCheck();
                  }, nullptr, nullptr, nullptr, 0, nullptr};
        a.kind = K_ACT;
        r[n++] = a;
      }
      break;
  }
  return n;
}

static bool hasSettings(int p) {
  SRow r[20];
  return rowsFor(p, r) > 1;
}

static const int SR_Y0 = 42, SR_H = 34, SR_STEP = 38, SB_Y = 198, SB_H = 32;

static const int SR_PER = 4;

static void drawSettingRow(const SRow &r, int y) {
  UI::card(10, y, 300, SR_H, 10);
  text(F13, cfg.lang == 1 ? r.en : r.pl, 22, y + 22, TH.text);
  int v = r.get();
  char buf[16];
  if (r.kind == K_ACT) {  // wiersz-przycisk (aktualizacja)
    const char *lbl;
    char vb[32];
    if (upd.avail) snprintf(vb, sizeof vb, "%s %s", tr("zainstaluj", "install"), upd.latest.c_str()), lbl = vb;
    else if (upd.checked) snprintf(vb, sizeof vb, "%s %s", FW_VERSION, tr("· aktualna", "· up to date")), lbl = vb;
    else if (upd.code && upd.checkedAt) snprintf(vb, sizeof vb, "%s (%d)", tr("błąd – ponów", "error – retry"), upd.code), lbl = vb;
    else lbl = tr("sprawdź teraz", "check now");
    text(F13B, lbl, 284, y + 22, upd.avail ? TH.accent2 : TH.accent, AL_R);
    line(292, y + 12, 297, y + 17, 1.5f, TH.text2);
    line(297, y + 17, 292, y + 22, 1.5f, TH.text2);
    return;
  }
  if (r.kind == K_SLIDE) {
    float f = (float)(v - r.lo) / (r.hi - r.lo);
    UI::progress(150, y + 15, 106, 5, f, TH.accent);
    circle(150 + 106 * f, y + 17.5f, 6.5f, hex(0xFFFFFF));
    snprintf(buf, sizeof buf, "%d%%", v);
    text(F13B, buf, 300, y + 22, TH.accent, AL_R);
  } else if (r.kind == K_STEP) {
    if (r.time) snprintf(buf, sizeof buf, "%02d:%02d", v / 60, v % 60);
    else snprintf(buf, sizeof buf, "%d%s", v, r.unit ? r.unit : "");
    UI::pill(186, y + 6, 26, 22, TH.stroke, 45);
    iconC(I16, IC_MINUS, 199, y + 17, TH.text);
    text(F13B, buf, 243, y + 22, TH.accent, AL_C);
    UI::pill(274, y + 6, 26, 22, TH.stroke, 45);
    iconC(I16, IC_PLUS, 287, y + 17, TH.text);
  } else if (!r.vals) {  // przełącznik
    bool on = v != 0;
    UI::pill(256, y + 7, 42, 20, on ? TH.accent : TH.stroke, on ? 255 : 45);
    circle(on ? 288 : 266, y + 17, 7.5f, hex(0xFFFFFF));
  } else {
    int k = -1;
    for (int j = 0; j < r.n; j++)
      if (r.vals[j] == v) k = j;
    const char *lbl = k >= 0 ? (cfg.lang == 1 ? r.len[k] : r.lpl[k]) : tr("własne", "custom");
    text(F13B, lbl, 284, y + 22, TH.accent, AL_R);
    line(292, y + 12, 297, y + 17, 1.5f, TH.text2);
    line(297, y + 17, 292, y + 22, 1.5f, TH.text2);
  }
}

static void drawPageSettings() {
  UI::bg();
  int p = setPage;
  bool gen = p >= SET_DISPLAY;
  SRow r[20];
  int n = rowsFor(p, r);
  int pages = (n + SR_PER - 1) / SR_PER;
  if (setSub >= pages) setSub = pages - 1;
  if (gen) {
    rrect(12, 5, 28, 28, 8, TH.card1, 230);
    rrectStroke(12, 5, 28, 28, 8, TH.accent, 200);
    iconC(I16, p == SET_DISPLAY ? IC_SUNMOON : p == SET_AUDIO ? IC_VOLUME : IC_REFRESH, 26, 19, TH.accent);
    text(F16, p == SET_DISPLAY ? tr("Ekran", "Display") : p == SET_AUDIO ? tr("Dźwięk", "Sound") : tr("Karuzela", "Carousel"), 48, 25, TH.text);
  } else {
    rrectV(12, 5, 28, 28, 8, hex(PAGE_COL[p][0]), hex(PAGE_COL[p][1]));
    iconC(I16, PAGE_ICON[p], 26, 19, hex(0xFFFFFF));
    text(F16, pageName(p), 48, 25, TH.text);
  }
  if (pages > 1) {
    char b[8];
    snprintf(b, sizeof b, "%d / %d", setSub + 1, pages);
    text(F11, b, 306, 23, TH.text3, AL_R);
  } else text(F11, gen ? tr("ustawienia", "settings") : tr("ustawienia ekranu", "screen settings"), 306, 23, TH.text3, AL_R);
  for (int i = setSub * SR_PER; i < n && i < (setSub + 1) * SR_PER; i++) drawSettingRow(r[i], SR_Y0 + (i - setSub * SR_PER) * SR_STEP);
  // przyciski
  if (gen) {
    if (pages > 1) {
      UI::pill(10, SB_Y, 70, SB_H, TH.stroke, setSub > 0 ? 40 : 15);
      line(49, SB_Y + 10, 42, SB_Y + 16, 2, setSub > 0 ? TH.text : TH.text3);
      line(42, SB_Y + 16, 49, SB_Y + 22, 2, setSub > 0 ? TH.text : TH.text3);
      UI::pill(240, SB_Y, 70, SB_H, TH.stroke, setSub < pages - 1 ? 40 : 15);
      line(271, SB_Y + 10, 278, SB_Y + 16, 2, setSub < pages - 1 ? TH.text : TH.text3);
      line(278, SB_Y + 16, 271, SB_Y + 22, 2, setSub < pages - 1 ? TH.text : TH.text3);
    }
    UI::pill(88, SB_Y, 144, SB_H, TH.accent, 255);
    text(F13B, tr("Gotowe", "Done"), 160, SB_Y + 21, TH.bg0, AL_C);
  } else if (pages > 1) {  // więcej wierszy: strzałki po bokach
    UI::pill(10, SB_Y, 44, SB_H, TH.stroke, setSub > 0 ? 40 : 15);
    line(35, SB_Y + 10, 28, SB_Y + 16, 2, setSub > 0 ? TH.text : TH.text3);
    line(28, SB_Y + 16, 35, SB_Y + 22, 2, setSub > 0 ? TH.text : TH.text3);
    UI::pill(60, SB_Y, 98, SB_H, TH.accent, 255);
    text(F13B, tr("Otwórz", "Open"), 109, SB_Y + 21, TH.bg0, AL_C);
    UI::pill(164, SB_Y, 98, SB_H, TH.stroke, 40);
    text(F13B, tr("Gotowe", "Done"), 213, SB_Y + 21, TH.text, AL_C);
    UI::pill(268, SB_Y, 42, SB_H, TH.stroke, setSub < pages - 1 ? 40 : 15);
    line(285, SB_Y + 10, 292, SB_Y + 16, 2, setSub < pages - 1 ? TH.text : TH.text3);
    line(292, SB_Y + 16, 285, SB_Y + 22, 2, setSub < pages - 1 ? TH.text : TH.text3);
  } else {
    UI::pill(10, SB_Y, 146, SB_H, TH.accent, 255);
    iconC(I16, IC_PLAY, 30, SB_Y + SB_H / 2, TH.bg0);
    text(F13B, tr("Otwórz ekran", "Open screen"), 90, SB_Y + 21, TH.bg0, AL_C);
    UI::pill(164, SB_Y, 146, SB_H, TH.stroke, 40);
    text(F13B, tr("Gotowe", "Done"), 237, SB_Y + 21, TH.text, AL_C);
  }
}

// przewijanie stron ustawień gestem; zwraca false, gdy nie ma dokąd (wtedy gest zamyka ustawienia)
static bool settingsSwipe(int dir) {
  SRow r[20];
  int pages = (rowsFor(setPage, r) + SR_PER - 1) / SR_PER;
  int ns = setSub + dir;
  if (pages <= 1 || ns < 0 || ns >= pages) return false;
  setSub = ns;
  transDir = dir > 0 ? 1 : -1;
  launcherAt = millis();
  return true;
}

static void settingsTap(int x, int y) {
  launcherAt = millis();
  bool gen = setPage >= SET_DISPLAY;
  if (y >= SB_Y - 4) {
    if (gen) {
      if (x < 84) settingsSwipe(-1);
      else if (x > 236) settingsSwipe(1);
      else setPage = -1, transDir = 2;
      return;
    }
    {
      SRow rr[20];
      if (rowsFor(setPage, rr) > SR_PER) {
        if (x < 57) {
          settingsSwipe(-1);
          return;
        }
        if (x > 265) {
          settingsSwipe(1);
          return;
        }
      }
    }
    if (x < 160) {  // otwórz ekran
      int p = setPage;
      if (!pageEnabled(p)) cfg.pages |= 1u << p;
      configSave();
      setPage = -1;
      launcherOpen = false;
      transDir = 2;
      gotoPage(p);
    } else {  // wróć do menu
      setPage = -1;
      transDir = 2;
    }
    return;
  }
  SRow r[20];
  int n = rowsFor(setPage, r);
  int row = (y - SR_Y0) / SR_STEP;
  int i = setSub * SR_PER + row;
  if (row < 0 || row >= SR_PER || i >= n || y - SR_Y0 - row * SR_STEP > SR_H) return;
  SRow &w = r[i];
  int v = w.get();
  if (w.kind == K_ACT) {
    w.set(0);
    if (updInstallReq) launcherOpen = false, setPage = -1;
    return;
  }
  if (w.kind == K_SLIDE) {
    int nv;
    if (x < 140) nv = v - w.step;  // dotknięcie podpisu = krok w dół
    else if (x > 262) nv = v + w.step;
    else nv = w.lo + ((x - 150) * (w.hi - w.lo) + 53) / 106 / w.step * w.step;
    w.set(constrain(nv, w.lo, w.hi));
  } else if (w.kind == K_STEP) {
    int st = w.step ? w.step : smartStep(v, x >= 230);
    int nv = v + (x < 230 ? -st : st);
    if (w.wrap) nv = (nv - w.lo + (w.hi - w.lo + w.step)) % (w.hi - w.lo + w.step) + w.lo;
    w.set(constrain(nv, w.lo, w.hi));
  } else if (!w.vals) {
    if (!gen && i == 0 && v) {  // nie wyłączaj ostatniego ekranu
      int cnt = 0;
      for (int k = 0; k < P_COUNT; k++) cnt += pageEnabled(k);
      if (cnt <= 1) {
        soundError();
        return;
      }
    }
    w.set(!v);
  } else {
    int k = 0;
    for (int j = 0; j < w.n; j++)
      if (w.vals[j] == v) k = (j + 1) % w.n;
    w.set(w.vals[k]);
  }
  if (w.after) w.after();
  configSave();
  dialKey = -1;
}

static const int APB_X = 20, APB_Y = 190, APB_W = 176, APB_H = 32;

static void drawApInfo() {
  UI::bg();
  UI::status(IC_WIFI, tr("Hotspot serwisowy", "Service hotspot"));
  String ss = serviceApSsid(), pw = serviceApPass();
  UI::card(10, 34, 196, 198);
  UI::wrap(F11, tr("Własna sieć Lumen Desk, gdy Wi-Fi (np. firmowe) blokuje panel WWW. Internet działa dalej.",
                   "Lumen Desk's own network – for when your Wi-Fi (e.g. at work) blocks access to the web panel. Internet keeps working."),
           20, 49, 178, 12, TH.text2, 4);
  text(F11, tr("SIEĆ", "NETWORK"), 20, 102, TH.text3);
  text(F13B, ss.c_str(), 20, 117, TH.text);
  text(F11, tr("HASŁO", "PASSWORD"), 20, 136, TH.text3);
  text(F13B, pw.c_str(), 20, 151, TH.text);
  text(F11, tr("PANEL", "PANEL"), 20, 170, TH.text3);
  text(F13B, "http://192.168.4.1", 20, 185, TH.accent);
  // stan + przycisk
  UI::pill(APB_X, APB_Y + 6, APB_W, APB_H - 6, svcApOn ? TH.bad : TH.accent, svcApOn ? 60 : 255);
  const char *bl = svcApOn ? tr("Wyłącz hotspot", "Turn hotspot off") : tr("Włącz hotspot", "Turn hotspot on");
  iconC(I16, IC_WIFI, APB_X + 20, APB_Y + 19, svcApOn ? TH.bad : TH.bg0);
  text(F13B, bl, APB_X + APB_W / 2 + 8, APB_Y + 24, svcApOn ? TH.bad : TH.bg0, AL_C);
  // QR do połączenia
  UI::card(214, 34, 96, 198);
  drawQR(("WIFI:S:" + ss + ";T:WPA;P:" + pw + ";;").c_str(), 219, 40, 86, COL_BLACK, COL_WHITE);
  text(F13B, tr("Zeskanuj", "Scan"), 262, 146, TH.text, AL_C);
  text(F11, tr("aby połączyć", "to connect"), 262, 161, TH.text3, AL_C);
  UI::pill(220, 176, 84, 20, svcApOn ? TH.good : TH.stroke, svcApOn ? 60 : 30);
  text(F11, svcApOn ? tr("WŁĄCZONY", "ON") : tr("WYŁĄCZONY", "OFF"), 262, 190, svcApOn ? TH.good : TH.text2, AL_C);
  text(F11, cfg.svcAlways ? tr("zawsze wł.", "always on") : tr("auto-wył. 30 min", "auto-off 30 min"), 262, 216, TH.text3, AL_C);
}

void showNotification(const String &title, const String &textS, uint16_t color, uint16_t seconds, bool sound) {
  notifTitle = title;
  notifText = textS;
  notifColor = color;
  notifUntil = millis() + seconds * 1000UL;
  notifOn = true;
  needRedraw = true;
  transDir = 2;
  lastInteraction = millis();
  if (sound && !isNight()) playMelody(MEL_NOTIFY, MEL_NOTIFY_N);
  uint32_t rgb = ((uint32_t)((color >> 11) << 3) << 16) | ((uint32_t)(((color >> 5) & 63) << 2) << 8) | ((color & 31) << 3);
  ledFlash(rgb, 180, 6);
}

static void drawNotification() {
  UI::bg();
  glow(160, 120, 160, notifColor, 40);
  UI::card(16, 30, 288, 180, 18);
  rrect(16, 30, 288, 4, 2, notifColor);
  circle(48, 66, 18, notifColor, 50);
  iconC(I22, IC_BELL, 48, 66, notifColor);
  String t = notifTitle;
  while (t.length() > 2 && textW(F20, t.c_str()) > 220) t.remove(t.length() - 1);
  text(F20, t.c_str(), 76, 73, TH.text);
  UI::wrap(F16, notifText.c_str(), 32, 112, 256, 22, TH.text2, 4);
  text(F11, tr("dotknij, aby zamknąć", "tap to dismiss"), 160, 228, TH.text3, AL_C);
}

// ======================================================================
//  Aktualizacja z GitHuba – pytanie o zgodę
// ======================================================================
static bool showUpd = false;
static String updShownFor;
static uint32_t updSnooze = 0;
static const int UPB_Y = 196;

static void updLater() {  // „Później”: przypomnij za dobę
  showUpd = false;
  updShownFor = "";
  updSnooze = millis() + 24 * 3600000UL;
  transDir = 2;
}

static void drawUpdPrompt() {
  UI::bg();
  rect(0, 0, 320, 240, TH.bg0, 90);
  glow(40, 34, 34, TH.accent, 70);
  iconC(I30, IC_DOWNLOAD, 40, 34, TH.accent);
  text(F16, tr("Dostępna aktualizacja", "Update available"), 70, 28, TH.text);
  char b[64];
  snprintf(b, sizeof b, "Lumen Desk %s  ·  %s %s", upd.latest.c_str(), tr("masz", "you have"), FW_VERSION);
  text(F13, b, 70, 47, TH.text2);
  // pierwsze punkty z opisu wydania
  UI::card(10, 62, 300, 126, 12);
  String n = upd.notes;
  int y = 82, lines = 0;
  while (n.length() && lines < 5 && y < 180) {
    int nl = n.indexOf('\n');
    String ln = nl < 0 ? n : n.substring(0, nl);
    n = nl < 0 ? "" : n.substring(nl + 1);
    ln.trim();
    if (!ln.length() || ln.startsWith("#") || ln.startsWith("`")) continue;
    if (ln.startsWith("- ") || ln.startsWith("* ")) ln = ln.substring(2);
    ln.replace("**", "");
    ln.replace("`", "");
    int room = 5 - lines;
    if (room <= 0) break;
    circle(22, y - 4, 2.2f, TH.accent);
    int used = UI::wrap(F13, ln.c_str(), 32, y, 270, 19, TH.text2, min(2, room));
    if (used < 1) used = 1;
    y += used * 19 + 4;
    lines += used;
  }
  if (!lines) text(F13, tr("Szczegóły są w panelu www i na GitHubie.", "Details are in the web panel and on GitHub."), 22, 100, TH.text3);
  UI::pill(10, UPB_Y, 146, 34, TH.accent, 255);
  text(F13B, tr("Zainstaluj", "Install"), 83, UPB_Y + 22, TH.bg0, AL_C);
  UI::pill(164, UPB_Y, 146, 34, TH.stroke, 40);
  text(F13B, tr("Później", "Later"), 237, UPB_Y + 22, TH.text, AL_C);
}

// ======================================================================
//  Alarmy (do 5): codziennie, w wybrane dni tygodnia albo jednorazowo
// ======================================================================
static int alarmEdit = -1;  // edytowany alarm (-1 = lista)
static String ringLabel;
static const char *const DSH_PL[] = {"Pn", "Wt", "Śr", "Cz", "Pt", "So", "Nd"};
static const char *const DSH_EN[] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};

bool anyAlarmOn() {
  for (int i = 0; i < cfg.alarmCount; i++)
    if (cfg.alarms[i].on) return true;
  return false;
}

static uint32_t ymdOf(const struct tm &t) { return (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday; }

// minuty do najbliższego dzwonienia (-1 = nigdy); *dd = za ile dni
static int alarmDelta(const AlarmCfg &a, int *ddOut = nullptr) {
  if (!a.on || !timeValid()) return -1;
  struct tm now = nowTm();
  int nm = now.tm_hour * 60 + now.tm_min;
  int dd = -1;
  if (a.mode == AM_ONCE) {
    if (!a.date) dd = a.t > nm ? 0 : 1;
    else {
      struct tm x = {}, n0 = now;
      x.tm_year = a.date / 10000 - 1900, x.tm_mon = a.date / 100 % 100 - 1, x.tm_mday = a.date % 100, x.tm_hour = 12, x.tm_isdst = -1;
      n0.tm_hour = 12, n0.tm_min = n0.tm_sec = 0, n0.tm_isdst = -1;
      long diff = lround(difftime(mktime(&x), mktime(&n0)) / 86400.0);
      if (diff < 0 || (diff == 0 && a.t <= nm)) return -1;
      dd = diff;
    }
  } else {
    for (int k = 0; k < 8 && dd < 0; k++) {
      if (k == 0 && a.t <= nm) continue;
      int wd = (now.tm_wday + 6 + k) % 7;
      if (a.mode == AM_DAILY || ((a.days >> wd) & 1)) dd = k;
    }
    if (dd < 0) return -1;
  }
  if (ddOut) *ddOut = dd;
  return dd * 1440 + a.t - nm;
}

static bool checkAlarms(const struct tm &t, int m) {
  int wd = (t.tm_wday + 6) % 7;
  for (int i = 0; i < cfg.alarmCount; i++) {
    AlarmCfg &a = cfg.alarms[i];
    if (!a.on || a.t != m) continue;
    bool ok = a.mode == AM_DAILY || (a.mode == AM_DAYS && ((a.days >> wd) & 1)) || (a.mode == AM_ONCE && (!a.date || a.date == ymdOf(t)));
    if (!ok) continue;
    ringLabel = a.label;
    if (a.mode == AM_ONCE) a.on = false, configSave();  // jednorazowy – po zadzwonieniu wyłącza się
    startAlarm();
    return true;
  }
  return false;
}

static void alarmDesc(const AlarmCfg &a, char *b, size_t n) {
  if (a.mode == AM_DAILY || (a.mode == AM_DAYS && a.days == 0x7F)) snprintf(b, n, "%s", tr("Codziennie", "Every day"));
  else if (a.mode == AM_DAYS && a.days == 0x1F) snprintf(b, n, "%s", tr("Pon. – pt.", "Mon – Fri"));
  else if (a.mode == AM_DAYS && a.days == 0x60) snprintf(b, n, "%s", tr("Weekend", "Weekend"));
  else if (a.mode == AM_DAYS) {
    b[0] = 0;
    for (int k = 0; k < 7; k++)
      if ((a.days >> k) & 1) {
        strncat(b, cfg.lang == 1 ? DSH_EN[k] : DSH_PL[k], n - strlen(b) - 1);
        strncat(b, " ", n - strlen(b) - 1);
      }
  } else {
    int dd = -1;
    if (a.on) alarmDelta(a, &dd);
    if (a.date && (dd < 0 || dd > 1)) snprintf(b, n, "%s · %02d.%02d", tr("Jednorazowo", "Once"), (int)(a.date % 100), (int)(a.date / 100 % 100));
    else snprintf(b, n, "%s · %s", tr("Jednorazowo", "Once"), dd == 0 ? tr("dziś", "today") : dd == 1 ? tr("jutro", "tomorrow") : tr("wyłączony", "off"));
  }
  if (a.label.length()) {
    strncat(b, " · ", n - strlen(b) - 1);
    strncat(b, a.label.c_str(), n - strlen(b) - 1);
  }
}

static void fmtTime(int t, char *b) {
  int h = t / 60;
  if (!cfg.h24) h = h % 12 ? h % 12 : 12;
  sprintf(b, "%02d:%02d", h, t % 60);
}

static const int AL_Y0 = 58, AL_STEP = 35, AL_H = 31;

static void drawAlarms() {
  UI::status(IC_ALARM, tr("Alarmy", "Alarms"));
  // najbliższy alarm
  int best = -1, bi = -1, bdd = 0;
  for (int i = 0; i < cfg.alarmCount; i++) {
    int dd, d = alarmDelta(cfg.alarms[i], &dd);
    if (d >= 0 && (best < 0 || d < best)) best = d, bi = i, bdd = dd;
  }
  char b[64];
  if (bi >= 0) {
    char tm[8];
    fmtTime(cfg.alarms[bi].t, tm);
    const char *day = bdd == 0 ? tr("dziś", "today") : bdd == 1 ? tr("jutro", "tomorrow") : nullptr;
    char when[24];
    if (day) snprintf(when, sizeof when, "%s %s", day, tm);
    else {
      struct tm n = nowTm();
      snprintf(when, sizeof when, "%s %s", cfg.lang == 1 ? DSH_EN[(n.tm_wday + 6 + bdd) % 7] : DSH_PL[(n.tm_wday + 6 + bdd) % 7], tm);
    }
    if (best < 60) snprintf(b, sizeof b, "%s %s · %s %d min", tr("Następny:", "Next:"), when, tr("za", "in"), best);
    else snprintf(b, sizeof b, "%s %s · %s %d h %d min", tr("Następny:", "Next:"), when, tr("za", "in"), best / 60, best % 60);
    text(I16, IC_BELL, 14, 49, TH.accent);
    text(F13, b, 34, 47, TH.text2);
  } else text(F13, tr("Brak włączonych alarmów", "No alarms on"), 14, 47, TH.text3);
  for (int i = 0; i < cfg.alarmCount; i++) {
    const AlarmCfg &a = cfg.alarms[i];
    int y = AL_Y0 + i * AL_STEP;
    UI::card(10, y, 300, AL_H, 10);
    char t[8];
    fmtTime(a.t, t);
    text(F20, t, 22, y + 23, a.on ? TH.text : TH.text3);
    char d[48];
    alarmDesc(a, d, sizeof d);
    String ds = d;
    while (ds.length() > 3 && textW(F11, ds.c_str()) > 162) ds.remove(ds.length() - 1);
    text(F11, ds.c_str(), 86, y + 20, a.on ? TH.text2 : TH.text3);
    UI::pill(256, y + 6, 42, 20, a.on ? TH.accent : TH.stroke, a.on ? 255 : 45);
    circle(a.on ? 288 : 266, y + 16, 7.5f, hex(0xFFFFFF));
  }
  if (cfg.alarmCount < MAX_ALARMS) {
    int y = AL_Y0 + cfg.alarmCount * AL_STEP;
    rrectStroke(10, y, 300, AL_H, 10, TH.accent, 140);
    iconC(I16, IC_PLUS, 118, y + AL_H / 2, TH.accent);
    text(F13B, tr("Dodaj alarm", "Add alarm"), 132, y + 20, TH.accent);
    if (!cfg.alarmCount)
      UI::wrap(F13, tr("Możesz ustawić do 5 alarmów: codziennie, w wybrane dni tygodnia albo jednorazowo.",
                       "Set up to 5 alarms: every day, on chosen weekdays or just once."),
               24, y + 58, 272, 18, TH.text3, 3);
  }
}

static bool alarmsTap(int x, int y) {
  if (y < AL_Y0 - 4) return false;
  int i = (y - AL_Y0) / AL_STEP;
  if (i < 0 || y - AL_Y0 - i * AL_STEP > AL_H + 2) return true;
  if (i < cfg.alarmCount) {
    AlarmCfg &a = cfg.alarms[i];
    if (x >= 236) {  // przełącznik
      a.on = !a.on;
      if (a.on && a.mode == AM_ONCE && alarmDelta(a) < 0) a.date = 0;  // minęła data – najbliższe wystąpienie
      configSave();
    } else {
      alarmEdit = i;
      transDir = 2;
    }
    return true;
  }
  if (i == cfg.alarmCount && cfg.alarmCount < MAX_ALARMS) {  // nowy alarm
    AlarmCfg &a = cfg.alarms[cfg.alarmCount];
    a = AlarmCfg();
    if (timeValid()) {
      struct tm n = nowTm();
      a.t = ((n.tm_hour * 60 + n.tm_min) / 30 * 30 + 60) % 1440;  // pełne pół godziny za ok. godzinę
    }
    alarmEdit = cfg.alarmCount++;
    configSave();
    transDir = 2;
  }
  return true;
}

// ----- edytor alarmu -----
static const int AE_HX = 104, AE_MX = 216, AE_PY = 42, AE_NY = 118, AE_MY = 128, AE_SY = 160, AE_CY = 198;

static void drawAlarmEdit() {
  UI::bg();
  AlarmCfg &a = cfg.alarms[alarmEdit];
  char b[24];
  snprintf(b, sizeof b, "%s %d", tr("Alarm", "Alarm"), alarmEdit + 1);
  text(I16, IC_ALARM, 13, 24, TH.accent);
  text(F16, b, 36, 24, TH.text);
  UI::pill(150, 6, 74, 26, TH.bad, 50);
  text(F13B, tr("Usuń", "Delete"), 187, 24, TH.bad, AL_C);
  UI::pill(230, 6, 80, 26, TH.accent, 255);
  text(F13B, tr("Gotowe", "Done"), 270, 24, TH.bg0, AL_C);
  // godzina i minuty
  for (int k = 0; k < 2; k++) {
    int cx = k ? AE_MX : AE_HX;
    UI::pill(cx - 28, AE_PY, 56, 26, TH.stroke, 45);
    iconC(I16, IC_PLUS, cx, AE_PY + 13, TH.text);
    UI::pill(cx - 28, AE_MY, 56, 26, TH.stroke, 45);
    iconC(I16, IC_MINUS, cx, AE_MY + 13, TH.text);
    snprintf(b, sizeof b, "%02d", k ? a.t % 60 : a.t / 60);
    text(N48, b, cx, AE_NY, TH.text, AL_C);
  }
  text(N48, ":", 160, AE_NY - 4, TH.text3, AL_C);
  // tryb
  static const char *const MPL[] = {"Codziennie", "Wybrane dni", "Jednorazowo"}, *const MEN[] = {"Every day", "Some days", "Once"};
  UI::card(10, AE_SY, 300, 30, 15);
  for (int k = 0; k < 3; k++) {
    bool sel = a.mode == k;
    if (sel) UI::pill(12 + k * 99, AE_SY + 2, 98, 26, TH.accent, 255);
    text(F13B, cfg.lang == 1 ? MEN[k] : MPL[k], 61 + k * 99, AE_SY + 20, sel ? TH.bg0 : TH.text2, AL_C);
  }
  // dni / opis
  if (a.mode == AM_DAYS) {
    for (int k = 0; k < 7; k++) {
      bool on = (a.days >> k) & 1;
      int x = 10 + k * 43;
      UI::pill(x, AE_CY, 39, 30, on ? TH.accent : TH.stroke, on ? 255 : 40);
      text(F13B, cfg.lang == 1 ? DSH_EN[k] : DSH_PL[k], x + 19, AE_CY + 20, on ? TH.bg0 : TH.text2, AL_C);
    }
  } else {
    char t[8], d[64];
    fmtTime(a.t, t);
    if (a.mode == AM_DAILY) snprintf(d, sizeof d, "%s %s", tr("Dzwoni codziennie o", "Rings every day at"), t);
    else {
      AlarmCfg c = a;
      c.on = true;
      int dd = -1;
      alarmDelta(c, &dd);
      if (a.date && (dd < 0 || dd > 1)) snprintf(d, sizeof d, "%s %02d.%02d %s %s", tr("Zadzwoni raz:", "Rings once:"), (int)(a.date % 100), (int)(a.date / 100 % 100), tr("o", "at"), t);
      else snprintf(d, sizeof d, "%s %s %s %s", tr("Zadzwoni raz:", "Rings once:"), dd == 1 ? tr("jutro", "tomorrow") : tr("dziś", "today"), tr("o", "at"), t);
    }
    text(F13, d, 160, AE_CY + 14, TH.text2, AL_C);
    if (a.mode == AM_ONCE) text(F11, tr("po zadzwonieniu wyłączy się sam", "it turns itself off after ringing"), 160, AE_CY + 32, TH.text3, AL_C);
  }
}

static void alarmEditClose() {
  alarmEdit = -1;
  configSave();
  transDir = 2;
}

static void alarmEditTap(int x, int y) {
  AlarmCfg &a = cfg.alarms[alarmEdit];
  if (y < 36) {
    if (x >= 226) alarmEditClose();
    else if (x >= 146) {  // usuń
      for (int i = alarmEdit; i < cfg.alarmCount - 1; i++) cfg.alarms[i] = cfg.alarms[i + 1];
      cfg.alarmCount--;
      alarmEditClose();
    }
    return;
  }
  int h = a.t / 60, m = a.t % 60;
  bool timeTap = false;
  if (y >= AE_PY - 4 && y <= AE_PY + 30) {
    if (x < 160) h = (h + 1) % 24;
    else m = (m / 5 * 5 + 5) % 60;
    timeTap = true;
  } else if (y >= AE_MY - 4 && y <= AE_MY + 30) {
    if (x < 160) h = (h + 23) % 24;
    else m = ((m + 4) / 5 * 5 + 55) % 60;
    timeTap = true;
  } else if (y >= AE_SY - 4 && y <= AE_SY + 34) {
    int k = constrain((x - 12) / 99, 0, 2);
    if (k != a.mode) {
      a.mode = k;
      if (k == AM_ONCE) a.date = 0;
      if (!a.days) a.days = 0x1F;
    }
    a.on = true;
  } else if (a.mode == AM_DAYS && y >= AE_CY - 4) {
    int k = constrain((x - 10) / 43, 0, 6);
    uint8_t nd = a.days ^ (1 << k);
    if (nd) a.days = nd;
    else soundError();  // co najmniej jeden dzień
    a.on = true;
  }
  if (timeTap) {
    a.t = h * 60 + m;
    a.on = true;
    if (a.mode == AM_ONCE) a.date = 0;
  }
  lastInteraction = millis();
}

void startAlarm() {
  alarmOn = true;
  alarmStarted = millis();
  playMelody(MEL_ALARM, MEL_ALARM_N, 255);
  needRedraw = true;
}

void stopAlarm() {
  if (!alarmOn) return;
  alarmOn = false;
  soundStop();
  needRedraw = true;
  transDir = 2;
}

bool alarmRinging() { return alarmOn; }

static void drawAlarm() {
  UI::bg();
  float ph = (millis() % 1500) / 1500.0f;
  for (int k = 0; k < 2; k++) {
    float p = fmodf(ph + k * 0.5f, 1.0f);
    ring(160, 110, 40 + p * 90, 3, TH.accent2, (uint8_t)((1 - p) * 120));
  }
  glow(160, 110, 90, TH.accent2, 60);
  text(I30, IC_ALARM, 160, 52, TH.accent2, AL_C);
  if (timeValid()) {
    struct tm t = nowTm();
    char b[8];
    snprintf(b, sizeof(b), "%02d:%02d", t.tm_hour, t.tm_min);
    textV(N104, b, 160, 158, hex(0xFFFFFF), TH.accent2, AL_C);
  }
  if (ringLabel.length()) text(F16, ringLabel.c_str(), 160, 184, TH.text2, AL_C);
  UI::pill(70, 194, 180, 34, TH.accent2, 60);
  text(F16, tr("Dotknij, aby wyłączyć", "Tap to stop"), 160, 217, TH.text, AL_C);
}

void pcDataUpdated() {
  if (curPage == P_PCMON) needRedraw = true;
}

// ======================================================================
//  Renderowanie + przejścia
// ======================================================================
void pagesBegin() {
  G::bind(gfx->getFramebuffer());
  if (!pageEnabled(curPage)) nextPage(1);
  pageShownAt = lastInteraction = millis();
  transDir = 0;
}

static float easeOut(float t) { return 1 - (1 - t) * (1 - t) * (1 - t); }

static void runTransition(int dir) {
  if (!cfg.anim || !prevBuf || !nextBuf) return;
  uint16_t *fbp = G::fb;
  memcpy(nextBuf, fbp, 320 * 240 * 2);
  const int N = dir == 2 ? 6 : 9;
  for (int k = 1; k < N; k++) {
    float p = easeOut((float)k / N);
    if (dir == 2) {
      uint32_t a = (uint32_t)(p * 32);
      for (int i = 0; i < 320 * 240; i++) {
        uint32_t b = (prevBuf[i] | ((uint32_t)prevBuf[i] << 16)) & 0x07E0F81F;
        uint32_t f = (nextBuf[i] | ((uint32_t)nextBuf[i] << 16)) & 0x07E0F81F;
        b += ((f - b) * a) >> 5;
        b &= 0x07E0F81F;
        fbp[i] = (uint16_t)(b | (b >> 16));
      }
    } else {
      int off = (int)(320 * (1 - p));  // ile nowej strony jeszcze poza ekranem
      for (int y = 0; y < 240; y++) {
        uint16_t *row = fbp + y * 320, *o = prevBuf + y * 320, *n = nextBuf + y * 320;
        if (dir > 0) {  // nowa wjeżdża z prawej
          memcpy(row, o + (320 - off), off * 2);
          memcpy(row + off, n, (320 - off) * 2);
        } else {  // nowa wjeżdża z lewej
          memcpy(row, n + off, (320 - off) * 2);
          memcpy(row + (320 - off), o, off * 2);
        }
      }
    }
    gfx->flush();
    soundLoop();
  }
  memcpy(fbp, nextBuf, 320 * 240 * 2);
}

static int currentView() {
  if (alarmOn) return 100;
  if (usbSessionActive() && !uiHold) return 106;
  if (apMode && !launcherOpen) return 101;
  if (launcherOpen) return setPage >= 0 ? 200 + setPage * 4 + setSub : 90000 + launcherPg;
  if (showApInfo) return 103;
  if (showUpd) return 105;
  if (notifOn) return 104;
  return curPage * 1000 + (curPage == P_ALARMS ? 500 + alarmEdit : 0) + (curPage == P_CRYPTO || curPage == P_FX || curPage == P_STOCKS ? tickIdx : 0) + (curPage == P_PHOTO ? photoIdx * 37 : 0);
}

// Ekran trybu USB: urządzenie jest konfigurowane z komputera, reszta czeka
static void drawUsbScreen() {
  UI::bg();
  const float cx = 160, cy = 66;
  glow(cx, cy, 64, TH.accent, 70);
  circle(cx, cy, 34, TH.card1, 230);
  ring(cx, cy, 36, 2.5f, TH.accent, 200);
  iconC(I30, IC_USB, cx, cy, TH.accent);
  text(F20, tr("Połączono przez USB", "Connected over USB"), 160, 132, TH.text, AL_C);
  text(F13, tr("Konfiguracja z komputera", "Setting up from a computer"), 160, 152, TH.text2, AL_C);
  UI::card(20, 166, 280, 44, 12);
  text(F11, tr("Pobieranie danych i animacje są wstrzymane,", "Data downloads and animations are paused,"), 160, 184, TH.text3, AL_C);
  text(F11, tr("żeby ustawienia i wgrywanie działały szybciej.", "so settings and uploads work faster."), 160, 200, TH.text3, AL_C);
  char b[64];
  if (timeValid()) {
    struct tm t = nowTm();
    snprintf(b, sizeof b, "%02d:%02d  ·  v%s  ·  %s", t.tm_hour, t.tm_min, FW_VERSION,
             WiFi.status() == WL_CONNECTED ? WiFi.SSID().c_str() : tr("bez Wi-Fi", "no Wi-Fi"));
  } else snprintf(b, sizeof b, "v%s  ·  %s", FW_VERSION, WiFi.status() == WL_CONNECTED ? WiFi.SSID().c_str() : tr("bez Wi-Fi", "no Wi-Fi"));
  text(F11, b, 160, 230, TH.text3, AL_C);
}

static void render() {
  if (!prevBuf && cfg.anim) {
    prevBuf = (uint16_t *)ps_malloc(320 * 240 * 2);
    nextBuf = (uint16_t *)ps_malloc(320 * 240 * 2);
  }
  int dir = transDir;
  transDir = 0;
  if (dir && prevBuf) memcpy(prevBuf, G::fb, 320 * 240 * 2);  // ostatnia wyświetlona klatka
  if (alarmOn) drawAlarm();
  else if (usbSessionActive()) drawUsbScreen();
  else if (apMode && !launcherOpen) drawSetup();
  else if (launcherOpen && setPage >= 0) drawPageSettings();
  else if (launcherOpen) drawLauncher();
  else if (showApInfo) drawApInfo();
  else if (showUpd) drawUpdPrompt();
  else if (notifOn) drawNotification();
  else {
    bool analog = curPage == P_CLOCK && cfg.clockFace == 1;
    if (curPage != P_PHOTO && !analog && !(curPage == P_ALARMS && alarmEdit >= 0)) UI::bg();
    switch (curPage) {
      case P_CLOCK: analog ? drawAnalog() : drawClock(); break;
      case P_ALARMS: alarmEdit >= 0 ? drawAlarmEdit() : drawAlarms(); break;
      case P_WEATHER: drawWeather(); break;
      case P_FORECAST: drawForecast(); break;
      case P_CRYPTO: drawCrypto(); break;
      case P_FX: drawFx(); break;
      case P_STOCKS: drawStocks(); break;
      case P_PHOTO: drawPhoto(); break;
      case P_COUNTDOWN: drawCountdown(); break;
      case P_PCMON: drawPc(); break;
      case P_TIMER: drawTimer(); break;
      case P_WIFISCAN: drawWifiScan(); break;
      case P_SYSTEM: drawSystem(); break;
    }
    // kropki stron tylko na zegarach (pozostałe strony wypełniają cały ekran)
    if (curPage == P_CLOCK) {
      int n = 0, cur = 0;
      for (int k = 0; k < P_COUNT; k++)
        if (pageEnabled(ORDER[k])) {
          if (ORDER[k] == curPage) cur = n;
          n++;
        }
      UI::dots(n, cur, 237);
    }
  }
  int view = currentView();
  if (dir && view != lastView && lastView >= 0) runTransition(dir);
  lastView = view;
  gfx->flush();
}

// ======================================================================
//  Dotyk, przycisk BOOT, zdarzenia czasowe
// ======================================================================
static void handleTouch() {
  TouchEvent e = touchPoll();
  if (e.type == TE_NONE) return;
  if (usbSessionActive() && !alarmOn) return;  // w trybie USB ekran tylko informuje
  lastInteraction = millis();
  needRedraw = true;
  if (cfg.touchBeep && !isNight()) soundTap();
  if (alarmOn) {
    stopAlarm();
    return;
  }
  if (notifOn) {
    notifOn = false;
    transDir = 2;
    return;
  }
  if (showUpd) {
    if (e.type == TE_TAP && e.y >= UPB_Y - 4) {
      if (e.x < 160) updInstallReq = true;  // zainstaluj
      else updLater();
    }
    return;
  }
  if (showApInfo) {
    if (e.type == TE_TAP && in(e.x, e.y, APB_X, APB_Y, APB_W, APB_H + 6)) {
      serviceApSet(!svcApOn);  // przycisk włącz/wyłącz
      return;
    }
    showApInfo = false;
    transDir = 2;
    return;
  }
  // przytrzymanie karty Wi-Fi na stronie System – dane hotspotu
  if (e.type == TE_LONG && !launcherOpen && !apMode && curPage == P_SYSTEM && in(e.x, e.y, 10, 32, 200, 96)) {
    showApInfo = true;
    transDir = 2;
    return;
  }
  if (launcherOpen) {
    launcherAt = millis();
    if (setPage >= 0) {  // ekran ustawień
      if (e.type == TE_TAP) settingsTap(e.x, e.y);
      else if (e.type == TE_SWIPE_L && settingsSwipe(1)) {
      } else if (e.type == TE_SWIPE_R && settingsSwipe(-1)) {
      } else {
        setPage = -1;
        transDir = 2;
      }
      return;
    }
    if (e.type == TE_TAP) {
      launcherTap(e.x, e.y);
      return;
    }
    if (e.type == TE_SWIPE_L || e.type == TE_SWIPE_R) {  // przesunięcie = następna / poprzednia strona menu
      bool nx = e.type == TE_SWIPE_L;
      launcherPg = (launcherPg + (nx ? 1 : LPAGES - 1)) % LPAGES;
      transDir = nx ? 1 : -1;
      launcherAt = millis();
      return;
    }
    if (e.type == TE_LONG) {
      int t = tileAt(e.x, e.y);
      if (t >= SET_DISPLAY || (t >= 0 && hasSettings(t))) {  // przytrzymanie ikony = ustawienia ekranu
        setPage = t;
        setSub = 0;
        transDir = 2;
        return;
      }
      if (t >= 0) {  // brak ustawień – po prostu otwórz ekran
        if (!pageEnabled(t)) cfg.pages |= 1u << t, configSave();
        launcherOpen = false;
        transDir = 2;
        gotoPage(t);
        return;
      }
    }
    launcherOpen = false;
    transDir = 2;
    return;
  }
  if (curPage == P_ALARMS && alarmEdit >= 0) {
    if (e.type == TE_TAP) alarmEditTap(e.x, e.y);
    return;
  }
  if (e.type == TE_LONG) {
    launcherOpen = true;
    setPage = -1;
    launcherAt = millis();
    transDir = 2;
    return;
  }
  if (apMode) return;
  if (e.type == TE_SWIPE_L) {
    nextPage(1);
    return;
  }
  if (e.type == TE_SWIPE_R) {
    nextPage(-1);
    return;
  }
  if (e.type != TE_TAP) return;
  if (curPage == P_TIMER && timerTap(e.x, e.y)) return;
  if (curPage == P_ALARMS && alarmsTap(e.x, e.y)) return;
  if (curPage == P_SYSTEM && (in(e.x, e.y, 10, 108, 200, 26) || in(e.x, e.y, 156, 32, 54, 34))) {  // hotspot: link lub przycisk
    showApInfo = true;
    transDir = 2;
    return;
  }
  if (e.x < 90) nextPage(-1);
  else if (e.x > 230) nextPage(1);
  else {
    if (curPage == P_PHOTO) photoShownAt = 1;
    else if (curPage == P_WIFISCAN) lastScan = 0;
    else if (curPage == P_CRYPTO || curPage == P_FX || curPage == P_STOCKS) tickAdvance(curPage, true);
    else if (curPage == P_WEATHER || curPage == P_FORECAST) netRequestRefresh();
    else {
      launcherOpen = true;
      launcherAt = millis();
      transDir = 2;
    }
  }
}

static void handleBootButton() {
  static bool prev = true;
  static uint32_t tDown = 0;
  bool now = digitalRead(PIN_BOOT);
  if (!now && prev) tDown = millis();
  if (now && !prev && millis() - tDown > 40) {
    lastInteraction = millis();
    needRedraw = true;
    if (alarmOn) stopAlarm();
    else if (notifOn) notifOn = false, transDir = 2;
    else if (millis() - tDown > 1500) launcherOpen = !launcherOpen, transDir = 2;
    else if (launcherOpen) launcherOpen = false, transDir = 2;
    else nextPage(1);
  }
  prev = now;
}

static void timeEvents() {
  if (!timeValid()) return;
  static int lastMin = -1;
  struct tm t = nowTm();
  int m = t.tm_hour * 60 + t.tm_min;
  if (m == lastMin) return;
  bool first = lastMin < 0;
  lastMin = m;
  if (first) return;
  if (checkAlarms(t, m)) {
  } else if (cfg.chime && t.tm_min == 0 && !isNight()) playMelody(MEL_CHIME, MEL_CHIME_N);
}

void themeChanged() {
  UI::theme(cfg.theme);
  dialKey = -1;
  needRedraw = true;
}

void pagesLoop() {
  if (usbRestartReq) {  // koniec sesji USB – uruchom ponownie z nowymi ustawieniami
    soundStop();
    drawSplash(tr("Uruchamianie ponowne…", "Restarting…"), tr("Koniec połączenia USB", "USB session ended"), -1);
    delay(700);
    ESP.restart();
  }
  if (uiHold) return;  // po udanej aktualizacji czekamy na restart, ekran zostaje
  if (calibRequested) {
    calibRequested = false;
    touchCalibrate();
    needRedraw = true;
  }
  {
    static bool lw = false;  // menu otwiera się na stronie z bieżącym ekranem
    if (launcherOpen && !lw) launcherPg = orderPos(curPage) / LPER;
    lw = launcherOpen;
  }
  handleTouch();
  handleBootButton();
  timeEvents();
  timerTick();
  scanTick();

  if (notifOn && (int32_t)(millis() - notifUntil) > 0) {
    notifOn = false;
    needRedraw = true;
    transDir = 2;
  }
  if (alarmOn && millis() - alarmStarted > 120000) stopAlarm();
  if (showApInfo && millis() - lastInteraction > 120000) {
    showApInfo = false;
    needRedraw = true;
  }
  if (launcherOpen && millis() - launcherAt > 10000UL) {
    launcherOpen = false;
    needRedraw = true;
    transDir = 2;
  }

  if (!launcherOpen) setPage = -1;
  if (alarmEdit >= 0 && (curPage != P_ALARMS || millis() - lastInteraction > 10000)) alarmEditClose();
  // okno aktualizacji: pokaż, gdy jest nowa wersja i nic innego nie jest otwarte
  if (!showUpd && upd.avail && updShownFor != upd.latest && millis() >= updSnooze && !launcherOpen && alarmEdit < 0 && !alarmOn &&
      !notifOn && !showApInfo && !apMode && !isNight()) {
    showUpd = true;
    updShownFor = upd.latest;
    lastInteraction = millis();
    transDir = 2;
    playMelody(MEL_NOTIFY, MEL_NOTIFY_N);
  }
  if (showUpd && millis() - lastInteraction > 60000) updLater();
  if (updInstallReq) {
    updInstallReq = false;
    showUpd = false;
    updateInstall();
    transDir = 2;
  }
  {
    static bool usbWas = false;
    bool usbNow = usbSessionActive();
    if (usbNow != usbWas) {
      usbWas = usbNow;
      transDir = 2;
      needRedraw = true;
      if (usbNow) launcherOpen = false, setPage = -1;
      else usbRestartReq = true;  // koniec sesji USB (rozłączenie na stronie albo wyjęty kabel) – czysty restart
    }
  }
  if (!launcherOpen && !pageEnabled(curPage)) nextPage(1);
  uint8_t br = cfg.brightness;
  if (isNight() && !alarmOn && !notifOn && millis() - lastInteraction > 20000) br = cfg.nightBrightness;
  setBacklight(br);

  bool busy = usbSessionActive() || showUpd || alarmEdit >= 0 || launcherOpen || showApInfo || notifOn || alarmOn || apMode || (curPage == P_TIMER && tmRunning);
  uint32_t pageMs = cfg.pageInterval * 1000UL;
  bool ticker = curPage == P_CRYPTO || curPage == P_FX || curPage == P_STOCKS;
  bool carousel = groupCount() > 1 && inGroup(curPage);
  if (carousel && cfg.groupSec) pageMs = cfg.groupSec * 1000UL;  // własny czas kroku karuzeli
  if (ticker) pageMs = ticker && carousel && cfg.groupSec ? tickCount(curPage) * stepMs(curPage) : max(pageMs, (uint32_t)(tickCount(curPage) * stepMs(curPage)));
  uint32_t idle = carousel ? 10000 : 30000;  // w karuzeli rusza szybciej po dotknięciu
  if ((cfg.autoRotate || carousel) && !busy && millis() - lastInteraction > idle && millis() - pageShownAt > pageMs) autoNext();

  // zmiana pozycji notowań / zdjęcia – przed rysowaniem, żeby zadziałało przejście
  bool overlay = usbSessionActive() || showUpd || launcherOpen || notifOn || showApInfo || apMode || alarmOn;
  if (!overlay && (curPage == P_CRYPTO || curPage == P_FX || curPage == P_STOCKS)) tickAdvance(curPage, false);
  if (!overlay && curPage == P_PHOTO && !photos.empty() && photoShownAt && millis() - photoShownAt > cfg.photoInterval * 1000UL) {
    photoNext = true;
    photoShownAt = millis();
    transDir = 2;
    needRedraw = true;
  }
  // częstotliwość odświeżania: animowane elementy częściej, reszta co sekundę
  uint32_t gap = 1000;
  if (alarmOn) gap = 50;
  else if (!overlay && curPage == P_CLOCK && cfg.clockFace == 1) gap = 100;
  else if (!overlay && curPage == P_CLOCK && cfg.showSeconds) gap = 200;
  else if (!overlay && curPage == P_TIMER && tmRunning) gap = tmMode == 1 ? 100 : 250;
  if (isNight() && !alarmOn) gap = max(gap, (uint32_t)1000);
  if (usbSessionActive() && !alarmOn) gap = 1000;  // statyczny ekran, odświeżany raz na sekundę (zegar)
  int sec = timeValid() ? nowTm().tm_sec : (millis() / 1000) % 60;
  static uint32_t lastFrame = 0;
  // zabezpieczenie: jeśli klatka rysuje się dłużej, niż zakładano, zwolnij animacje
  static uint32_t renderCost = 0;
  gap = max(gap, renderCost * 2);
  if (needRedraw || sec != lastSec || millis() - lastFrame >= gap) {
    needRedraw = false;
    lastSec = sec;
    lastFrame = millis();
    uint32_t t0 = millis();
    render();
    uint32_t dt = millis() - t0;
    renderCost = (renderCost * 3 + dt) / 4;  // średnia krocząca
  }
}
