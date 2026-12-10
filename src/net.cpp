// Wi-Fi (2.4 + 5 GHz), portal konfiguracyjny, NTP i pobieranie danych w tle
#include "app.h"
#include <memory>
#include <esp_heap_caps.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <mbedtls/sha256.h>

WeatherData weather;
CryptoData crypto;
FxData fx;
StockData stocks;
PcData pc;
SemaphoreHandle_t dataMutex;

bool apMode = false;
bool svcApOn = false;
static uint32_t svcApStarted = 0;
String apSsid;
static DNSServer dns;
static volatile bool refreshReq = true;
static volatile bool refreshCrypto = false, refreshFx = false, refreshStocks = false;
static int lastHttp = 0;
char netConnErr[96] = "";  // ostatni powód nieudanego połączenia (TLS/DNS) – do diagnostyki w panelu
static void noteConnErr(WiFiClientSecure &cli, const char *url) {
  char b[64] = "";
  int c = cli.lastError(b, sizeof b);
  const char *h = strstr(url, "://");
  h = h ? h + 3 : url;
  char host[32];
  size_t k = 0;
  while (h[k] && h[k] != '/' && k < sizeof host - 1) host[k] = h[k], k++;
  host[k] = 0;
  snprintf(netConnErr, sizeof netConnErr, "%s: %s (%d) · RAM %u/%u B", host, b[0] ? b : "-", c,
           (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
  Serial.printf("[net] %s\n", netConnErr);
}
static uint32_t lastStaTry = 0;

bool timeValid() { return time(nullptr) > 1700000000; }
String ipString() { return apMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString(); }

const char *bandName() {
  if (WiFi.status() != WL_CONNECTED) return "-";
  return WiFi.getBand() == WIFI_BAND_5G ? "5 GHz" : "2.4 GHz";
}

void netRequestRefresh() { refreshReq = true; }
void netRefreshCrypto() { refreshCrypto = true; }
void netRefreshFx() { refreshFx = true; }
void netRefreshStocks() { refreshStocks = true; }

static void applyBand() {
  wifi_band_mode_t m = cfg.band == 1 ? WIFI_BAND_MODE_2G_ONLY : cfg.band == 2 ? WIFI_BAND_MODE_5G_ONLY : WIFI_BAND_MODE_AUTO;
  WiFi.setBandMode(m);
}

static bool tryConnect(const String &ssid, const String &pass, uint32_t ms, int progBase) {
  if (!ssid.length()) return false;
  Serial.printf("[wifi] łączenie z %s\n", ssid.c_str());
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    if (WiFi.status() == WL_CONNECTED) return true;
    String l2 = String(tr("Łączenie z ", "Connecting to ")) + ssid;
    drawSplash(tr("Wi-Fi", "Wi-Fi"), l2.c_str(), progBase + (millis() - t0) * 30 / ms);
    for (int i = 0; i < 20; i++) {
      backlightLoop();
      delay(10);
    }
  }
  return WiFi.status() == WL_CONNECTED;
}

static void startAP() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char b[32];
  snprintf(b, sizeof(b), "LumenDesk-%02X%02X", mac[4], mac[5]);
  apSsid = b;
  WiFi.mode(cfg.ssid.length() ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(apSsid.c_str());
  delay(100);
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  apMode = true;
  lastStaTry = millis();
  Serial.printf("[wifi] tryb AP: %s  %s\n", apSsid.c_str(), WiFi.softAPIP().toString().c_str());
}

static void onConnected() {
  Serial.printf("[wifi] połączono: %s  RSSI %d  kanał %d  pasmo %s\n", WiFi.localIP().toString().c_str(), WiFi.RSSI(),
                WiFi.channel(), bandName());
  configTzTime(cfg.tz.c_str(), "pool.ntp.org", "time.google.com", "time.cloudflare.com");
  MDNS.end();
  if (MDNS.begin(cfg.hostname.c_str())) MDNS.addService("http", "tcp", 80);
  refreshReq = true;
}

void netBegin() {
  WiFi.persistent(false);
  WiFi.setHostname(cfg.hostname.c_str());
  WiFi.mode(WIFI_STA);
  applyBand();
  WiFi.setAutoReconnect(true);
  setenv("TZ", cfg.tz.c_str(), 1);
  tzset();
  bool ok = tryConnect(cfg.ssid, cfg.pass, 20000, 40);
  if (!ok && cfg.ssid2.length()) ok = tryConnect(cfg.ssid2, cfg.pass2, 15000, 70);
  if (ok) onConnected();
  else startAP();
}

// ---------------- Hotspot serwisowy ----------------
// Gdy sieć (np. firmowa) blokuje komunikację między urządzeniami, Lumen Desk wystawia własną sieć
// równolegle z połączeniem z Wi-Fi. Telefon łączy się z nią i otwiera http://192.168.4.1
String serviceApSsid() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char b[32];
  snprintf(b, sizeof(b), "LumenDesk-%02X%02X", mac[4], mac[5]);
  return b;
}

String serviceApPass() {
  if (cfg.svcPass.length() >= 8) return cfg.svcPass;
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char b[20];
  snprintf(b, sizeof(b), "lumen-%02x%02x%02x", mac[3], mac[4], mac[5]);
  return b;
}

void serviceApSet(bool on) {
  if (apMode || on == svcApOn) return;
  if (on) {
    WiFi.mode(WIFI_AP_STA);
    // kanał AP automatycznie podąża za kanałem połączenia z routerem
    WiFi.softAP(serviceApSsid().c_str(), serviceApPass().c_str());
    svcApOn = true;
    svcApStarted = millis();
    Serial.printf("[wifi] hotspot serwisowy: %s  %s\n", serviceApSsid().c_str(), WiFi.softAPIP().toString().c_str());
  } else {
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    svcApOn = false;
    Serial.println("[wifi] hotspot serwisowy wyłączony");
  }
  needRedraw = true;
}

// Wywoływane z głównej pętli
void netLoop() {
  if (!apMode) {
    if (cfg.svcAlways && !svcApOn) serviceApSet(true);
    // bez opcji "zawsze" hotspot wyłącza się sam po 30 min (chyba że ktoś jest połączony)
    if (svcApOn && !cfg.svcAlways && millis() - svcApStarted > 30 * 60000UL) {
      if (WiFi.softAPgetStationNum() > 0) svcApStarted = millis();
      else serviceApSet(false);
    }
  }
  if (apMode) {
    dns.processNextRequest();
    // co 60 s ponów próbę połączenia ze skonfigurowaną siecią
    if (cfg.ssid.length() && millis() - lastStaTry > 60000) {
      lastStaTry = millis();
      WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
    }
    if (cfg.ssid.length() && WiFi.status() == WL_CONNECTED) {
      dns.stop();
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_STA);
      apMode = false;
      onConnected();
      needRedraw = true;
    }
  }
}

// ---------------- HTTP/JSON ----------------
static bool getJson(const String &url, JsonDocument &doc, JsonDocument *filter = nullptr, const char *hName = nullptr,
                    const char *hVal = nullptr) {
  WiFiClientSecure cli;
  cli.setInsecure();
  HTTPClient http;
  http.useHTTP10(true);
  http.setTimeout(12000);
  http.setConnectTimeout(8000);
  http.setUserAgent("LumenDesk/" FW_VERSION);
  if (!http.begin(cli, url)) return false;
  if (hName && hVal && *hVal) {
    if (!strcmp(hName, "User-Agent")) http.setUserAgent(hVal);  // addHeader pomija User-Agent
    else http.addHeader(hName, hVal);
  }
  int code = http.GET();
  lastHttp = code;
  if (code < 0) noteConnErr(cli, url.c_str());
  if (code != 200) {
    Serial.printf("[http] %d  %s\n", code, url.c_str());
    http.end();
    return false;
  }
  DeserializationError e = filter ? deserializeJson(doc, http.getStream(), DeserializationOption::Filter(*filter))
                                  : deserializeJson(doc, http.getStream());
  http.end();
  if (e) Serial.printf("[http] JSON: %s  %s\n", e.c_str(), url.c_str());
  return !e;
}

// ---------------- Aktualizacje z GitHuba ----------------
// Połączenia z weryfikacją certyfikatu (wbudowany zestaw CA z ESP-IDF), a pobrany plik jest dodatkowo
// sprawdzany sumą SHA-256 podaną przez GitHub dla załącznika wydania.
UpdInfo upd;
volatile bool updInstallReq = false;
static volatile bool updCheckReq = false, netPaused = false;
extern const uint8_t crtBundleStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t crtBundleEnd[] asm("_binary_x509_crt_bundle_end");

static void secureClient(WiFiClientSecure &c) { c.setCACertBundle(crtBundleStart, crtBundleEnd - crtBundleStart); }

static void parseVer(const char *s, int v[3]) {
  v[0] = v[1] = v[2] = 0;
  while (*s && (*s < '0' || *s > '9')) s++;
  sscanf(s, "%d.%d.%d", &v[0], &v[1], &v[2]);
}
static bool newerThan(const String &a, const char *b) {
  int x[3], y[3];
  parseVer(a.c_str(), x);
  parseVer(b, y);
  for (int i = 0; i < 3; i++)
    if (x[i] != y[i]) return x[i] > y[i];
  return false;
}

bool updateCheck() {
  WiFiClientSecure cli;
  secureClient(cli);
  HTTPClient http;
  http.useHTTP10(true);
  http.setTimeout(12000);
  http.setConnectTimeout(8000);
  http.setUserAgent("LumenDesk/" FW_VERSION);
  if (!http.begin(cli, "https://api.github.com/repos/" UPD_REPO "/releases/latest")) return false;
  http.addHeader("Accept", "application/vnd.github+json");
  int code = http.GET();
  upd.code = code;
  upd.checkedAt = millis();
  if (code != 200) {
    Serial.printf("[upd] HTTP %d\n", code);
    http.end();
    if (code == 404) upd.checked = true, upd.avail = false;  // brak wydań
    return false;
  }
  JsonDocument filter, doc;
  filter["tag_name"] = true;
  filter["body"] = true;
  filter["assets"][0]["name"] = true;
  filter["assets"][0]["browser_download_url"] = true;
  filter["assets"][0]["size"] = true;
  filter["assets"][0]["digest"] = true;
  DeserializationError e = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  http.end();
  if (e) return false;
  String tag = doc["tag_name"] | "", url, dig;
  uint32_t size = 0;
  for (JsonObject a : doc["assets"].as<JsonArray>())
    if (String(a["name"] | "") == UPD_ASSET) {
      url = a["browser_download_url"] | "";
      dig = a["digest"] | "";
      size = a["size"] | 0;
    }
  String notes = doc["body"] | "";
  notes.replace("\r", "");
  if (notes.length() > 1500) notes = notes.substring(0, 1500);
  upd.latest = tag;
  upd.url = url;
  upd.digest = dig;
  upd.size = size;
  upd.notes = notes;
  upd.avail = tag.length() && url.length() && newerThan(tag, FW_VERSION);
  upd.checked = true;
  Serial.printf("[upd] najnowsza %s, mam %s -> %s\n", tag.c_str(), FW_VERSION, upd.avail ? "jest aktualizacja" : "aktualna");
  if (upd.avail) needRedraw = true;
  return true;
}

void updateRequestCheck() { updCheckReq = true; }

static void updFail(const char *pl, const char *en) {
  Serial.printf("[upd] błąd: %s\n", en);
  drawUpdateScreen(UPD_SRC_GITHUB, UPD_ST_ERROR, 0, 0, 0, tr(pl, en));
  delay(4000);
  netPaused = false;
  needRedraw = true;
}

void updateInstall() {
  if (!upd.avail || !upd.url.length()) return;
  LongOp lo;
  netPaused = true;
  soundStop();
  delay(300);  // niech zadanie sieciowe skończy bieżące zapytanie
  setBacklight(max<int>(cfg.brightness, 120));
  drawUpdateScreen(UPD_SRC_GITHUB, UPD_ST_CONNECT, 0, 0, upd.size, upd.latest.c_str());
  // GitHub przekierowuje plik (302) na inny serwer (objects.githubusercontent.com). Wbudowane śledzenie
  // przekierowań w HTTPClient używa tego samego połączenia TLS i przy zmianie serwera potrafi zawieść,
  // dlatego każde przekierowanie obsługujemy sami, z nowym, czystym połączeniem.
  std::unique_ptr<WiFiClientSecure> cliP;
  std::unique_ptr<HTTPClient> httpP;
  String url = upd.url;
  int code = 0;
  for (int hop = 0; hop < 5; hop++) {
    httpP.reset();
    cliP.reset(new WiFiClientSecure());
    secureClient(*cliP);
    httpP.reset(new HTTPClient());
    HTTPClient &h = *httpP;
    h.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    h.setTimeout(15000);
    h.setConnectTimeout(10000);
    h.setUserAgent("LumenDesk/" FW_VERSION);
    const char *keys[] = {"Location"};
    h.collectHeaders(keys, 1);
    if (!h.begin(*cliP, url)) return updFail("Nie można połączyć", "Cannot connect");
    code = h.GET();
    lastHttp = code;
    if (code < 0) noteConnErr(*cliP, url.c_str());
    if (code == 301 || code == 302 || code == 303 || code == 307 || code == 308) {
      url = h.header("Location");
      h.end();
      Serial.printf("[upd] przekierowanie %d → %.60s…\n", code, url.c_str());
      if (!url.startsWith("https://")) break;
      continue;
    }
    break;
  }
  HTTPClient &http = *httpP;
  if (code != 200) {
    http.end();
    char pl[64], en[64];
    snprintf(pl, sizeof pl, "Serwer odpowiedział błędem (%d)", code);
    snprintf(en, sizeof en, "Server returned an error (%d)", code);
    return updFail(pl, en);
  }
  int len = http.getSize();
  if (len <= 0) len = upd.size;
  if (len <= 0 || !Update.begin(len)) {
    http.end();
    return updFail("Za mało miejsca na plik", "Not enough space");
  }
  WiFiClient *st = http.getStreamPtr();
  uint8_t *buf = (uint8_t *)malloc(4096);
  mbedtls_sha256_context sha;
  mbedtls_sha256_init(&sha);
  mbedtls_sha256_starts(&sha, 0);
  int got = 0, lastPct = -1;
  uint32_t lastData = millis();
  bool writeErr = false;
  while (got < len && buf) {
    int av = st->available();
    if (av > 0) {
      int n = st->readBytes(buf, min(av, 4096));
      if (n <= 0) continue;
      mbedtls_sha256_update(&sha, buf, n);
      if (Update.write(buf, n) != (size_t)n) {
        writeErr = true;
        break;
      }
      got += n;
      lastData = millis();
      int pct = (int)((int64_t)got * 100 / len);
      if (pct != lastPct && pct % 2 == 0) {
        lastPct = pct;
        drawUpdateScreen(UPD_SRC_GITHUB, UPD_ST_DOWNLOAD, min(pct, 99), got, len, upd.latest.c_str());
      }
    } else if (!http.connected() || millis() - lastData > 20000) break;
    else delay(2);
  }
  free(buf);
  uint8_t hash[32];
  mbedtls_sha256_finish(&sha, hash);
  mbedtls_sha256_free(&sha);
  http.end();
  if (writeErr || got != len) {
    Update.abort();
    return updFail("Przerwane pobieranie", "Download interrupted");
  }
  drawUpdateScreen(UPD_SRC_GITHUB, UPD_ST_VERIFY, 100, got, len, upd.latest.c_str());
  if (upd.digest.startsWith("sha256:")) {
    char hex[65];
    for (int i = 0; i < 32; i++) sprintf(hex + 2 * i, "%02x", hash[i]);
    if (!upd.digest.substring(7).equalsIgnoreCase(hex)) {
      Update.abort();
      return updFail("Plik uszkodzony (suma SHA-256)", "Corrupted file (SHA-256)");
    }
  }
  drawUpdateScreen(UPD_SRC_GITHUB, UPD_ST_WRITE, 100, got, len, upd.latest.c_str());
  if (!Update.end(true)) return updFail("Nie udało się zapisać", "Could not write firmware");
  drawUpdateScreen(UPD_SRC_GITHUB, UPD_ST_DONE, 100, got, len, upd.latest.c_str());
  Serial.println("[upd] OK, restart");
  delay(1200);
  ESP.restart();
}

static int dow(int y, int m, int d) {  // 0 = niedziela
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

static bool fetchWeatherOM() {  // Open-Meteo (darmowe tylko do użytku niekomercyjnego)
  String u = "https://api.open-meteo.com/v1/forecast?latitude=" + String(cfg.lat, 4) + "&longitude=" + String(cfg.lon, 4) +
             "&current=temperature_2m,relative_humidity_2m,apparent_temperature,is_day,weather_code,wind_speed_10m,"
             "wind_direction_10m,pressure_msl"
             "&hourly=temperature_2m,precipitation_probability"
             "&daily=weather_code,temperature_2m_max,temperature_2m_min,sunrise,sunset,precipitation_probability_max,uv_index_max"
             "&timezone=auto&forecast_days=6&forecast_hours=24";
  if (cfg.fahrenheit) u += "&temperature_unit=fahrenheit&wind_speed_unit=mph";
  JsonDocument d;
  if (!getJson(u, d)) {
    DATA_LOCK();
    snprintf(weather.err, sizeof weather.err, "Open-Meteo: %s (%d)", tr("błąd", "error"), lastHttp);
    DATA_UNLOCK();
    return false;
  }
  WeatherData w = weather;
  JsonObject c = d["current"];
  w.temp = c["temperature_2m"];
  w.feels = c["apparent_temperature"];
  w.hum = c["relative_humidity_2m"];
  w.wind = c["wind_speed_10m"];
  w.windDir = c["wind_direction_10m"];
  w.pressure = c["pressure_msl"];
  w.code = c["weather_code"];
  w.isDay = c["is_day"].as<int>() == 1;
  JsonArray ht = d["hourly"]["temperature_2m"], hp = d["hourly"]["precipitation_probability"];
  const char *h0 = d["hourly"]["time"][0] | "2000-01-01T00:00";
  w.hStart = atoi(h0 + 11);
  for (int i = 0; i < 24; i++) {
    w.hT[i] = ht[i] | 0.0f;
    w.hP[i] = hp[i] | 0;
  }
  JsonObject dl = d["daily"];
  for (int i = 0; i < 6; i++) {
    w.dCode[i] = dl["weather_code"][i] | 0;
    w.dMax[i] = dl["temperature_2m_max"][i] | 0.0f;
    w.dMin[i] = dl["temperature_2m_min"][i] | 0.0f;
    w.dPrec[i] = dl["precipitation_probability_max"][i] | 0;
    const char *t = dl["time"][i] | "2000-01-01";
    w.dWday[i] = dow(atoi(t), atoi(t + 5), atoi(t + 8));
  }
  w.uv = dl["uv_index_max"][0] | 0.0f;
  const char *sr = dl["sunrise"][0] | "0000-00-00T--:--";
  const char *ss = dl["sunset"][0] | "0000-00-00T--:--";
  if (strlen(sr) >= 16) strlcpy(w.sunrise, sr + 11, 6);
  if (strlen(ss) >= 16) strlcpy(w.sunset, ss + 11, 6);
  w.valid = true;
  w.updated = time(nullptr);
  DATA_LOCK();
  weather = w;
  DATA_UNLOCK();
  Serial.printf("[pogoda] %.1f°  kod %d\n", w.temp, w.code);
  return true;
}

// Pełne pobranie do bufora (HTTP/1.1, także odpowiedzi „chunked”), potem parsowanie z filtrem.
class PsBuf : public Stream {
 public:
  char *p = nullptr;
  size_t n = 0, cap = 0;
  ~PsBuf() { free(p); }
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t *d, size_t k) override {
    if (n + k + 1 > cap) {
      size_t nc = max<size_t>(cap ? cap * 2 : 65536, n + k + 1);
      char *q = (char *)(p ? ps_realloc(p, nc) : ps_malloc(nc));
      if (!q) return 0;
      p = q, cap = nc;
    }
    memcpy(p + n, d, k);
    n += k;
    p[n] = 0;
    return k;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
};

static bool getJsonFull(const char *url, JsonDocument &doc, JsonDocument &filter, const char *ua, char *err, size_t errN) {
  WiFiClientSecure cli;
  cli.setInsecure();
  HTTPClient http;
  http.setTimeout(15000);
  http.setConnectTimeout(8000);
  http.setUserAgent(ua);
  if (!http.begin(cli, url)) {
    snprintf(err, errN, "%s", tr("Błąd połączenia", "Connection error"));
    return false;
  }
  http.addHeader("Accept", "application/json");
  int code = http.GET();
  lastHttp = code;
  if (code < 0) noteConnErr(cli, url);
  if (code != 200 && code != 203) {  // 203 = wersja API wycofywana, dane nadal poprawne
    Serial.printf("[pogoda] HTTP %d %s\n", code, url);
    snprintf(err, errN, "%s (%d)", code < 0 ? tr("Błąd połączenia", "Connection error") : tr("Błąd serwera", "Server error"), code);
    http.end();
    return false;
  }
  PsBuf buf;
  int got = http.writeToStream(&buf);
  http.end();
  if (got <= 0 || !buf.n) {
    snprintf(err, errN, "%s (%d)", tr("Przerwane pobieranie", "Download interrupted"), got);
    return false;
  }
  DeserializationError e = deserializeJson(doc, buf.p, buf.n, DeserializationOption::Filter(filter));
  if (e) {
    Serial.printf("[pogoda] JSON: %s (%u B)\n", e.c_str(), (unsigned)buf.n);
    snprintf(err, errN, "%s: %s", tr("Błędne dane", "Bad data"), e.c_str());
    return false;
  }
  return true;
}

// ---------------- Pogoda: MET Norway (api.met.no) ----------------
// Dane na licencji CC BY 4.0 / NLOD – wolno ich używać także komercyjnie, z podaniem źródła
// („Dane: MET Norway”). Warunek serwisu: User-Agent z nazwą aplikacji i kontaktem.
static const char *MET_UA = "LumenDesk/" FW_VERSION " github.com/TomaszK00/Lumen-Desk";

static time_t utcFromIso(const char *s) {  // "2026-12-10T07:00:00Z"
  int y = atoi(s), m = atoi(s + 5), d = atoi(s + 8), hh = atoi(s + 11), mm = atoi(s + 14);
  y -= m <= 2;
  int era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  long days = era * 146097L + (long)doe - 719468L;
  return (time_t)days * 86400 + hh * 3600 + mm * 60;
}

static int metCode(const char *sym, int *isDay) {
  if (!sym || !*sym) return -1;
  String b = sym;
  if (isDay) *isDay = b.endsWith("_day") ? 1 : b.endsWith("_night") ? 0 : -1;
  int us = b.indexOf('_');
  if (us > 0) b = b.substring(0, us);
  if (b.indexOf("thunder") >= 0) return 95;
  if (b == "clearsky") return 0;
  if (b == "fair") return 1;
  if (b == "partlycloudy") return 2;
  if (b == "cloudy") return 3;
  if (b == "fog") return 45;
  if (b == "lightrain") return 61;
  if (b == "rain") return 63;
  if (b == "heavyrain") return 65;
  if (b == "lightrainshowers") return 80;
  if (b == "rainshowers") return 81;
  if (b == "heavyrainshowers") return 82;
  if (b.startsWith("lightsleet")) return 66;
  if (b.indexOf("sleet") >= 0) return 67;
  if (b == "lightsnow") return 71;
  if (b == "snow") return 73;
  if (b == "heavysnow") return 75;
  if (b == "lightsnowshowers" || b == "snowshowers") return 85;
  if (b == "heavysnowshowers") return 86;
  return 3;
}

// wschód i zachód słońca (algorytm z „Almanac for Computers”), wynik w minutach czasu lokalnego; -1 = brak
static void sunTimes(float lat, float lon, int doy, int tzMin, int &rise, int &set) {
  const float D = 0.01745329f, zen = 90.833f;
  float lngH = lon / 15;
  for (int k = 0; k < 2; k++) {
    float t = doy + ((k ? 18 : 6) - lngH) / 24;
    float M = 0.9856f * t - 3.289f;
    float L = fmodf(M + 1.916f * sinf(M * D) + 0.020f * sinf(2 * M * D) + 282.634f + 720, 360);
    float RA = fmodf(atanf(0.91764f * tanf(L * D)) / D + 720, 360);
    RA += floorf(L / 90) * 90 - floorf(RA / 90) * 90;
    RA /= 15;
    float sinDec = 0.39782f * sinf(L * D), cosDec = cosf(asinf(sinDec));
    float cosH = (cosf(zen * D) - sinDec * sinf(lat * D)) / (cosDec * cosf(lat * D));
    if (cosH > 1 || cosH < -1) {
      rise = set = -1;
      return;
    }
    float H = (k ? acosf(cosH) / D : 360 - acosf(cosH) / D) / 15;
    float T = H + RA - 0.06571f * t - 6.622f;
    float UT = fmodf(T - lngH + 48, 24);
    int mins = ((int)lroundf(UT * 60) + tzMin + 2880) % 1440;
    (k ? set : rise) = mins;
  }
}

static int tzOffsetMin(time_t t) {
  struct tm l, g;
  localtime_r(&t, &l);
  gmtime_r(&t, &g);
  int d = l.tm_yday - g.tm_yday;
  if (l.tm_year != g.tm_year) d = l.tm_year > g.tm_year ? 1 : -1;
  return d * 1440 + (l.tm_hour - g.tm_hour) * 60 + (l.tm_min - g.tm_min);
}

static float apparentC(float t, float rh, float ws) {  // temperatura odczuwalna (wzór BoM, jak w Open-Meteo)
  float e = rh / 100 * 6.105f * expf(17.27f * t / (237.7f + t));
  return t + 0.33f * e - 0.70f * ws - 4.0f;
}

static bool fetchWeatherMet() {
  char u[160];
  snprintf(u, sizeof u, "https://api.met.no/weatherapi/locationforecast/2.0/complete?lat=%.4f&lon=%.4f", cfg.lat, cfg.lon);
  JsonDocument f;
  JsonObject ts = f["properties"]["timeseries"][0].to<JsonObject>();
  ts["time"] = true;
  JsonObject det = ts["data"]["instant"]["details"].to<JsonObject>();
  for (const char *k : {"air_temperature", "relative_humidity", "wind_speed", "wind_from_direction", "air_pressure_at_sea_level",
                        "ultraviolet_index_clear_sky"})
    det[k] = true;
  ts["data"]["next_1_hours"]["summary"]["symbol_code"] = true;
  ts["data"]["next_1_hours"]["details"]["probability_of_precipitation"] = true;
  ts["data"]["next_6_hours"]["summary"]["symbol_code"] = true;
  ts["data"]["next_6_hours"]["details"]["probability_of_precipitation"] = true;
  ts["data"]["next_6_hours"]["details"]["air_temperature_max"] = true;
  ts["data"]["next_6_hours"]["details"]["air_temperature_min"] = true;
  ts["data"]["next_12_hours"]["summary"]["symbol_code"] = true;
  JsonDocument d;
  char err[48];
  if (!getJsonFull(u, d, f, MET_UA, err, sizeof err)) {
    DATA_LOCK();
    strlcpy(weather.err, err, sizeof weather.err);
    DATA_UNLOCK();
    return false;
  }
  JsonArray arr = d["properties"]["timeseries"];
  if (arr.isNull() || !arr.size()) {
    DATA_LOCK();
    strlcpy(weather.err, tr("Brak prognozy w odpowiedzi", "No forecast in the reply"), sizeof weather.err);
    DATA_UNLOCK();
    return false;
  }
  bool F = cfg.fahrenheit;
  auto T = [F](float c) { return F ? c * 9 / 5 + 32 : c; };
  float wsK = F ? 2.23694f : 3.6f;  // m/s -> mph lub km/h
  time_t now = time(nullptr);
  int tz = tzOffsetMin(now);
  struct tm lt;
  localtime_r(&now, &lt);
  WeatherData w = weather;
  // bieżący punkt: ostatni nie późniejszy niż teraz
  int cur = 0, i = 0;
  for (JsonObject e : arr) {
    if (utcFromIso(e["time"] | "") <= now) cur = i;
    else break;
    i++;
  }
  JsonObject c = arr[cur]["data"];
  JsonObject cd = c["instant"]["details"];
  float tC = cd["air_temperature"] | 0.0f, rh = cd["relative_humidity"] | 0.0f, ws = cd["wind_speed"] | 0.0f;
  w.temp = T(tC);
  w.hum = rh;
  w.wind = ws * wsK;
  w.windDir = cd["wind_from_direction"] | 0.0f;
  w.pressure = cd["air_pressure_at_sea_level"] | 0.0f;
  w.feels = T(apparentC(tC, rh, ws));
  int dayFlag = -1;
  int code = metCode(c["next_1_hours"]["summary"]["symbol_code"] | (c["next_6_hours"]["summary"]["symbol_code"] | ""), &dayFlag);
  w.code = code < 0 ? 3 : code;
  int rise = -1, set = -1;
  sunTimes(cfg.lat, cfg.lon, lt.tm_yday + 1, tz, rise, set);
  int nowMin = lt.tm_hour * 60 + lt.tm_min;
  if (rise >= 0) {
    snprintf(w.sunrise, sizeof w.sunrise, "%02d:%02d", rise / 60, rise % 60);
    snprintf(w.sunset, sizeof w.sunset, "%02d:%02d", set / 60, set % 60);
  } else strcpy(w.sunrise, "--:--"), strcpy(w.sunset, "--:--");
  w.isDay = dayFlag >= 0 ? dayFlag == 1 : (rise >= 0 ? (nowMin >= rise && nowMin < set) : (lt.tm_mon >= 3 && lt.tm_mon <= 8) == (cfg.lat > 0));
  // godzinowo: 24 punkty od bieżącej godziny
  {
    struct tm h0;
    time_t t0 = utcFromIso(arr[cur]["time"] | "");
    localtime_r(&t0, &h0);
    w.hStart = h0.tm_hour;
    float lastT = tC;
    uint8_t lastP = 0;
    for (int k = 0; k < 24; k++) {
      time_t want = t0 + k * 3600L;
      // najbliższy punkt nie późniejszy niż „want” (po 2–3 dniach MET podaje co 6 h)
      int best = -1, j = 0;
      for (JsonObject e : arr) {
        time_t te = utcFromIso(e["time"] | "");
        if (te > want) break;
        if (j >= cur) best = j;
        j++;
      }
      if (best >= 0) {
        JsonObject e = arr[best]["data"];
        lastT = e["instant"]["details"]["air_temperature"] | lastT;
        lastP = e["next_1_hours"]["details"]["probability_of_precipitation"] | (e["next_6_hours"]["details"]["probability_of_precipitation"] | 0.0f);
      }
      w.hT[k] = T(lastT);
      w.hP[k] = lastP;
    }
  }
  // dziennie: 6 dni od dziś (czas lokalny)
  int dYmd[6];
  for (int k = 0; k < 6; k++) {
    time_t tk = now + k * 86400L;
    struct tm x;
    localtime_r(&tk, &x);
    dYmd[k] = (x.tm_year + 1900) * 10000 + (x.tm_mon + 1) * 100 + x.tm_mday;
    w.dWday[k] = x.tm_wday;
    w.dMax[k] = -1e9, w.dMin[k] = 1e9, w.dPrec[k] = 0, w.dCode[k] = -1;
  }
  int bestDist[6] = {99, 99, 99, 99, 99, 99};
  float uv = 0;
  for (JsonObject e : arr) {
    time_t te = utcFromIso(e["time"] | "");
    struct tm x;
    localtime_r(&te, &x);
    int ymd = (x.tm_year + 1900) * 10000 + (x.tm_mon + 1) * 100 + x.tm_mday, k = -1;
    for (int q = 0; q < 6; q++)
      if (dYmd[q] == ymd) k = q;
    if (k < 0) continue;
    JsonObject dd = e["data"];
    float t = dd["instant"]["details"]["air_temperature"] | NAN;
    if (!isnan(t)) w.dMax[k] = max(w.dMax[k], t), w.dMin[k] = min(w.dMin[k], t);
    JsonObject n6 = dd["next_6_hours"]["details"];
    if (!n6["air_temperature_max"].isNull()) w.dMax[k] = max(w.dMax[k], n6["air_temperature_max"].as<float>());
    if (!n6["air_temperature_min"].isNull()) w.dMin[k] = min(w.dMin[k], n6["air_temperature_min"].as<float>());
    float p = dd["next_1_hours"]["details"]["probability_of_precipitation"] | (n6["probability_of_precipitation"] | 0.0f);
    w.dPrec[k] = max<int>(w.dPrec[k], (int)p);
    if (k == 0) uv = max(uv, dd["instant"]["details"]["ultraviolet_index_clear_sky"] | 0.0f);
    // ikona dnia: prognoza najbliższa południa
    const char *sy = dd["next_6_hours"]["summary"]["symbol_code"] | (dd["next_12_hours"]["summary"]["symbol_code"] | (dd["next_1_hours"]["summary"]["symbol_code"] | ""));
    int cc = metCode(sy, nullptr), dist = abs(x.tm_hour - 11);
    if (cc >= 0 && dist < bestDist[k]) bestDist[k] = dist, w.dCode[k] = cc;
  }
  for (int k = 0; k < 6; k++) {
    if (w.dMax[k] < -1e8) w.dMax[k] = w.dMin[k] = tC;
    w.dMax[k] = T(w.dMax[k]);
    w.dMin[k] = T(w.dMin[k]);
    if (w.dCode[k] < 0) w.dCode[k] = 3;
  }
  w.uv = uv;
  w.valid = true;
  w.err[0] = 0;
  w.src = 0;
  w.updated = now;
  DATA_LOCK();
  weather = w;
  DATA_UNLOCK();
  Serial.printf("[pogoda] MET %.1f°  kod %d\n", w.temp, w.code);
  return true;
}

// MET Norway domyślnie; gdy zawiedzie – zapasowo Open-Meteo, żeby ekran nie stał na „Pobieranie…”
static bool fetchWeather() {
  int metCode = 0;
  if (cfg.wxSrc == 0) {
    if (fetchWeatherMet()) return true;
    metCode = lastHttp;
  }
  char metErr[48];
  strlcpy(metErr, weather.err, sizeof metErr);
  bool ok = fetchWeatherOM();
  DATA_LOCK();
  if (ok) {
    weather.src = 1;
    if (cfg.wxSrc == 0) snprintf(weather.err, sizeof weather.err, "MET: %s", metErr);  // informacja dla panelu
    else weather.err[0] = 0;
  } else if (lastHttp < 0 && (cfg.wxSrc == 1 || metCode < 0)) {
    // żaden serwer nie odpowiada – zwykle sieć Wi-Fi bez dostępu do internetu (np. strona logowania)
    if (cfg.wxSrc == 0) snprintf(weather.err, sizeof weather.err, "%s (%d/%d)", tr("Brak połączenia z serwerami", "Cannot reach the servers"), metCode, lastHttp);
    else snprintf(weather.err, sizeof weather.err, "%s (%d)", tr("Brak połączenia z serwerami", "Cannot reach the servers"), lastHttp);
  } else if (!weather.err[0] || cfg.wxSrc == 1) {
    snprintf(weather.err, sizeof weather.err, "%s (%d)", tr("Błąd pobierania pogody", "Weather download error"), lastHttp);
  }
  DATA_UNLOCK();
  if (!ok) Serial.printf("[pogoda] błąd: %s\n", weather.err);
  return ok;
}

static bool fetchAir() {
  if (!cfg.aqOn) {
    DATA_LOCK();
    weather.aqValid = false;
    DATA_UNLOCK();
    return true;
  }
  String u = "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=" + String(cfg.lat, 4) +
             "&longitude=" + String(cfg.lon, 4) + "&current=european_aqi,pm2_5,pm10";
  JsonDocument d;
  if (!getJson(u, d)) return false;
  DATA_LOCK();
  weather.aqi = d["current"]["european_aqi"] | 0;
  weather.pm25 = d["current"]["pm2_5"] | 0.0f;
  weather.pm10 = d["current"]["pm10"] | 0.0f;
  weather.aqValid = true;
  DATA_UNLOCK();
  return true;
}

static void setErr(char *dst, size_t n) {
  if (lastHttp == 429) strlcpy(dst, tr("Limit zapytań - spróbuję później", "Rate limited - will retry"), n);
  else if (lastHttp == 401 || lastHttp == 403) strlcpy(dst, tr("Odmowa dostępu (klucz API?)", "Access denied (API key?)"), n);
  else if (lastHttp == 200) strlcpy(dst, tr("Błędne dane z serwera", "Bad data from server"), n);
  else snprintf(dst, n, "%s (%d)", tr("Błąd połączenia", "Connection error"), lastHttp);
}

static bool fetchCrypto() {
  String ids = cfg.coins;
  ids.replace(" ", "");
  ids.toLowerCase();
  if (!ids.length()) return false;
  String vs = cfg.vs;
  vs.toLowerCase();
  String u = "https://api.coingecko.com/api/v3/coins/markets?vs_currency=" + vs + "&ids=" + ids +
             "&sparkline=true&price_change_percentage=24h&per_page=20";
  JsonDocument filter;
  filter[0]["id"] = true;
  filter[0]["symbol"] = true;
  filter[0]["name"] = true;
  filter[0]["current_price"] = true;
  filter[0]["high_24h"] = true;
  filter[0]["low_24h"] = true;
  filter[0]["price_change_percentage_24h"] = true;
  filter[0]["sparkline_in_7d"]["price"] = true;
  JsonDocument d;
  bool ok = getJson(u, d, &filter, "x-cg-demo-api-key", cfg.cgKey.c_str());
  static CryptoData c;  // statycznie – struktura jest spora
  if (!ok) {
    DATA_LOCK();
    setErr(crypto.err, sizeof(crypto.err));
    DATA_UNLOCK();
    return false;
  }
  c = CryptoData();
  // zachowaj kolejność wybraną przez użytkownika
  int start = 0;
  while (start < (int)ids.length() && c.n < MAX_TICK) {
    int comma = ids.indexOf(',', start);
    if (comma < 0) comma = ids.length();
    String id = ids.substring(start, comma);
    start = comma + 1;
    for (JsonObject o : d.as<JsonArray>()) {
      if (id != o["id"].as<const char *>()) continue;
      Coin &k = c.c[c.n++];
      String sy = o["symbol"] | "?";
      sy.toUpperCase();
      strlcpy(k.sym, sy.c_str(), sizeof(k.sym));
      strlcpy(k.name, o["name"] | "", sizeof(k.name));
      k.price = o["current_price"] | 0.0;
      k.high = o["high_24h"] | 0.0;
      k.low = o["low_24h"] | 0.0;
      k.change = o["price_change_percentage_24h"] | 0.0f;
      JsonArray sp = o["sparkline_in_7d"]["price"];
      int n = sp.size();
      k.n7 = k.n24 = 0;
      if (n > 1) {
        int target = min(56, n);
        for (int i = 0; i < target; i++) k.s7[k.n7++] = sp[(long)i * (n - 1) / (target - 1)].as<float>();
        int from = max(0, n - 25);  // dane godzinowe – ostatnie 24 h
        for (int i = from; i < n && k.n24 < 25; i++) k.s24[k.n24++] = sp[i].as<float>();
        // ostatni punkt = aktualna cena
        if (k.n24) k.s24[k.n24 - 1] = k.price;
      }
      break;
    }
  }
  if (!c.n) {
    DATA_LOCK();
    strlcpy(crypto.err, tr("Nie znaleziono monet - sprawdź ID", "Coins not found - check IDs"), sizeof(crypto.err));
    DATA_UNLOCK();
    return false;
  }
  c.valid = true;
  c.updated = time(nullptr);
  DATA_LOCK();
  crypto = c;
  DATA_UNLOCK();
  needRedraw = true;
  return true;
}

static bool fetchFx() {
  if (!timeValid()) return false;
  int days = cfg.fxDays == 7 || cfg.fxDays == 90 ? cfg.fxDays : 30;
  time_t now = time(nullptr);
  time_t st = now - (time_t)(days + 6) * 86400;  // zapas na weekendy i święta
  time_t cut = now - (time_t)days * 86400;
  struct tm tmv;
  char ds[12], cs[12];
  localtime_r(&st, &tmv);
  strftime(ds, sizeof(ds), "%Y-%m-%d", &tmv);
  localtime_r(&cut, &tmv);
  strftime(cs, sizeof(cs), "%Y-%m-%d", &tmv);
  String syms = cfg.fxSymbols;
  syms.replace(" ", "");
  syms.toUpperCase();
  String base = cfg.fxBase;
  base.toUpperCase();
  String u = "https://api.frankfurter.dev/v1/" + String(ds) + "..?base=" + base + "&symbols=" + syms;
  JsonDocument d;
  if (!getJson(u, d)) {
    DATA_LOCK();
    setErr(fx.err, sizeof(fx.err));
    DATA_UNLOCK();
    return false;
  }
  static FxData f;
  f = FxData();
  int start = 0;
  while (start < (int)syms.length() && f.n < MAX_TICK) {
    int comma = syms.indexOf(',', start);
    if (comma < 0) comma = syms.length();
    String s = syms.substring(start, comma);
    start = comma + 1;
    if (s.length() == 3 && s != base) strlcpy(f.sym[f.n++], s.c_str(), 4);
  }
  // wszystkie notowania z zakresu, potem zmniejszenie do maks. 40 punktów
  static float tmp[MAX_TICK][80];
  int cnt = 0;
  JsonObject rates = d["rates"];
  for (JsonPair p : rates) {
    if (strcmp(p.key().c_str(), cs) < 0 && rates.size() > 2) continue;  // przed początkiem zakresu
    if (cnt >= 80) break;
    for (int i = 0; i < f.n; i++) tmp[i][cnt] = p.value()[f.sym[i]] | 0.0f;
    strlcpy(f.date, p.key().c_str(), sizeof(f.date));
    cnt++;
  }
  if (cnt < 1) return false;
  int target = min(40, cnt);
  for (int i = 0; i < f.n; i++)
    for (int k = 0; k < target; k++) f.hist[i][k] = tmp[i][target > 1 ? (long)k * (cnt - 1) / (target - 1) : 0];
  f.histN = target;
  for (int i = 0; i < f.n; i++) {
    f.rate[i] = tmp[i][cnt - 1];
    f.prev[i] = cnt > 1 ? tmp[i][cnt - 2] : f.rate[i];
  }
  f.valid = true;
  f.updated = now;
  DATA_LOCK();
  fx = f;
  DATA_UNLOCK();
  needRedraw = true;
  return true;
}

// ---------------- Spółki: Twelve Data (własny darmowy klucz, do użytku osobistego) ----------------
// Darmowy plan: 800 kredytów dziennie i 8 na minutę; 1 symbol = 1 kredyt. Rynki USA (+ forex, krypto).
static String stockName(const String &sym) {
  String all = "|" + cfg.stockNames + "|";
  int i = all.indexOf("|" + sym + "=");
  if (i < 0) return "";
  int a = i + sym.length() + 2, b = all.indexOf('|', a);
  return all.substring(a, b);
}

static bool parseTdSeries(const String &sym, JsonObject o, Stock &k, uint8_t r) {
  if (String(o["status"] | "") != "ok") {
    Serial.printf("[spółki] %s: %s\n", sym.c_str(), (const char *)(o["message"] | "?"));
    return false;
  }
  JsonArray v = o["values"];  // od najnowszego
  int n = v.size();
  if (n < 2) return false;
  String shown = sym;
  int col = shown.indexOf(':');
  if (col > 0) shown = shown.substring(0, col);
  strlcpy(k.sym, shown.c_str(), sizeof(k.sym));
  strlcpy(k.name, stockName(sym).c_str(), sizeof(k.name));
  String ccy = o["meta"]["currency"] | "USD";
  double div = 1;
  if (ccy == "GBp" || ccy == "GBX") ccy = "GBP", div = 100;
  strlcpy(k.ccy, ccy.c_str(), sizeof(k.ccy));
  auto close = [&](int i) { return atof(v[i]["close"] | "0") / div; };
  k.price = close(0);
  int last;  // ostatni punkt wykresu (najstarszy), reszta to „poprzednie zamknięcie”
  if (r == 0) {  // 1 dzień: słupki z dzisiejszej sesji, poprzednie zamknięcie = ostatni słupek dnia wcześniej
    String day = String(v[0]["datetime"] | "").substring(0, 10);
    last = 0;
    while (last + 1 < n && String(v[last + 1]["datetime"] | "").startsWith(day)) last++;
    k.prev = last + 1 < n ? close(last + 1) : close(last);
  } else {
    last = n - 2;
    k.prev = close(n - 1);
  }
  k.high = k.low = k.price;
  for (int i = 0; i <= last; i++) {
    k.high = max(k.high, atof(v[i]["high"] | "0") / div);
    k.low = min(k.low, atof(v[i]["low"] | "0") / div);
  }
  k.change = k.prev > 0 ? (k.price / k.prev - 1) * 100 : 0;
  k.closed = false;
  int cnt = last + 1;
  k.n = 0;
  if (cnt > 1) {
    int target = min(56, cnt);
    for (int i = 0; i < target; i++) k.s[k.n++] = close(last - (int)((long)i * (cnt - 1) / (target - 1)));
  } else k.s[k.n++] = k.price, k.s[k.n++] = k.price;
  return true;
}

static uint8_t stockCount() {
  String list = cfg.stocks;
  list.replace(" ", "");
  if (!list.length()) return 0;
  uint8_t n = 1;
  for (char ch : list) n += ch == ',';
  return min<uint8_t>(n, MAX_TICK);
}

static bool fetchStocks() {
  static StockData sd;
  if (!cfg.tdKey.length()) {
    DATA_LOCK();
    strlcpy(stocks.err, tr("Dodaj klucz Twelve Data: panel WWW → Akcje", "Add a Twelve Data key: web panel → Stocks"), sizeof(stocks.err));
    DATA_UNLOCK();
    return false;
  }
  String list = cfg.stocks;
  list.replace(" ", "");
  list.toUpperCase();
  String syms[MAX_TICK];
  int ns = 0, start = 0;
  while (start < (int)list.length() && ns < MAX_TICK) {
    int comma = list.indexOf(',', start);
    if (comma < 0) comma = list.length();
    String sym = list.substring(start, comma);
    start = comma + 1;
    if (sym.length()) syms[ns++] = sym;
  }
  if (!ns) return false;
  static const char *INTV[] = {"15min", "1h", "1day"};
  static const int OUT[] = {60, 36, 23};
  uint8_t r = cfg.stocksRange > 2 ? 0 : cfg.stocksRange;
  String q;
  for (int i = 0; i < ns; i++) q += (i ? "," : "") + syms[i];
  String u = "https://api.twelvedata.com/time_series?symbol=" + q + "&interval=" + INTV[r] + "&outputsize=" + OUT[r] +
             "&apikey=" + cfg.tdKey;
  JsonDocument d;
  bool ok = getJson(u, d);
  if (ok && String(d["status"] | "") == "error") {  // błąd całego zapytania (klucz, limit)
    int code = d["code"] | 0;
    lastHttp = code ? code : 400;
    Serial.printf("[spółki] Twelve Data: %s\n", (const char *)(d["message"] | "?"));
    ok = false;
  }
  if (!ok) {
    DATA_LOCK();
    setErr(stocks.err, sizeof(stocks.err));
    DATA_UNLOCK();
    return false;
  }
  sd = StockData();
  int fails = 0;
  for (int i = 0; i < ns; i++) {
    JsonObject o = ns == 1 ? d.as<JsonObject>() : d[syms[i]].as<JsonObject>();
    if (!o.isNull() && parseTdSeries(syms[i], o, sd.st[sd.n], r)) sd.n++;
    else fails++;
  }
  if (!sd.n) {
    DATA_LOCK();
    strlcpy(stocks.err, tr("Symbole spoza planu (USA)", "Symbols not on free plan"), sizeof(stocks.err));
    DATA_UNLOCK();
    return false;
  }
  sd.valid = true;
  sd.updated = time(nullptr);
  DATA_LOCK();
  stocks = sd;
  DATA_UNLOCK();
  needRedraw = true;
  Serial.printf("[spółki] %d OK, %d błędów\n", sd.n, fails);
  return true;
}

static void netTask(void *) {
  uint32_t tW = 0, tA = 0, tC = 0, tF = 0, tS = 0;
  bool firstW = true, firstA = true, firstC = true, firstF = true, firstS = true;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(1000));
    if (netPaused || usbSessionActive() || apMode || WiFi.status() != WL_CONNECTED) continue;
    uint32_t now = millis();
    // aktualizacje: minutę po starcie, potem co 6 godzin (lub na żądanie)
    if (updCheckReq || (cfg.updCheck && timeValid() && now > 60000 &&
                        (!upd.checkedAt || now - upd.checkedAt > (upd.checked ? 6 * 3600000UL : 15 * 60000UL)))) {
      updCheckReq = false;
      updateCheck();
    }
    if (refreshReq) {
      refreshReq = false;
      firstW = firstA = firstC = firstF = firstS = true;
    }
    if (firstW || now - tW > 15 * 60000UL) {
      bool ok = fetchWeather();
      tW = ok ? now : now - 14 * 60000UL;  // przy błędzie ponów za minutę
      firstW = false;
      if (ok) needRedraw = true;
    }
    if (firstA || now - tA > 30 * 60000UL) {
      bool ok = fetchAir();
      tA = ok ? now : now - 28 * 60000UL;
      firstA = false;
    }
    if (refreshCrypto) {
      refreshCrypto = false;
      firstC = true;
    }
    if (refreshFx) {
      refreshFx = false;
      firstF = true;
    }
    if (refreshStocks) {
      refreshStocks = false;
      firstS = true;
    }
    // Twelve Data (darmowo): 800 kredytów/dzień, 1 kredyt na symbol -> co najmniej ~2 min na symbol
    uint32_t sMin = (uint32_t)stockCount() * 1440UL * 60000UL / 760UL;
    uint32_t sInt = max<uint32_t>(cfg.stocksRefresh * 60000UL, sMin);
    if ((pageEnabled(P_STOCKS) || (pageEnabled(P_CLOCK) && (cfg.clockCard & 4))) && (firstS || now - tS > sInt)) {
      bool ok = fetchStocks();
      tS = ok ? now : now - (sInt > 90000UL ? sInt - 90000UL : 0);
      firstS = false;
    }
    uint32_t cInt = cfg.cryptoRefresh * 60000UL;
    if ((pageEnabled(P_CRYPTO) || (pageEnabled(P_CLOCK) && (cfg.clockCard & 2))) && (firstC || now - tC > cInt)) {
      bool ok = fetchCrypto();
      // przy błędzie ponów za minutę (przy limicie zapytań – za 2 min)
      uint32_t retry = lastHttp == 429 ? 120000UL : 60000UL;
      tC = ok ? now : now - (cInt > retry ? cInt - retry : 0);
      firstC = false;
    }
    uint32_t fInt = cfg.fxRefresh * 60000UL;
    if ((pageEnabled(P_FX) || (pageEnabled(P_CLOCK) && (cfg.clockCard & 8))) && timeValid() && (firstF || now - tF > fInt)) {
      bool ok = fetchFx();
      tF = ok ? now : now - (fInt - 60000UL);
      firstF = false;
    }
  }
}

static bool taskStarted = false;
void netStartTask() {
  if (taskStarted) return;
  taskStarted = true;
  xTaskCreate(netTask, "net", 16384, nullptr, 1, nullptr);
}
