// Wi-Fi (2.4 + 5 GHz), portal konfiguracyjny, NTP i pobieranie danych w tle
#include "app.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <DNSServer.h>
#include <ESPmDNS.h>

WeatherData weather;
CryptoData crypto;
FxData fx;
PcData pc;
SemaphoreHandle_t dataMutex;

bool apMode = false;
bool svcApOn = false;
static uint32_t svcApStarted = 0;
String apSsid;
static DNSServer dns;
static volatile bool refreshReq = true;
static volatile bool refreshCrypto = false, refreshFx = false;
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
  if (hName && hVal && *hVal) http.addHeader(hName, hVal);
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
  time_t st = time(nullptr) - 45 * 86400;
  struct tm tmv;
  localtime_r(&st, &tmv);
  char ds[12];
  strftime(ds, sizeof(ds), "%Y-%m-%d", &tmv);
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
  // lista symboli
  int start = 0;
  while (start < (int)syms.length() && f.n < MAX_TICK) {
    int comma = syms.indexOf(',', start);
    if (comma < 0) comma = syms.length();
    String s = syms.substring(start, comma);
    start = comma + 1;
    if (s.length() == 3 && s != base) strlcpy(f.sym[f.n++], s.c_str(), 4);
  }
  JsonObject rates = d["rates"];
  int total = rates.size(), idx = 0, skip = max(0, total - 40);
  f.histN = 0;
  for (JsonPair p : rates) {
    if (idx++ < skip) continue;
    for (int i = 0; i < f.n; i++) f.hist[i][f.histN] = p.value()[f.sym[i]] | 0.0f;
    strlcpy(f.date, p.key().c_str(), sizeof(f.date));
    f.histN++;
  }
  if (f.histN < 1) return false;
  for (int i = 0; i < f.n; i++) {
    f.rate[i] = f.hist[i][f.histN - 1];
    f.prev[i] = f.histN > 1 ? f.hist[i][f.histN - 2] : f.rate[i];
  }
  f.valid = true;
  f.updated = time(nullptr);
  DATA_LOCK();
  fx = f;
  DATA_UNLOCK();
  needRedraw = true;
  return true;
}

static void netTask(void *) {
  uint32_t tW = 0, tA = 0, tC = 0, tF = 0;
  bool firstW = true, firstA = true, firstC = true, firstF = true;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(1000));
    if (apMode || WiFi.status() != WL_CONNECTED) continue;
    uint32_t now = millis();
    if (refreshReq) {
      refreshReq = false;
      firstW = firstA = firstC = firstF = true;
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
