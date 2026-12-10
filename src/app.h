// Lumen Desk — wspólne definicje
#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include <Arduino_GFX_Library.h>
#include <ArduinoJson.h>
#include <freertos/semphr.h>

#define FW_VERSION "2.18.0"
#define FW_NAME "Lumen Desk"

// ---------- Piny NM-CYD-C5 ----------
#define PIN_SCK 6
#define PIN_MOSI 7
#define PIN_MISO 2
#define PIN_TFT_CS 23
#define PIN_TFT_DC 24
#define PIN_TFT_BL 25
#define PIN_TOUCH_CS 1
#define PIN_SD_CS 10
#define PIN_RGB 27
#define PIN_SPEAKER 26
#define PIN_BOOT 0

#define SCREEN_W 320
#define SCREEN_H 240

// ---------- Kolory (RGB565) ----------
#define C565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
#define COL_BLACK 0x0000
#define COL_WHITE 0xFFFF

struct Theme {
  uint16_t bg, card, card2, text, dim, accent, accent2, good, bad, warn;
};
extern Theme T;
void applyTheme(uint8_t idx);

// ---------- Strony ----------
enum PageId : uint8_t {
  P_CLOCK = 0,
  P_ALARMS,  // (dawniej zegar analogowy – teraz wybór tarczy jest w ustawieniach zegara)
  P_WEATHER,
  P_FORECAST,
  P_CRYPTO,
  P_FX,
  P_PHOTO,
  P_COUNTDOWN,
  P_PCMON,
  P_TIMER,
  P_WIFISCAN,
  P_SYSTEM,
  P_STOCKS,  // dodane w 2.2 – na końcu, by nie zmieniać numeracji
  P_COUNT
};

// ---------- Konfiguracja ----------
#define MAX_ALARMS 5
#define MAX_LOCS 6
struct LocCfg {
  String n;
  float a = 0, o = 0;
};
enum AlarmMode : uint8_t { AM_DAILY = 0, AM_DAYS = 1, AM_ONCE = 2 };
struct AlarmCfg {
  bool on = true;
  uint16_t t = 7 * 60;      // minuty od północy
  uint8_t mode = AM_DAILY;  // codziennie / wybrane dni / jednorazowo
  uint8_t days = 0x1F;      // bit0 = poniedziałek ... bit6 = niedziela
  uint32_t date = 0;        // jednorazowy: RRRRMMDD, 0 = najbliższe wystąpienie
  String label;
};

struct Config {
  // Wi-Fi
  String ssid, pass, ssid2, pass2;
  String hostname = "lumendesk";
  uint8_t band = 0;  // 0 auto, 1 tylko 2.4 GHz, 2 tylko 5 GHz
  // Hotspot serwisowy (AP równolegle z połączeniem z siecią – dla sieci z izolacją klientów)
  bool svcAlways = false;  // zawsze włączony (inaczej wyłącza się po 30 min)
  String svcPass = "";     // puste = hasło generowane z MAC
  // Lokalizacja / czas
  String city = "London";
  float lat = 51.5074f, lon = -0.1278f;
  LocCfg locs[MAX_LOCS];  // zapisane lokalizacje do szybkiego wyboru
  uint8_t locCount = 0;
  String tzName = "Europe/London";
  String tz = "GMT0BST,M3.5.0/1,M10.5.0";
  bool h24 = true;
  bool showSeconds = true;
  bool fahrenheit = false;
  uint8_t lang = 1;  // 0 = PL, 1 = EN (wybierany przy pierwszej konfiguracji)
  // Wyświetlacz
  uint8_t brightness = 180;
  bool flip = false;
  bool invert = false;
  uint8_t theme = 0;
  bool anim = true;  // animacje przejść
  bool nightOn = true;
  uint16_t nightStart = 23 * 60, nightEnd = 7 * 60;
  uint8_t nightBrightness = 8;
  // Strony
  uint32_t pages = 0x1FFF & ~(1u << P_WIFISCAN);
  bool autoRotate = true;
  uint16_t pageInterval = 15;
  // Krypto / waluty
  String coins = "bitcoin,ethereum,solana";
  String vs = "usd";
  String fxBase = "GBP";
  String fxSymbols = "PLN,EUR,USD";
  // Spółki (Yahoo Finance)
  String stocks = "NVDA,TSLA,AAPL,MSFT";
  uint8_t stocksRefresh = 5;  // minuty
  uint8_t stocksRange = 0;    // 0 = 1 dzień, 1 = 5 dni, 2 = 1 miesiąc
  // Zegar – dodatkowe informacje o pogodzie (maska bitowa CI_*)
  uint16_t clockInfo = 0x23;  // max/min + odczuwalna + AQI
  // Karuzela – powiązane ekrany przewijane razem
  bool groupOn = false;
  uint16_t groupSec = 0;  // co ile sekund krok karuzeli (0 = jak zwykłe strony)
  uint32_t groupMask = (1u << 4) | (1u << 12) | (1u << 5);  // krypto + spółki + waluty
  uint8_t cryptoRefresh = 5;  // minuty
  uint8_t fxDays = 30;        // zakres wykresu walut: 7, 30 lub 90 dni
  uint16_t fxRefresh = 60;    // minuty (EBC publikuje kursy raz dziennie)
  uint8_t cryptoChart = 0;    // 0 = 24 h, 1 = 7 dni
  String cgKey = "";          // opcjonalny klucz CoinGecko (Demo API)
  uint8_t wxSrc = 0;          // pogoda: 0 = MET Norway (CC BY 4.0, także komercyjnie), 1 = Open-Meteo (tylko niekomercyjnie)
  bool aqOn = true;           // jakość powietrza z Open-Meteo/CAMS (użytek prywatny)
  String tdKey = "";          // klucz Twelve Data (spółki) – darmowy, do użytku osobistego
  String stockNames = "";     // nazwy spółek z panelu: "AAPL=Apple Inc|MSFT=Microsoft"
  uint8_t tickerMode = 1;     // 0 = lista (do 4 na ekranie), 1 = jedna pozycja na ekranie (widok wyróżniony)
  // pozycji na ekranie (1 = duży widok, 2–4 = lista) – osobno dla każdego ekranu notowań
  uint8_t cryptoPer = 1, stocksPer = 1, fxPer = 1;
  uint8_t tickerSec = 6;      // czas na jedną pozycję / stronę listy
  // Odliczanie
  String cdLabel = "";  // puste = „Wigilia” / „Christmas Eve”
  String cdDate = "2026-12-24T18:00";
  // Zdjęcia
  uint16_t photoInterval = 10;
  bool photoClock = true;
  // Dźwięk
  uint8_t volume = 40;
  bool chime = false;
  bool touchBeep = true;
  uint8_t soundMode = 0;  // 0 = proste (LEDC z wygasaniem), 1 = syntezator (SDM)
  // Alarmy (do 5)
  AlarmCfg alarms[MAX_ALARMS];
  uint8_t alarmCount = 0;
  uint8_t clockFace = 0;  // 0 = cyfrowy, 1 = tarcza
  uint8_t clockCard = 1;      // karta pod zegarem: bit0 pogoda, bit1 krypto, bit2 spółki, bit3 waluty
  uint8_t clockCardSec = 8;   // zmiana pozycji na karcie co … s
  bool updCheck = true;   // sprawdzaj aktualizacje na GitHubie
  // LED RGB
  uint8_t ledMode = 1;  // 0 wył., 1 tylko powiadomienia, 2 kolor wg temperatury, 3 tęcza
  uint8_t ledBright = 40;
  // Minutnik
  uint8_t pomoWork = 25, pomoBreak = 5;
  // Kalibracja dotyku (surowe -> ekran, orientacja bez obrotu)
  bool tcal = false;
  bool tswap = false;
  float tax = 0.0911f, tbx = -16.9f, tay = 0.0676f, tby = -16.9f;
};
extern Config cfg;
void configLoad();
void configSave();
void configToJson(JsonDocument &d, bool withSecrets);
void configFromJson(JsonVariantConst d);

// ---------- Dane z sieci ----------
struct WeatherData {
  bool valid = false;
  time_t updated = 0;
  float temp = 0, feels = 0, hum = 0, wind = 0, windDir = 0, pressure = 0, uv = 0;
  int code = 0;
  bool isDay = true;
  float hT[24];
  uint8_t hP[24];
  int hStart = 0;  // godzina pierwszego punktu
  int dCode[6];
  float dMax[6], dMin[6];
  uint8_t dPrec[6];
  uint8_t dWday[6];  // 0 = niedziela
  char sunrise[6] = "--:--", sunset[6] = "--:--";
  char err[48] = "";   // ostatni błąd pobierania (pusty = OK)
  uint8_t src = 0;     // 0 = MET Norway, 1 = Open-Meteo (także gdy MET zawiódł)
  bool aqValid = false;
  int aqi = 0;
  float pm25 = 0, pm10 = 0;
};
#define MAX_TICK 8
struct Coin {
  char sym[10];
  char name[20];
  double price, high, low;
  float change;
  float s7[56];   // 7 dni
  uint8_t n7;
  float s24[25];  // 24 h
  uint8_t n24;
};
struct CryptoData {
  bool valid = false;
  time_t updated = 0;
  uint8_t n = 0;
  Coin c[MAX_TICK];
  char err[40] = "";
};
struct FxData {
  bool valid = false;
  time_t updated = 0;
  uint8_t n = 0;
  char sym[MAX_TICK][4];
  double rate[MAX_TICK], prev[MAX_TICK];
  float hist[MAX_TICK][40];
  uint8_t histN = 0;
  char date[11];
  char err[40] = "";
};
struct Stock {
  char sym[12];
  char name[24];
  char ccy[4];
  double price, high, low, prev;
  float change;
  float s[56];
  uint8_t n;
  bool closed;
};
struct StockData {
  bool valid = false;
  time_t updated = 0;
  uint8_t n = 0;
  Stock st[MAX_TICK];
  char err[64] = "";
};
// bity cfg.clockInfo
enum : uint16_t { CI_MAXMIN = 1, CI_FEELS = 2, CI_HUM = 4, CI_WIND = 8, CI_PRESS = 16, CI_AQI = 32, CI_UV = 64, CI_SUN = 128, CI_RAIN = 256 };
struct PcData {
  uint32_t lastMs = 0;
  bool ever = false;
  float cpu = 0, ram = 0, gpu = -1, disk = -1, cpuT = -1, gpuT = -1, up = 0, down = 0;
  float ramUsedGb = 0, ramTotalGb = 0;
  char name[24] = "PC";
  float hist[64];
  uint8_t histN = 0;
};
extern WeatherData weather;
extern CryptoData crypto;
extern FxData fx;
extern StockData stocks;
extern PcData pc;
extern SemaphoreHandle_t dataMutex;
#define DATA_LOCK() xSemaphoreTake(dataMutex, portMAX_DELAY)
#define DATA_UNLOCK() xSemaphoreGive(dataMutex)

// ---------- Sieć ----------
extern bool apMode;
extern String apSsid;
extern bool svcApOn;
void serviceApSet(bool on);
String serviceApSsid();
String serviceApPass();
void netBegin();
void netLoop();
void netRequestRefresh();
void netStartTask();
void netRefreshCrypto();
void netRefreshFx();
void netRefreshStocks();
bool timeValid();
String ipString();
const char *bandName();

// ---------- WWW ----------
void webBegin();
void webLoop();

// ---------- Wyświetlacz ----------
extern Arduino_Canvas *gfx;
extern Arduino_GFX *tft;
extern bool sdOk;
void displayBegin();
void displayApplyOrientation();
void setBacklight(uint8_t v);
void backlightLoop();
// tekst (u8g2 + UTF-8)
int textW(const char *s, const uint8_t *font);
void textL(const char *s, int x, int y, const uint8_t *font, uint16_t c);
void textC(const char *s, int cx, int y, const uint8_t *font, uint16_t c);
void textR(const char *s, int rx, int y, const uint8_t *font, uint16_t c);
int textWrap(const char *s, int x, int y, int w, int lineH, const uint8_t *font, uint16_t c, int maxLines);
void card(int x, int y, int w, int h, uint16_t c);
void drawWeatherIcon(int cx, int cy, int s, int code, bool day, uint16_t bg);
void drawSparkline(const float *v, int n, int x, int y, int w, int h, uint16_t c, bool fill);
void drawQR(const char *text, int x, int y, int maxSize, uint16_t fg, uint16_t bg);
void drawWifiBars(int x, int y, int rssi, uint16_t c);
uint16_t lerpColor(uint16_t a, uint16_t b, float t);
uint16_t tempColor(float t);

// ---------- Dotyk ----------
enum TouchEvt : uint8_t { TE_NONE, TE_TAP, TE_LONG, TE_SWIPE_L, TE_SWIPE_R, TE_SWIPE_U, TE_SWIPE_D };
struct TouchEvent {
  TouchEvt type;
  int16_t x, y;
};
void touchBegin();
bool touchRaw(uint16_t &x, uint16_t &y, uint16_t &z);
bool touchPoint(int16_t &x, int16_t &y);
TouchEvent touchPoll();
void touchCalibrate();

// ---------- Dźwięk / LED ----------
struct Note {
  uint16_t f;
  uint16_t ms;
  uint8_t p;  // barwa: 0 dzwonek, 1 miękki ton, 2 puknięcie, 3 niskie „bum”
};
void soundBegin();
void soundLoop();
void beep(uint16_t f = 2200, uint16_t ms = 30);
void playMelody(const Note *n, uint8_t count, uint8_t repeat = 1);
void soundStop();
bool soundBusy();
void soundTap();    // „tuk” przy dotknięciu
void soundError();  // łagodna odmowa
extern const Note MEL_BOOT[];
extern const uint8_t MEL_BOOT_N;
extern const Note MEL_ALARM[];
extern const uint8_t MEL_ALARM_N;
extern const Note MEL_NOTIFY[];
extern const uint8_t MEL_NOTIFY_N;
extern const Note MEL_DONE[];
extern const uint8_t MEL_DONE_N;
extern const Note MEL_CHIME[];
extern const uint8_t MEL_CHIME_N;
void ledBegin();
void ledLoop();
void ledFlash(uint32_t color, uint16_t ms, uint8_t times);

// ---------- Strony / UI ----------
extern uint8_t curPage;
extern volatile bool needRedraw;
void pagesBegin();
void pagesLoop();
void gotoPage(int p);
void nextPage(int dir);
bool pageEnabled(uint8_t p);
const char *pageName(uint8_t p);
void showNotification(const String &title, const String &text, uint16_t color, uint16_t seconds, bool sound);
void startAlarm();
void stopAlarm();
void photosChanged();
bool alarmRinging();
void pcDataUpdated();
void themeChanged();
bool anyAlarmOn();
void usbConfigBegin();  // konfiguracja przez kabel USB (Web Serial)
// Tryb USB: gdy strona USB jest połączona, pobieranie danych i animacje są wstrzymane, a ekran pokazuje stan połączenia
extern volatile uint32_t usbSessionAt;
extern volatile bool usbRestartReq;  // po rozłączeniu strony USB: czysty restart
bool usbSessionActive();
// strażnik pętli głównej: restart, gdy pętla stoi > 45 s (poza długimi operacjami)
extern volatile uint32_t loopBeat;
extern volatile int longOps;
struct LongOp {
  LongOp() { longOps++; }
  ~LongOp() { longOps--, loopBeat = millis(); }
};

// ---- aktualizacje z GitHuba ----
#define UPD_REPO "TomaszK00/Lumen-Desk"
#define UPD_ASSET "lumen-desk-ota.bin"
struct UpdInfo {
  bool checked = false, avail = false;
  int code = 0;           // ostatni kod HTTP sprawdzania
  uint32_t checkedAt = 0; // millis()
  String latest, notes, url, digest;
  uint32_t size = 0;
};
extern UpdInfo upd;
extern volatile bool updInstallReq;
bool updateCheck();          // zapytanie do GitHuba (blokuje ~1–2 s)
void updateRequestCheck();   // sprawdzenie w tle (zadanie sieciowe)
void updateInstall();        // pobranie i instalacja – w głównej pętli
void bootIntro();
void drawSplash(const char *line1, const char *line2, int progress);
// ekran aktualizacji oprogramowania
enum { UPD_SRC_GITHUB = 0, UPD_SRC_WEB = 1, UPD_SRC_USB = 2 };
enum { UPD_ST_CONNECT = 0, UPD_ST_DOWNLOAD, UPD_ST_VERIFY, UPD_ST_WRITE, UPD_ST_DONE, UPD_ST_ERROR };
void drawUpdateScreen(uint8_t src, uint8_t stage, int pct, uint32_t done, uint32_t total, const char *info);
extern volatile bool uiHold;  // ekran „Gotowe – restart” zostaje do ponownego uruchomienia
bool isNight();

// ---------- Tłumaczenia ----------
const char *tr(const char *pl, const char *en);
const char *weatherDesc(int code);
const char *dayName(int wday);
const char *dayShort(int wday);
const char *monthGen(int mon);
