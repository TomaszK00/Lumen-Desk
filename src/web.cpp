// Serwer WWW: panel konfiguracyjny, REST API, wgrywanie zdjęć, OTA, zrzut ekranu
#include "app.h"
#include <esp_heap_caps.h>
#include "webpage.h"
#include <WebServer.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <SD.h>
#include <Update.h>

static WebServer server(80);
static bool rebootAt = false;
static uint32_t rebootTime = 0;
bool calibRequested = false;
void photosChanged();

static void scheduleReboot() {
  rebootAt = true;
  rebootTime = millis() + 800;
}

static void sendJson(JsonDocument &d, int code = 200) {
  String s;
  serializeJson(d, s);
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", s);
}

static void ok() { server.send(200, "application/json", "{\"ok\":true}"); }

static void handleRoot() {
  server.sendHeader("Cache-Control", "no-store");
  if (apMode && !server.hasArg("full")) server.send_P(200, "text/html", SETUP_HTML);
  else server.send_P(200, "text/html", INDEX_HTML);
}

static void handleGetConfig() {
  JsonDocument d;
  configToJson(d, false);
  sendJson(d);
}

static void handlePostConfig() {
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain"))) {
    server.send(400, "text/plain", "bad json");
    return;
  }
  String oSsid = cfg.ssid, oPass = cfg.pass, oSsid2 = cfg.ssid2, oHost = cfg.hostname, oTz = cfg.tz;
  uint8_t oBand = cfg.band, oTheme = cfg.theme;
  bool oFlip = cfg.flip, oInv = cfg.invert, oF = cfg.fahrenheit;
  float oLat = cfg.lat, oLon = cfg.lon;
  String oCoins = cfg.coins, oVs = cfg.vs, oFxB = cfg.fxBase, oFxS = cfg.fxSymbols;
  String oSt = cfg.stocks;
  uint8_t oFd = cfg.fxDays;
  uint8_t oSr = cfg.stocksRange, oWx = cfg.wxSrc;
  bool oAq = cfg.aqOn;
  String oTd = cfg.tdKey;
  configFromJson(d.as<JsonVariantConst>());
  configSave();
  bool reboot = cfg.ssid != oSsid || cfg.pass != oPass || cfg.ssid2 != oSsid2 || cfg.hostname != oHost || cfg.band != oBand;
  if (cfg.theme != oTheme) {
    applyTheme(cfg.theme);
    themeChanged();
  }
  if (cfg.flip != oFlip || cfg.invert != oInv) displayApplyOrientation();
  if (cfg.tz != oTz) {
    setenv("TZ", cfg.tz.c_str(), 1);
    tzset();
  }
  if (cfg.lat != oLat || cfg.lon != oLon || cfg.fahrenheit != oF || cfg.coins != oCoins || cfg.vs != oVs ||
      cfg.fxBase != oFxB || cfg.fxSymbols != oFxS || cfg.stocks != oSt || cfg.stocksRange != oSr || cfg.fxDays != oFd ||
      cfg.wxSrc != oWx || cfg.aqOn != oAq || cfg.tdKey != oTd)
    netRequestRefresh();
  if (!pageEnabled(curPage)) nextPage(1);
  needRedraw = true;
  JsonDocument r;
  r["ok"] = true;
  r["reboot"] = reboot;
  sendJson(r);
  if (reboot) scheduleReboot();
}

static void handleBackup() {
  JsonDocument d;
  configToJson(d, true);
  d["_app"] = "Lumen Desk";
  d["_version"] = FW_VERSION;
  String s;
  serializeJsonPretty(d, s);
  server.sendHeader("Content-Disposition", "attachment; filename=\"lumen-desk-settings.json\"");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}

static void handleRestore() {
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain")) || d["_app"] != "Lumen Desk") {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"not a Lumen Desk backup\"}");
    return;
  }
  configFromJson(d.as<JsonVariantConst>());
  configSave();
  ok();
  scheduleReboot();
}

static void updJson(JsonObject o) {
  o["checked"] = upd.checked;
  o["avail"] = upd.avail;
  o["latest"] = upd.latest;
  o["code"] = upd.code;
  if (upd.avail) o["notes"] = upd.notes;
}

static void handleUpdCheck() {
  updateCheck();
  JsonDocument d;
  updJson(d.to<JsonObject>());
  d["current"] = FW_VERSION;
  String out;
  serializeJson(d, out);
  server.send(200, "application/json", out);
}

static void handleUpdInstall() {
  if (!upd.avail) {
    server.send(409, "text/plain", "no update");
    return;
  }
  server.send(200, "text/plain", "OK");
  updInstallReq = true;  // instalacja w głównej pętli (z postępem na ekranie)
}

static void handleStatus() {
  JsonDocument d;
  d["fw"] = FW_VERSION;
  d["usb"] = usbSessionActive();
  updJson(d["upd"].to<JsonObject>());
  char tb[32] = "--:--";
  if (timeValid()) {
    time_t n = time(nullptr);
    struct tm t;
    localtime_r(&n, &t);
    strftime(tb, sizeof(tb), "%Y-%m-%d %H:%M:%S", &t);
  }
  d["time"] = tb;
  d["ip"] = ipString();
  d["host"] = cfg.hostname;
  d["ssid"] = apMode ? apSsid : WiFi.SSID();
  d["rssi"] = WiFi.RSSI();
  d["ch"] = WiFi.channel();
  d["band"] = apMode ? "AP" : bandName();
  d["ap"] = apMode;
  d["svcAp"] = svcApOn;
  d["svcSsid"] = serviceApSsid();
  d["uptime"] = millis() / 1000;
  d["heap"] = ESP.getFreeHeap();
  d["heapMax"] = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  d["heapMin"] = ESP.getMinFreeHeap();
  { extern char netConnErr[]; d["netErr"] = netConnErr; }
  d["psram"] = ESP.getFreePsram();
  d["fsUsed"] = LittleFS.usedBytes();
  d["fsTotal"] = LittleFS.totalBytes();
  d["sd"] = sdOk;
  d["page"] = curPage;
  {
    JsonObject wx = d["wx"].to<JsonObject>();
    wx["ok"] = weather.valid;
    wx["src"] = weather.valid ? (weather.src ? "Open-Meteo" : "MET Norway") : "";
    wx["err"] = weather.err;
    wx["age"] = weather.updated ? (long)(time(nullptr) - weather.updated) : -1;
  }
  d["chipT"] = temperatureRead();
  sendJson(d);
}

static void handleScan() {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) {
    uint32_t t0 = millis();
    while (WiFi.scanComplete() == WIFI_SCAN_RUNNING && millis() - t0 < 10000) delay(50);
  }
  n = WiFi.scanNetworks(false, false);
  JsonDocument d;
  JsonArray a = d.to<JsonArray>();
  for (int i = 0; i < n && i < 40; i++) {
    String s = WiFi.SSID(i);
    if (!s.length()) continue;
    bool dup = false;
    for (JsonObject o : a)
      if (s == o["ssid"].as<const char *>()) dup = true;
    if (dup) continue;
    JsonObject o = a.add<JsonObject>();
    o["ssid"] = s;
    o["rssi"] = WiFi.RSSI(i);
    o["ch"] = WiFi.channel(i);
    o["band"] = WiFi.channel(i) > 14 ? "5 GHz" : "2.4 GHz";
    o["open"] = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
  }
  WiFi.scanDelete();
  sendJson(d);
}

static void handlePage() {
  String g = server.arg("go");
  if (g == "next") nextPage(1);
  else if (g == "prev") nextPage(-1);
  else if (g.length()) gotoPage(g.toInt());
  ok();
}

static uint16_t hexTo565(const String &h, uint16_t def) {
  if (h.length() < 6) return def;
  long v = strtol(h.c_str() + (h[0] == '#' ? 1 : 0), nullptr, 16);
  return C565((v >> 16) & 255, (v >> 8) & 255, v & 255);
}

static void handleNotify() {
  String title = server.arg("title"), text = server.arg("text");
  if (server.hasArg("plain") && server.arg("plain").startsWith("{")) {
    JsonDocument d;
    if (!deserializeJson(d, server.arg("plain"))) {
      title = d["title"] | title;
      text = d["text"] | text;
    }
  }
  if (!title.length() && !text.length()) {
    server.send(400, "text/plain", "title/text required");
    return;
  }
  uint16_t col = hexTo565(server.arg("color"), T.accent);
  int sec = server.hasArg("sec") ? server.arg("sec").toInt() : 15;
  bool snd = !server.hasArg("beep") || server.arg("beep") != "0";
  showNotification(title, text, col, constrain(sec, 2, 3600), snd);
  ok();
}

static void handlePc() {
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain"))) {
    server.send(400, "text/plain", "bad json");
    return;
  }
  DATA_LOCK();
  pc.cpu = d["cpu"] | 0.0f;
  pc.ram = d["ram"] | 0.0f;
  pc.gpu = d["gpu"] | -1.0f;
  pc.disk = d["disk"] | -1.0f;
  pc.cpuT = d["cpuT"] | -1.0f;
  pc.gpuT = d["gpuT"] | -1.0f;
  pc.up = d["up"] | 0.0f;
  pc.down = d["down"] | 0.0f;
  pc.ramUsedGb = d["ramUsed"] | 0.0f;
  pc.ramTotalGb = d["ramTotal"] | 0.0f;
  strlcpy(pc.name, d["name"] | "PC", sizeof(pc.name));
  if (pc.histN < 64) pc.hist[pc.histN++] = pc.cpu;
  else {
    memmove(pc.hist, pc.hist + 1, sizeof(float) * 63);
    pc.hist[63] = pc.cpu;
  }
  pc.lastMs = millis();
  pc.ever = true;
  DATA_UNLOCK();
  pcDataUpdated();
  ok();
}

// ---------- Zrzut ekranu (BMP 24-bit) ----------
static void handleShot() {
  uint16_t *fb = gfx->getFramebuffer();
  if (!fb) {
    server.send(500, "text/plain", "no fb");
    return;
  }
  const int W = SCREEN_W, H = SCREEN_H, rowB = W * 3;
  uint32_t size = 54 + rowB * H;
  uint8_t hdr[54] = {'B', 'M'};
  auto w32 = [&](int o, uint32_t v) {
    hdr[o] = v;
    hdr[o + 1] = v >> 8;
    hdr[o + 2] = v >> 16;
    hdr[o + 3] = v >> 24;
  };
  w32(2, size);
  w32(10, 54);
  w32(14, 40);
  w32(18, W);
  w32(22, H);
  hdr[26] = 1;
  hdr[28] = 24;
  w32(34, rowB * H);
  server.setContentLength(size);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "image/bmp", "");
  server.sendContent((const char *)hdr, 54);
  static uint8_t row[SCREEN_W * 3 * 4];
  for (int y = H - 1; y >= 0;) {
    int lines = 0;
    for (; lines < 4 && y >= 0; lines++, y--) {
      uint8_t *r = row + lines * rowB;
      uint16_t *src = fb + y * W;
      for (int x = 0; x < W; x++) {
        uint16_t c = src[x];
        r[x * 3] = (c & 31) << 3;
        r[x * 3 + 1] = ((c >> 5) & 63) << 2;
        r[x * 3 + 2] = (c >> 11) << 3;
      }
    }
    server.sendContent((const char *)row, lines * rowB);
  }
}

// ---------- Zdjęcia ----------
static void listDir(fs::FS &fs, const char *src, JsonArray a) {
  File d = fs.open("/photos");
  if (!d || !d.isDirectory()) return;
  File f;
  while ((f = d.openNextFile())) {
    String n = f.name();
    if (!f.isDirectory() && (n.endsWith(".jpg") || n.endsWith(".jpeg") || n.endsWith(".JPG"))) {
      JsonObject o = a.add<JsonObject>();
      o["n"] = n;
      o["p"] = String(src) + ":/photos/" + n;
      o["src"] = src;
      o["size"] = f.size();
    }
    f.close();
  }
}

static void handlePhotos() {
  JsonDocument d;
  d["fsUsed"] = LittleFS.usedBytes();
  d["fsTotal"] = LittleFS.totalBytes();
  JsonArray a = d["files"].to<JsonArray>();
  listDir(LittleFS, "fs", a);
  if (sdOk) listDir(SD, "sd", a);
  sendJson(d);
}

static fs::FS *fsFor(const String &p, String &path) {
  if (p.startsWith("sd:")) {
    path = p.substring(3);
    return sdOk ? (fs::FS *)&SD : nullptr;
  }
  path = p.startsWith("fs:") ? p.substring(3) : p;
  return &LittleFS;
}

static void handlePhotoGet() {
  String path;
  fs::FS *fs = fsFor(server.arg("p"), path);
  if (!fs || !path.startsWith("/photos/") || path.indexOf("..") >= 0) {
    server.send(404);
    return;
  }
  File f = fs->open(path, "r");
  if (!f) {
    server.send(404);
    return;
  }
  server.sendHeader("Cache-Control", "max-age=3600");
  server.streamFile(f, "image/jpeg");
  f.close();
}

static void handlePhotoDel() {
  String path;
  fs::FS *fs = fsFor(server.arg("p"), path);
  if (!fs || !path.startsWith("/photos/") || path.indexOf("..") >= 0) {
    server.send(404);
    return;
  }
  fs->remove(path);
  photosChanged();
  ok();
}

static File upFile;
static void handlePhotoUpload() {
  HTTPUpload &up = server.upload();
  bool toSd = server.arg("dest") == "sd" && sdOk;
  fs::FS &fs = toSd ? (fs::FS &)SD : (fs::FS &)LittleFS;
  if (up.status == UPLOAD_FILE_START) {
    if (!fs.exists("/photos")) fs.mkdir("/photos");
    String base = up.filename;
    base.replace("/", "_");
    if (!base.endsWith(".jpg")) base += ".jpg";
    String path = "/photos/" + base;
    for (int i = 1; fs.exists(path) && i < 999; i++) path = "/photos/" + base.substring(0, base.length() - 4) + "_" + i + ".jpg";
    upFile = fs.open(path, "w");
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (upFile) upFile.write(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED) {
    if (upFile) upFile.close();
    photosChanged();
  }
}

// ---------- OTA ----------
static uint8_t otaSrc = UPD_SRC_WEB;
static uint32_t otaTotal = 0;
static bool otaFailed = false;

static void otaError(const char *pl, const char *en) {
  Update.printError(Serial);
  if (!otaFailed) drawUpdateScreen(otaSrc, UPD_ST_ERROR, 0, 0, 0, tr(pl, en));
  otaFailed = true;
}

static void handleOtaUpload() {
  HTTPUpload &up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    Serial.printf("[ota] start %s\n", up.filename.c_str());
    otaSrc = server.client().remoteIP() == IPAddress(127, 0, 0, 1) ? UPD_SRC_USB : UPD_SRC_WEB;
    longOps++;  // odbiór pliku trwa dłużej niż zwykłe zapytanie  // przez USB = tunel do 127.0.0.1
    otaTotal = server.clientContentLength();
    otaFailed = false;
    soundStop();
    setBacklight(max<int>(cfg.brightness, 120));
    drawUpdateScreen(otaSrc, UPD_ST_DOWNLOAD, 0, 0, otaTotal, nullptr);
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) otaError("Za mało miejsca na plik", "Not enough space");
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (otaFailed) return;
    if (Update.write(up.buf, up.currentSize) != up.currentSize) return otaError("Błąd zapisu – zły plik?", "Write error – wrong file?");
    static uint32_t last = 0;
    if (millis() - last > 250) {
      last = millis();
      int pct = otaTotal ? (int)((uint64_t)up.totalSize * 100 / otaTotal) : 0;
      drawUpdateScreen(otaSrc, UPD_ST_DOWNLOAD, min(pct, 99), up.totalSize, otaTotal, nullptr);
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (otaFailed) return;
    drawUpdateScreen(otaSrc, UPD_ST_WRITE, 100, up.totalSize, up.totalSize, nullptr);
    if (Update.end(true)) {
      Serial.printf("[ota] OK %u B\n", up.totalSize);
      drawUpdateScreen(otaSrc, UPD_ST_DONE, 100, up.totalSize, up.totalSize, nullptr);
    } else otaError("Plik nie jest poprawnym firmware", "Not a valid firmware file");
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    otaError("Przerwano wysyłanie", "Upload interrupted");
  }
}

static void handleOtaDone() {
  if (longOps > 0) longOps--;
  loopBeat = millis();
  bool okk = !Update.hasError() && !otaFailed;
  server.send(okk ? 200 : 500, "text/plain", okk ? "OK" : (otaFailed && !Update.hasError() ? "failed" : Update.errorString()));
  if (okk) scheduleReboot();
  else {
    delay(3500);  // komunikat o błędzie zostaje chwilę na ekranie
    needRedraw = true;
  }
}

void webBegin() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/config", HTTP_POST, handlePostConfig);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/backup", HTTP_GET, handleBackup);
  server.on("/api/update/check", HTTP_GET, handleUpdCheck);
  server.on("/api/update/install", HTTP_POST, handleUpdInstall);
  server.on("/api/restore", HTTP_POST, handleRestore);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/page", handlePage);
  server.on("/api/notify", handleNotify);
  server.on("/api/pc", HTTP_POST, handlePc);
  server.on("/api/screenshot.bmp", HTTP_GET, handleShot);
  server.on("/api/photos", HTTP_GET, handlePhotos);
  server.on("/photo", HTTP_GET, handlePhotoGet);
  server.on("/api/photo", HTTP_DELETE, handlePhotoDel);
  server.on("/api/photo", HTTP_POST, ok, handlePhotoUpload);
  server.on("/update", HTTP_POST, handleOtaDone, handleOtaUpload);
  server.on("/api/beep", [] {
    playMelody(MEL_NOTIFY, MEL_NOTIFY_N);
    ok();
  });
  server.on("/api/refresh", [] {
    String what = server.arg("what");
    if (what == "crypto") netRefreshCrypto();
    else if (what == "fx") netRefreshFx();
    else if (what == "stocks") netRefreshStocks();
    else netRequestRefresh();
    ok();
  });
  server.on("/api/reboot", [] {
    ok();
    scheduleReboot();
  });
  server.on("/api/reset", [] {
    LittleFS.remove("/config.json");
    ok();
    scheduleReboot();
  });
  server.on("/api/hotspot", [] {
    bool on = server.arg("on") != "0";
    ok();
    serviceApSet(on);
  });
  server.on("/api/calibrate", [] {
    calibRequested = true;
    ok();
  });
  server.on("/api/alarm/stop", [] {
    stopAlarm();
    ok();
  });
  server.onNotFound([] {
    if (apMode) {
      server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/", true);
      server.send(302, "text/plain", "");
    } else server.send(404, "text/plain", "404");
  });
  server.begin();
}

void webLoop() {
  server.handleClient();
  if (rebootAt && (int32_t)(millis() - rebootTime) > 0) {
    soundStop();
    Serial.flush();
    delay(100);
    ESP.restart();
  }
}
