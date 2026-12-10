#include "app.h"
#include <LittleFS.h>

Config cfg;

void configToJson(JsonDocument &d, bool withSecrets) {
  d["ssid"] = cfg.ssid;
  d["ssid2"] = cfg.ssid2;
  if (withSecrets) {
    d["pass"] = cfg.pass;
    d["pass2"] = cfg.pass2;
  } else {
    d["pass"] = cfg.pass.length() ? "********" : "";
    d["pass2"] = cfg.pass2.length() ? "********" : "";
  }
  d["hostname"] = cfg.hostname;
  d["band"] = cfg.band;
  d["svcAlways"] = cfg.svcAlways;
  if (withSecrets) d["svcPass"] = cfg.svcPass;
  else d["svcPass"] = cfg.svcPass.length() ? "********" : "";
  d["city"] = cfg.city;
  d["lat"] = cfg.lat;
  d["lon"] = cfg.lon;
  d["tzName"] = cfg.tzName;
  d["tz"] = cfg.tz;
  d["h24"] = cfg.h24;
  d["showSeconds"] = cfg.showSeconds;
  d["fahrenheit"] = cfg.fahrenheit;
  d["lang"] = cfg.lang;
  d["brightness"] = cfg.brightness;
  d["flip"] = cfg.flip;
  d["invert"] = cfg.invert;
  d["theme"] = cfg.theme;
  d["anim"] = cfg.anim;
  d["nightOn"] = cfg.nightOn;
  d["nightStart"] = cfg.nightStart;
  d["nightEnd"] = cfg.nightEnd;
  d["nightBrightness"] = cfg.nightBrightness;
  d["pages"] = cfg.pages;
  d["autoRotate"] = cfg.autoRotate;
  d["pageInterval"] = cfg.pageInterval;
  d["coins"] = cfg.coins;
  d["vs"] = cfg.vs;
  d["fxBase"] = cfg.fxBase;
  d["fxSymbols"] = cfg.fxSymbols;
  d["stocks"] = cfg.stocks;
  d["stocksRefresh"] = cfg.stocksRefresh;
  d["stocksRange"] = cfg.stocksRange;
  d["clockInfo"] = cfg.clockInfo;
  d["groupOn"] = cfg.groupOn;
  d["groupSec"] = cfg.groupSec;
  d["groupMask"] = cfg.groupMask;
  d["cryptoRefresh"] = cfg.cryptoRefresh;
  d["fxRefresh"] = cfg.fxRefresh;
  d["fxDays"] = cfg.fxDays;
  d["cryptoChart"] = cfg.cryptoChart;
  d["cgKey"] = cfg.cgKey;
  d["wxSrc"] = cfg.wxSrc;
  d["aqOn"] = cfg.aqOn;
  d["tdKey"] = cfg.tdKey;
  d["stockNames"] = cfg.stockNames;
  d["tickerMode"] = cfg.tickerMode;
  d["cryptoPer"] = cfg.cryptoPer;
  d["stocksPer"] = cfg.stocksPer;
  d["fxPer"] = cfg.fxPer;
  d["tickerSec"] = cfg.tickerSec;
  d["cdLabel"] = cfg.cdLabel;
  d["cdDate"] = cfg.cdDate;
  d["photoInterval"] = cfg.photoInterval;
  d["photoClock"] = cfg.photoClock;
  d["volume"] = cfg.volume;
  d["chime"] = cfg.chime;
  d["touchBeep"] = cfg.touchBeep;
  d["soundMode"] = cfg.soundMode;
  d["clockFace"] = cfg.clockFace;
  d["clockCard"] = cfg.clockCard;
  d["clockCardSec"] = cfg.clockCardSec;
  JsonArray lc = d["locs"].to<JsonArray>();
  for (int i = 0; i < cfg.locCount; i++) {
    JsonObject o = lc.add<JsonObject>();
    o["n"] = cfg.locs[i].n, o["a"] = cfg.locs[i].a, o["o"] = cfg.locs[i].o;
  }
  d["updCheck"] = cfg.updCheck;
  JsonArray al = d["alarms"].to<JsonArray>();
  for (int i = 0; i < cfg.alarmCount; i++) {
    JsonObject a = al.add<JsonObject>();
    const AlarmCfg &x = cfg.alarms[i];
    a["on"] = x.on, a["t"] = x.t, a["m"] = x.mode, a["d"] = x.days, a["dt"] = x.date, a["l"] = x.label;
  }
  d["ledMode"] = cfg.ledMode;
  d["ledBright"] = cfg.ledBright;
  d["pomoWork"] = cfg.pomoWork;
  d["pomoBreak"] = cfg.pomoBreak;
  d["tcal"] = cfg.tcal;
  d["tswap"] = cfg.tswap;
  d["tax"] = cfg.tax;
  d["tbx"] = cfg.tbx;
  d["tay"] = cfg.tay;
  d["tby"] = cfg.tby;
}

template <typename TT>
static void get(JsonVariantConst d, const char *k, TT &v) {
  if (!d[k].isNull()) v = d[k].as<TT>();
}

void configFromJson(JsonVariantConst d) {
  get(d, "ssid", cfg.ssid);
  get(d, "ssid2", cfg.ssid2);
  // hasło "********" oznacza: bez zmian
  if (!d["pass"].isNull() && String(d["pass"].as<const char *>()) != "********") cfg.pass = d["pass"].as<String>();
  if (!d["pass2"].isNull() && String(d["pass2"].as<const char *>()) != "********") cfg.pass2 = d["pass2"].as<String>();
  get(d, "hostname", cfg.hostname);
  get(d, "band", cfg.band);
  get(d, "svcAlways", cfg.svcAlways);
  if (!d["svcPass"].isNull() && String(d["svcPass"].as<const char *>()) != "********") cfg.svcPass = d["svcPass"].as<String>();
  if (cfg.svcPass.length() && cfg.svcPass.length() < 8) cfg.svcPass = "";  // WPA2 wymaga min. 8 znaków
  get(d, "city", cfg.city);
  get(d, "lat", cfg.lat);
  get(d, "lon", cfg.lon);
  get(d, "tzName", cfg.tzName);
  get(d, "tz", cfg.tz);
  get(d, "h24", cfg.h24);
  get(d, "showSeconds", cfg.showSeconds);
  get(d, "fahrenheit", cfg.fahrenheit);
  get(d, "lang", cfg.lang);
  get(d, "brightness", cfg.brightness);
  get(d, "flip", cfg.flip);
  get(d, "invert", cfg.invert);
  get(d, "theme", cfg.theme);
  get(d, "anim", cfg.anim);
  get(d, "nightOn", cfg.nightOn);
  get(d, "nightStart", cfg.nightStart);
  get(d, "nightEnd", cfg.nightEnd);
  get(d, "nightBrightness", cfg.nightBrightness);
  get(d, "pages", cfg.pages);
  get(d, "autoRotate", cfg.autoRotate);
  get(d, "pageInterval", cfg.pageInterval);
  get(d, "coins", cfg.coins);
  get(d, "vs", cfg.vs);
  get(d, "fxBase", cfg.fxBase);
  get(d, "fxSymbols", cfg.fxSymbols);
  get(d, "stocks", cfg.stocks);
  get(d, "stocksRefresh", cfg.stocksRefresh);
  get(d, "stocksRange", cfg.stocksRange);
  get(d, "clockInfo", cfg.clockInfo);
  get(d, "groupOn", cfg.groupOn);
  get(d, "groupSec", cfg.groupSec);
  if (cfg.groupSec > 3600) cfg.groupSec = 3600;
  get(d, "groupMask", cfg.groupMask);
  cfg.stocksRefresh = constrain(cfg.stocksRefresh, 1, 120);
  if (cfg.stocksRange > 2) cfg.stocksRange = 0;
  get(d, "cryptoRefresh", cfg.cryptoRefresh);
  get(d, "fxRefresh", cfg.fxRefresh);
  get(d, "fxDays", cfg.fxDays);
  if (cfg.fxDays != 7 && cfg.fxDays != 90) cfg.fxDays = 30;
  get(d, "cryptoChart", cfg.cryptoChart);
  get(d, "cgKey", cfg.cgKey);
  get(d, "wxSrc", cfg.wxSrc);
  if (cfg.wxSrc > 1) cfg.wxSrc = 0;
  get(d, "aqOn", cfg.aqOn);
  get(d, "tdKey", cfg.tdKey);
  cfg.tdKey.trim();
  get(d, "stockNames", cfg.stockNames);
  // symbole indeksów z Yahoo (wersje < 2.12) -> ETF-y dostępne w Twelve Data
  if (cfg.stocks.indexOf('^') >= 0) {
    cfg.stocks.replace("^GSPC", "SPY");
    cfg.stocks.replace("^IXIC", "QQQ");
    cfg.stocks.replace("^NDX", "QQQ");
    cfg.stocks.replace("^DJI", "DIA");
    cfg.stocks.replace("^RUT", "IWM");
  }
  get(d, "tickerMode", cfg.tickerMode);
  if (d["cryptoPer"].isNull() && !d["tickerMode"].isNull())  // ustawienia sprzed 2.3 – jeden wspólny tryb
    cfg.cryptoPer = cfg.stocksPer = cfg.fxPer = cfg.tickerMode == 1 ? 1 : 4;
  get(d, "cryptoPer", cfg.cryptoPer);
  get(d, "stocksPer", cfg.stocksPer);
  get(d, "fxPer", cfg.fxPer);
  cfg.cryptoPer = constrain(cfg.cryptoPer, 1, 4);
  cfg.stocksPer = constrain(cfg.stocksPer, 1, 4);
  cfg.fxPer = constrain(cfg.fxPer, 1, 4);
  get(d, "tickerSec", cfg.tickerSec);
  cfg.cryptoRefresh = constrain(cfg.cryptoRefresh, 1, 120);
  cfg.fxRefresh = constrain(cfg.fxRefresh, 15, 1440);
  cfg.tickerSec = constrain(cfg.tickerSec, 2, 120);
  cfg.cgKey.trim();
  get(d, "cdLabel", cfg.cdLabel);
  get(d, "cdDate", cfg.cdDate);
  get(d, "photoInterval", cfg.photoInterval);
  get(d, "photoClock", cfg.photoClock);
  get(d, "volume", cfg.volume);
  get(d, "chime", cfg.chime);
  get(d, "touchBeep", cfg.touchBeep);
  get(d, "soundMode", cfg.soundMode);
  if (cfg.soundMode > 1) cfg.soundMode = 0;
  get(d, "clockFace", cfg.clockFace);
  get(d, "clockCard", cfg.clockCard);
  cfg.clockCard &= 15;
  if (!cfg.clockCard) cfg.clockCard = 1;
  get(d, "clockCardSec", cfg.clockCardSec);
  cfg.clockCardSec = constrain(cfg.clockCardSec, 1, 120);
  if (d["locs"].is<JsonArrayConst>()) {
    cfg.locCount = 0;
    for (JsonObjectConst o : d["locs"].as<JsonArrayConst>()) {
      if (cfg.locCount >= MAX_LOCS) break;
      LocCfg &l = cfg.locs[cfg.locCount];
      l.n = o["n"] | "";
      if (l.n.length() > 32) l.n = l.n.substring(0, 32);
      l.a = o["a"] | 0.0f, l.o = o["o"] | 0.0f;
      if (!l.n.length() || fabsf(l.a) > 90 || fabsf(l.o) > 180) continue;
      cfg.locCount++;
    }
  }
  get(d, "updCheck", cfg.updCheck);
  if (cfg.clockFace > 1) cfg.clockFace = 0;
  if (d["alarms"].is<JsonArrayConst>()) {
    JsonArrayConst al = d["alarms"].as<JsonArrayConst>();
    cfg.alarmCount = 0;
    for (JsonObjectConst a : al) {
      if (cfg.alarmCount >= MAX_ALARMS) break;
      AlarmCfg &x = cfg.alarms[cfg.alarmCount++];
      x = AlarmCfg();
      x.on = a["on"] | true;
      x.t = (a["t"] | 420) % 1440;
      x.mode = a["m"] | 0;
      if (x.mode > AM_ONCE) x.mode = AM_DAILY;
      x.days = (a["d"] | 0x1F) & 0x7F;
      if (!x.days) x.days = 0x1F;
      x.date = a["dt"] | 0;
      x.label = a["l"] | "";
      if (x.label.length() > 24) x.label = x.label.substring(0, 24);
    }
  } else if (!d["alarmTime"].isNull() && cfg.alarmCount == 0) {  // budzik z wersji < 2.9
    AlarmCfg &x = cfg.alarms[0];
    x = AlarmCfg();
    x.on = d["alarmOn"] | false;
    x.t = d["alarmTime"] | 420;
    x.days = (d["alarmDays"] | 0x1F) & 0x7F;
    x.mode = x.days == 0x7F ? AM_DAILY : AM_DAYS;
    if (!x.days) x.days = 0x1F;
    cfg.alarmCount = 1;
  }
  get(d, "ledMode", cfg.ledMode);
  get(d, "ledBright", cfg.ledBright);
  get(d, "pomoWork", cfg.pomoWork);
  get(d, "pomoBreak", cfg.pomoBreak);
  get(d, "tcal", cfg.tcal);
  get(d, "tswap", cfg.tswap);
  get(d, "tax", cfg.tax);
  get(d, "tbx", cfg.tbx);
  get(d, "tay", cfg.tay);
  get(d, "tby", cfg.tby);
  if (cfg.pageInterval < 3) cfg.pageInterval = 3;
  if (cfg.photoInterval < 2) cfg.photoInterval = 2;
  if (cfg.pomoWork < 1) cfg.pomoWork = 25;
  if (cfg.pomoBreak < 1) cfg.pomoBreak = 5;
  if (cfg.pages == 0) cfg.pages = 1;
  cfg.hostname.trim();
  if (cfg.hostname == "smalltv") cfg.hostname = "lumendesk";  // nazwa z wersji 1.x
  if (!cfg.hostname.length()) cfg.hostname = "lumendesk";
}

void configLoad() {
  File f = LittleFS.open("/config.json", "r");
  if (!f) {
    Serial.println("[cfg] brak config.json - ustawienia domyślne");
    return;
  }
  JsonDocument d;
  DeserializationError e = deserializeJson(d, f);
  f.close();
  if (e) {
    Serial.printf("[cfg] błąd JSON: %s\n", e.c_str());
    return;
  }
  configFromJson(d.as<JsonVariantConst>());
  if (d["clockFace"].isNull() && (cfg.pages & (1u << P_ALARMS)) && !(cfg.pages & (1u << P_CLOCK))) {
    cfg.clockFace = 1;  // ktoś używał tylko zegara analogowego (wersje < 2.9)
    cfg.pages |= 1u << P_CLOCK;
  }
  Serial.println("[cfg] wczytano");
}

void configSave() {
  JsonDocument d;
  configToJson(d, true);
  File f = LittleFS.open("/config.json.tmp", "w");
  if (!f) return;
  serializeJson(d, f);
  f.close();
  LittleFS.remove("/config.json");
  LittleFS.rename("/config.json.tmp", "/config.json");
  Serial.println("[cfg] zapisano");
}

// ---------------- Tłumaczenia ----------------
const char *tr(const char *pl, const char *en) { return cfg.lang == 1 ? en : pl; }

static const char *DAYS_PL[] = {"niedziela", "poniedziałek", "wtorek", "środa", "czwartek", "piątek", "sobota"};
static const char *DAYS_EN[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char *DSH_PL[] = {"Nd", "Pn", "Wt", "Śr", "Cz", "Pt", "So"};
static const char *DSH_EN[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
static const char *MON_PL[] = {"stycznia", "lutego", "marca", "kwietnia", "maja", "czerwca",
                               "lipca", "sierpnia", "września", "października", "listopada", "grudnia"};
static const char *MON_EN[] = {"January", "February", "March", "April", "May", "June",
                               "July", "August", "September", "October", "November", "December"};

const char *dayName(int w) { return cfg.lang == 1 ? DAYS_EN[w % 7] : DAYS_PL[w % 7]; }
const char *dayShort(int w) { return cfg.lang == 1 ? DSH_EN[w % 7] : DSH_PL[w % 7]; }
const char *monthGen(int m) { return cfg.lang == 1 ? MON_EN[m % 12] : MON_PL[m % 12]; }

const char *weatherDesc(int c) {
  bool en = cfg.lang == 1;
  if (c == 0) return en ? "Clear sky" : "Bezchmurnie";
  if (c == 1) return en ? "Mainly clear" : "Przeważnie pogodnie";
  if (c == 2) return en ? "Partly cloudy" : "Częściowe zachmurzenie";
  if (c == 3) return en ? "Overcast" : "Pochmurno";
  if (c == 45 || c == 48) return en ? "Fog" : "Mgła";
  if (c >= 51 && c <= 55) return en ? "Drizzle" : "Mżawka";
  if (c == 56 || c == 57) return en ? "Freezing drizzle" : "Marznąca mżawka";
  if (c == 61) return en ? "Light rain" : "Słaby deszcz";
  if (c == 63) return en ? "Rain" : "Deszcz";
  if (c == 65) return en ? "Heavy rain" : "Ulewa";
  if (c == 66 || c == 67) return en ? "Freezing rain" : "Marznący deszcz";
  if (c == 71) return en ? "Light snow" : "Słaby śnieg";
  if (c == 73) return en ? "Snow" : "Śnieg";
  if (c == 75) return en ? "Heavy snow" : "Intensywny śnieg";
  if (c == 77) return en ? "Snow grains" : "Ziarna śniegu";
  if (c >= 80 && c <= 82) return en ? "Rain showers" : "Przelotny deszcz";
  if (c == 85 || c == 86) return en ? "Snow showers" : "Przelotny śnieg";
  if (c == 95) return en ? "Thunderstorm" : "Burza";
  if (c >= 96) return en ? "Storm with hail" : "Burza z gradem";
  return "?";
}
