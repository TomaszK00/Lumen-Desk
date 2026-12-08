// Wi-Fi (2.4 + 5 GHz), portal konfiguracyjny, NTP i pobieranie danych w tle
#include "app.h"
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
  drawSplash(tr("Aktualizacja nieudana", "Update failed"), tr(pl, en), 0);
  delay(3500);
  netPaused = false;
  needRedraw = true;
}

void updateInstall() {
  if (!upd.avail || !upd.url.length()) return;
  netPaused = true;
  soundStop();
  delay(300);  // niech zadanie sieciowe skończy bieżące zapytanie
  setBacklight(max<int>(cfg.brightness, 120));
  drawSplash(tr("Aktualizacja", "Updating"), tr("Łączenie z GitHubem…", "Connecting to GitHub…"), 0);
  WiFiClientSecure cli;
  secureClient(cli);
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(15000);
  http.setConnectTimeout(10000);
  http.setUserAgent("LumenDesk/" FW_VERSION);
  if (!http.begin(cli, upd.url)) return updFail("Nie można połączyć", "Cannot connect");
  int code = http.GET();
  if (code != 200) {
    http.end();
    return updFail("Serwer odpowiedział błędem", "Server returned an error");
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
        char l2[48];
        snprintf(l2, sizeof l2, "%s %s  ·  %d%%", tr("Pobieranie", "Downloading"), upd.latest.c_str(), pct);
        drawSplash(tr("Aktualizacja", "Updating"), l2, min(pct, 99));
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
  if (upd.digest.startsWith("sha256:")) {
    char hex[65];
    for (int i = 0; i < 32; i++) sprintf(hex + 2 * i, "%02x", hash[i]);
    if (!upd.digest.substring(7).equalsIgnoreCase(hex)) {
      Update.abort();
      return updFail("Plik uszkodzony (suma SHA-256)", "Corrupted file (SHA-256)");
    }
  }
  if (!Update.end(true)) return updFail("Nie udało się zapisać", "Could not write firmware");
  drawSplash(tr("Aktualizacja", "Updating"), tr("Gotowe – uruchamiam ponownie", "Done – restarting"), 100);
  Serial.println("[upd] OK, restart");
  delay(1200);
  ESP.restart();
}

static int dow(int y, int m, int d) {  // 0 = niedziela
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

static bool fetchWeather() {
  String u = "https://api.open-meteo.com/v1/forecast?latitude=" + String(cfg.lat, 4) + "&longitude=" + String(cfg.lon, 4) +
             "&current=temperature_2m,relative_humidity_2m,apparent_temperature,is_day,weather_code,wind_speed_10m,"
             "wind_direction_10m,pressure_msl"
             "&hourly=temperature_2m,precipitation_probability"
             "&daily=weather_code,temperature_2m_max,temperature_2m_min,sunrise,sunset,precipitation_probability_max,uv_index_max"
             "&timezone=auto&forecast_days=6&forecast_hours=24";
  if (cfg.fahrenheit) u += "&temperature_unit=fahrenheit&wind_speed_unit=mph";
  JsonDocument d;
  if (!getJson(u, d)) return false;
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

static bool fetchAir() {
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

// ---------------- Spółki (Yahoo Finance, nieoficjalny endpoint wykresu v8, bez klucza) ----------------
static bool fetchStock(const String &sym, Stock &k) {
  static const char *RANGE[] = {"1d", "5d", "1mo"}, *INTV[] = {"5m", "30m", "1d"};
  uint8_t r = cfg.stocksRange > 2 ? 0 : cfg.stocksRange;
  String u = "https://query1.finance.yahoo.com/v8/finance/chart/" + sym + "?range=" + RANGE[r] + "&interval=" + INTV[r] +
             "&includePrePost=false";
  JsonDocument filter;
  JsonObject fm = filter["chart"]["result"][0]["meta"].to<JsonObject>();
  for (const char *f : {"symbol", "shortName", "longName", "currency", "regularMarketPrice", "regularMarketDayHigh", "regularMarketDayLow",
                        "previousClose", "chartPreviousClose", "regularMarketTime"})
    fm[f] = true;
  filter["chart"]["result"][0]["indicators"]["quote"][0]["close"] = true;
  JsonDocument d;
  if (!getJson(u, d, &filter, "User-Agent", "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/124.0 Safari/537.36"))
    return false;
  JsonObject res = d["chart"]["result"][0];
  JsonObject m = res["meta"];
  if (m.isNull() || m["regularMarketPrice"].isNull()) return false;
  // symbol do wyświetlenia bez sufiksu giełdy (CDR.WA -> CDR)
  String shown = sym;
  int dot = shown.indexOf('.');
  if (dot > 0) shown = shown.substring(0, dot);
  shown.replace("^", "");
  strlcpy(k.sym, shown.c_str(), sizeof(k.sym));
  const char *nm = m["shortName"] | (m["longName"] | "");
  strlcpy(k.name, nm, sizeof(k.name));
  String ccy = m["currency"] | "";
  double div = 1;
  if (ccy == "GBp" || ccy == "GBX") {  // giełda londyńska podaje pensy
    ccy = "GBP";
    div = 100;
  }
  strlcpy(k.ccy, ccy.c_str(), sizeof(k.ccy));
  k.price = (m["regularMarketPrice"] | 0.0) / div;
  k.high = (m["regularMarketDayHigh"] | 0.0) / div;
  k.low = (m["regularMarketDayLow"] | 0.0) / div;
  double pc = r == 0 ? (m["previousClose"] | (m["chartPreviousClose"] | 0.0)) : (m["chartPreviousClose"] | 0.0);
  k.prev = pc / div;
  k.change = k.prev > 0 ? (k.price / k.prev - 1) * 100 : 0;
  time_t mt = m["regularMarketTime"] | 0;
  k.closed = timeValid() && mt > 0 && time(nullptr) - mt > 30 * 60;
  // wykres: pomiń brakujące punkty, zmniejsz do 56
  JsonArray cl = res["indicators"]["quote"][0]["close"];
  static float tmp[400];
  int n = 0;
  for (JsonVariant v : cl) {
    if (v.isNull()) continue;
    if (n < 400) tmp[n++] = v.as<float>() / div;
  }
  k.n = 0;
  if (n > 1) {
    int target = min(56, n);
    for (int i = 0; i < target; i++) k.s[k.n++] = tmp[(long)i * (n - 1) / (target - 1)];
    k.s[k.n - 1] = k.price;
  }
  if (r == 1 || r == 2) {  // zakres z wykresu
    k.high = k.low = k.s[0];
    for (int i = 1; i < k.n; i++) k.high = max(k.high, (double)k.s[i]), k.low = min(k.low, (double)k.s[i]);
  }
  return true;
}

static bool fetchStocks() {
  String list = cfg.stocks;
  list.replace(" ", "");
  list.toUpperCase();
  static StockData sd;
  sd = StockData();
  int start = 0, fails = 0;
  while (start < (int)list.length() && sd.n < MAX_TICK) {
    int comma = list.indexOf(',', start);
    if (comma < 0) comma = list.length();
    String sym = list.substring(start, comma);
    start = comma + 1;
    if (!sym.length()) continue;
    if (fetchStock(sym, sd.st[sd.n])) sd.n++;
    else fails++;
    vTaskDelay(pdMS_TO_TICKS(250));
  }
  if (!sd.n) {
    DATA_LOCK();
    setErr(stocks.err, sizeof(stocks.err));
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
    if (netPaused || apMode || WiFi.status() != WL_CONNECTED) continue;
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
    uint32_t sInt = cfg.stocksRefresh * 60000UL;
    if (pageEnabled(P_STOCKS) && (firstS || now - tS > sInt)) {
      bool ok = fetchStocks();
      tS = ok ? now : now - (sInt > 90000UL ? sInt - 90000UL : 0);
      firstS = false;
    }
    uint32_t cInt = cfg.cryptoRefresh * 60000UL;
    if (pageEnabled(P_CRYPTO) && (firstC || now - tC > cInt)) {
      bool ok = fetchCrypto();
      // przy błędzie ponów za minutę (przy limicie zapytań – za 2 min)
      uint32_t retry = lastHttp == 429 ? 120000UL : 60000UL;
      tC = ok ? now : now - (cInt > retry ? cInt - retry : 0);
      firstC = false;
    }
    uint32_t fInt = cfg.fxRefresh * 60000UL;
    if (pageEnabled(P_FX) && timeValid() && (firstF || now - tF > fInt)) {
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
