#include "ui2.h"
#include <WiFi.h>

Th TH;
static uint16_t *bgBuf = nullptr;

namespace UI {
using namespace G;

static const uint32_t ACC[][2] = {
    {0x38BDF8, 0xA78BFA},  // 0 niebo / fiolet
    {0xFB923C, 0xF472B6},  // 1 pomarańcz / róż
    {0x34D399, 0x22D3EE},  // 2 mięta / turkus
    {0xA78BFA, 0xF472B6},  // 3 fiolet / róż
    {0xF87171, 0xFBBF24},  // 4 czerwień / złoto
    {0xFBBF24, 0xFB923C},  // 5 bursztyn
};

void theme(uint8_t i) {
  if (i >= sizeof(ACC) / sizeof(ACC[0])) i = 0;
  TH.bg0 = hex(0x070B14);
  TH.bg1 = hex(0x0E1526);
  TH.card0 = hex(0x18213A);
  TH.card1 = hex(0x121A2C);
  TH.stroke = hex(0xFFFFFF);
  TH.text = hex(0xF2F5FA);
  TH.text2 = hex(0x9AA6BA);
  TH.text3 = hex(0x5E6A80);
  TH.accent = hex(ACC[i][0]);
  TH.accent2 = hex(ACC[i][1]);
  TH.good = hex(0x34D399);
  TH.bad = hex(0xFB7185);
  TH.warn = hex(0xFBBF24);
  TH.blue = hex(0x60A5FA);
  if (i == 5) {  // ciepły, retro
    TH.bg0 = hex(0x0F0A05);
    TH.bg1 = hex(0x1A1209);
    TH.card0 = hex(0x2A1E10);
    TH.card1 = hex(0x20170C);
  }
  bgBuild();
}

void bgBuild() {
  if (!bgBuf) bgBuf = (uint16_t *)ps_malloc(320 * 240 * 2);
  if (!bgBuf) return;
  uint16_t *save = G::fb;
  bind(bgBuf);
  vgrad(0, 0, 320, 240, TH.bg0, TH.bg1);
  glow(300, -30, 230, TH.accent, 34);
  glow(-20, 270, 210, TH.accent2, 22);
  bind(save);
}

void bg() {
  if (bgBuf) memcpy(G::fb, bgBuf, 320 * 240 * 2);
  else vgrad(0, 0, 320, 240, TH.bg0, TH.bg1);
}

void card(int x, int y, int w, int h, int r) {
  rrectV(x, y, w, h, r, TH.card0, TH.card1, 225);
  rrectStroke(x, y, w, h, r, TH.stroke, 20);
  rect(x + r, y, w - 2 * r, 1, TH.stroke, 34);  // jaśniejsza górna krawędź
}

void cardFlat(int x, int y, int w, int h, int r, uint16_t c, uint8_t a) { rrect(x, y, w, h, r, c, a); }

void status(const char *icon, const char *title, const char *sub) {
  int x = 14;
  if (icon) x = text(I16, icon, 13, 22, TH.accent) + 6;
  x = text(F13B, title, x, 20, TH.text2);
  if (sub && *sub) text(F13, sub, x + 8, 20, TH.text3);
  int rx = 306;
  if (timeValid()) {
    time_t n = time(nullptr);
    struct tm t;
    localtime_r(&n, &t);
    char b[8];
    snprintf(b, sizeof(b), "%02d:%02d", cfg.h24 ? t.tm_hour : (t.tm_hour % 12 ? t.tm_hour % 12 : 12), t.tm_min);
    rx = text(F13B, b, rx, 20, TH.text, AL_R) - textW(F13B, b) - 8;
  }
  bool on = WiFi.status() == WL_CONNECTED;
  int wx = text(I16, IC_WIFI, rx, 22, on ? TH.text3 : TH.bad, AL_R);
  if (svcApOn) text(I16, IC_RADIO, rx - textW(I16, IC_WIFI) - 6, 22, TH.accent, AL_R);  // hotspot włączony
  (void)wx;
}

void pill(int x, int y, int w, int h, uint16_t c, uint8_t a) { rrect(x, y, w, h, h / 2, c, a); }

int changePill(float ch, int rx, int y, const char *suffix) {
  char b[24];
  snprintf(b, sizeof(b), "%+.2f%%", ch);
  uint16_t c = ch >= 0 ? TH.good : TH.bad;
  int w = textW(F13B, b) + 30 + (suffix ? textW(F11, suffix) + 6 : 0);
  pill(rx - w, y, w, 24, c, 40);
  int x = text(I16, ch >= 0 ? IC_TRENDUP : IC_TRENDDOWN, rx - w + 8, y + 18, c);
  x = text(F13B, b, x + 4, y + 17, c);
  if (suffix) text(F11, suffix, x + 6, y + 17, TH.text2);
  return w;
}

void dots(int n, int cur, int y, uint16_t c) {
  if (n < 2) return;
  if (!c) c = TH.accent;
  int tot = (n - 1) * 9 + 12, x = 160 - tot / 2;
  for (int i = 0; i < n; i++) {
    if (i == cur) {
      rrect(x, y - 2, 14, 4, 2, c);
      x += 21;
    } else {
      circle(x + 2, y, 2, TH.text3, 170);
      x += 9;
    }
  }
}

void progress(int x, int y, int w, int h, float v, uint16_t c) {
  rrect(x, y, w, h, h / 2, TH.stroke, 22);
  v = constrain(v, 0.f, 1.f);
  int fw = max(h, (int)(w * v));
  if (v > 0) rrect(x, y, fw, h, h / 2, c);
}

uint16_t tempCol(float t) {
  struct S {
    float t;
    uint32_t c;
  } st[] = {{-15, 0x818CF8}, {0, 0x60A5FA}, {10, 0x22D3EE}, {18, 0x34D399}, {25, 0xFBBF24}, {32, 0xFB923C}, {40, 0xF43F5E}};
  if (t <= st[0].t) return hex(st[0].c);
  for (int i = 1; i < 7; i++)
    if (t <= st[i].t) return mix(hex(st[i - 1].c), hex(st[i].c), (uint8_t)((t - st[i - 1].t) / (st[i].t - st[i - 1].t) * 255));
  return hex(st[6].c);
}

uint16_t loadCol(float p) { return p < 50 ? TH.good : p < 80 ? TH.warn : TH.bad; }

// ---------- chmura: suma kół i zaokrąglonego prostokąta (SDF) z gradientem ----------
void cloud(float cx, float cy, float s, uint16_t top, uint16_t bot) {
  struct C {
    float x, y, r;
  } cs[3] = {{cx - 0.42f * s, cy + 0.10f * s, 0.32f * s}, {cx - 0.02f * s, cy - 0.12f * s, 0.46f * s}, {cx + 0.42f * s, cy + 0.08f * s, 0.34f * s}};
  float bx0 = cx - 0.74f * s, bx1 = cx + 0.76f * s, by0 = cy + 0.02f * s, by1 = cy + 0.42f * s, br = 0.20f * s;
  int x0 = (int)(cx - 0.8f * s) - 1, x1 = (int)(cx + 0.82f * s) + 2, y0 = (int)(cy - 0.6f * s) - 1, y1 = (int)(cy + 0.45f * s) + 2;
  for (int y = y0; y < y1; y++) {
    uint16_t col = mix(top, bot, (uint8_t)constrain((y - y0) * 255 / max(1, y1 - y0), 0, 255));
    float py = y + 0.5f;
    for (int x = x0; x < x1; x++) {
      float pxf = x + 0.5f, sd = 1e9f;
      for (auto &c : cs) {
        float dx = pxf - c.x, dy = py - c.y;
        float d2 = dx * dx + dy * dy;
        if (d2 < (c.r + 1) * (c.r + 1)) sd = min(sd, sqrtf(d2) - c.r);
      }
      // zaokrąglony prostokąt
      float qx = max(fabsf(pxf - (bx0 + bx1) / 2) - ((bx1 - bx0) / 2 - br), 0.0f);
      float qy = max(fabsf(py - (by0 + by1) / 2) - ((by1 - by0) / 2 - br), 0.0f);
      if (qx < br + 1 && qy < br + 1) sd = min(sd, sqrtf(qx * qx + qy * qy) - br);
      float cov = 0.5f - sd;
      if (cov <= 0) continue;
      px(x, y, col, cov >= 1 ? 255 : (uint8_t)(cov * 255));
    }
  }
}

static void sun(float cx, float cy, float r) {
  glow(cx, cy, r * 2.3f, hex(0xFFB020), 60);
  for (int i = 0; i < 8; i++) {
    float a = i * 0.785398f;
    line(cx + sinf(a) * r * 1.35f, cy - cosf(a) * r * 1.35f, cx + sinf(a) * r * 1.72f, cy - cosf(a) * r * 1.72f, max(1.6f, r * 0.17f),
         hex(0xFFC53D));
  }
  circleV(cx, cy, r, hex(0xFFE58A), hex(0xFF9F1C));
}

static void moon(float cx, float cy, float r) {
  glow(cx, cy, r * 2.0f, hex(0xC7D2FE), 30);
  crescent(cx, cy, r, r * 0.5f, -r * 0.35f, r * 0.82f, hex(0xE8ECF8));
}

void wicon(float cx, float cy, float s, int code, bool day) {
  bool clear = code == 0, partly = code == 1 || code == 2;
  bool fog = code == 45 || code == 48;
  bool drizzle = code >= 51 && code <= 57;
  bool rain = (code >= 61 && code <= 67) || (code >= 80 && code <= 82);
  bool snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
  bool storm = code >= 95;
  uint16_t cT = hex(0xF4F7FC), cB = hex(0xB8C3D6), dT = hex(0xC5CEDD), dB = hex(0x75829A);
  if (clear) {
    if (day) sun(cx, cy, s * 0.52f);
    else moon(cx, cy, s * 0.62f);
    return;
  }
  if (partly) {
    if (day) sun(cx + s * 0.30f, cy - s * 0.30f, s * 0.36f);
    else moon(cx + s * 0.32f, cy - s * 0.32f, s * 0.40f);
    cloud(cx - s * 0.08f, cy + s * 0.18f, s * 0.95f, cT, cB);
    return;
  }
  bool heavy = rain || storm;
  float ccy = (rain || drizzle || snow || storm) ? cy - s * 0.22f : (fog ? cy - s * 0.15f : cy);
  if (code == 3 || heavy) cloud(cx + s * 0.25f, ccy - s * 0.2f, s * 0.7f, mix(dT, TH.bg0, 60), mix(dB, TH.bg0, 60));  // chmura w tle
  cloud(cx, ccy, s * 1.05f, heavy ? dT : cT, heavy ? dB : cB);
  uint16_t rc = hex(0x5AB0FF);
  if (rain) {
    for (int i = 0; i < 3; i++) {
      float x = cx - s * 0.38f + i * s * 0.38f, y = cy + s * 0.38f;
      line(x, y, x - s * 0.13f, y + s * 0.34f, max(1.8f, s * 0.11f), rc);
    }
  }
  if (drizzle)
    for (int i = 0; i < 4; i++) circle(cx - s * 0.45f + i * s * 0.3f, cy + s * 0.48f + (i & 1) * s * 0.12f, max(1.2f, s * 0.07f), rc);
  if (snow)
    for (int i = 0; i < 4; i++) circle(cx - s * 0.45f + i * s * 0.3f, cy + s * 0.48f + (i & 1) * s * 0.14f, max(1.5f, s * 0.09f), hex(0xFFFFFF));
  if (storm) {
    float b[] = {cx + s * 0.08f, cy + s * 0.18f, cx - s * 0.28f, cy + s * 0.62f, cx - s * 0.02f, cy + s * 0.62f, cx - s * 0.16f, cy + s * 0.98f,
                 cx + s * 0.28f, cy + s * 0.45f, cx + s * 0.02f, cy + s * 0.45f};
    poly(b, 6, hex(0xFFD23F));
  }
  if (fog)
    for (int i = 0; i < 3; i++)
      line(cx - s * 0.75f + i * s * 0.12f, cy + s * 0.38f + i * s * 0.2f, cx + s * 0.7f - i * s * 0.1f, cy + s * 0.38f + i * s * 0.2f,
           max(1.6f, s * 0.1f), hex(0xAEB7C6));
}

// ---------- odznaki ----------
template <typename F>
static void badge(float cx, float cy, float r, F colorAt) {
  int x0 = (int)(cx - r - 1), x1 = (int)(cx + r + 2), y0 = (int)(cy - r - 1), y1 = (int)(cy + r + 2);
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++) {
      float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
      float d = sqrtf(dx * dx + dy * dy);
      float cov = r - d + 0.5f;
      if (cov <= 0) continue;
      px(x, y, colorAt(dx / r, dy / r), cov >= 1 ? 255 : (uint8_t)(cov * 255));
    }
}

void coinBadge(float cx, float cy, float r, const char *sym) {
  struct K {
    const char *s;
    uint32_t a, b;
  } ks[] = {{"BTC", 0xF7931A, 0xFFB547}, {"ETH", 0x627EEA, 0x8EA2F5}, {"SOL", 0x9945FF, 0x14F195}, {"XRP", 0x2A3240, 0x56627A},
            {"BNB", 0xF3BA2F, 0xFFD66B}, {"DOGE", 0xC2A633, 0xE4CB6A}, {"ADA", 0x0033AD, 0x3A6BE8}, {"TRX", 0xEF0027, 0xFF5A6E},
            {"AVAX", 0xE84142, 0xFF7576}, {"LINK", 0x2A5ADA, 0x5A86F2}, {"DOT", 0xE6007A, 0xFF4DA6}, {"LTC", 0x345D9D, 0x6D95D6},
            {"SHIB", 0xFFA409, 0xFFC45A}, {"TON", 0x0098EA, 0x4FC3FF}, {"SUI", 0x4DA2FF, 0x89C3FF}, {"PEPE", 0x3D9E3A, 0x7CCB5E},
            {"XMR", 0xFF6600, 0xFF9A4D}, {"XLM", 0x1E2A3A, 0x55657E},
            // spółki
            {"TSLA", 0xE31937, 0xFF5A6A}, {"NVDA", 0x5E9E00, 0x8FD400}, {"AAPL", 0x4B5563, 0x9CA3AF}, {"MSFT", 0x0078D4, 0x22C55E},
            {"AMZN", 0xFF9900, 0xFFB84D}, {"GOOGL", 0x4285F4, 0x34A853}, {"GOOG", 0x4285F4, 0x34A853}, {"META", 0x0866FF, 0x4F9BFF},
            {"AMD", 0x1F2937, 0xED1C24}, {"NFLX", 0xB20710, 0xE50914}, {"PLTR", 0x111827, 0x6B7280}, {"INTC", 0x0068B5, 0x3B9BE0},
            {"CDR", 0xD6001C, 0xFF4D5E}, {"PKO", 0x003574, 0x1E5BB8}, {"PKN", 0xE30613, 0xFF5A5F}, {"ALE", 0xFF5A00, 0xFF8A3D},
            {"GSPC", 0x1E3A8A, 0x3B82F6}, {"IXIC", 0x0E7490, 0x22D3EE}, {"DJI", 0x334155, 0x64748B}, {"WIG20", 0xB91C1C, 0xEF4444}};
  uint16_t a = TH.accent, b = TH.accent2;
  for (auto &k : ks)
    if (!strcmp(k.s, sym)) {
      a = hex(k.a);
      b = hex(k.b);
    }
  badge(cx, cy, r, [&](float u, float v) { return mix(a, b, (uint8_t)constrain((u + v + 2) * 64, 0.f, 255.f)); });
  char t[4] = {0};
  strncpy(t, sym, strlen(sym) > 3 ? 1 : 3);
  if (strlen(sym) > 3) t[0] = sym[0];
  const AAFont &f = strlen(t) > 2 ? F11 : (r > 15 ? F16 : F13B);
  text(f, t, cx, cy + f.asc * 0.36f, hex(0xFFFFFF), AL_C);
}

void flagBadge(float cx, float cy, float r, const char *c) {
  auto H = [](uint32_t v) { return hex(v); };
  uint16_t W = H(0xFFFFFF);
  if (!strcmp(c, "PLN")) badge(cx, cy, r, [&](float u, float v) { return v < 0 ? W : H(0xDC143C); });
  else if (!strcmp(c, "EUR"))
    badge(cx, cy, r, [&](float u, float v) {
      for (int i = 0; i < 12; i++) {
        float a = i * 0.5236f, sx = sinf(a) * 0.58f, sy = cosf(a) * 0.58f;
        if ((u - sx) * (u - sx) + (v - sy) * (v - sy) < 0.012f) return H(0xFFCC00);
      }
      return H(0x003399);
    });
  else if (!strcmp(c, "USD"))
    badge(cx, cy, r, [&](float u, float v) {
      if (u < 0.05f && v < 0.05f) return H(0x3C3B6E);
      return ((int)((v + 1) * 6.5f) & 1) ? W : H(0xB22234);
    });
  else if (!strcmp(c, "GBP"))
    badge(cx, cy, r, [&](float u, float v) {
      float au = fabsf(u), av = fabsf(v);
      if (au < 0.12f || av < 0.12f) return H(0xC8102E);
      if (au < 0.24f || av < 0.24f) return W;
      if (fabsf(au - av) < 0.1f) return (u * v > 0) == (fabsf(u) > fabsf(v)) ? H(0xC8102E) : W;
      if (fabsf(au - av) < 0.22f) return W;
      return H(0x012169);
    });
  else if (!strcmp(c, "CHF"))
    badge(cx, cy, r, [&](float u, float v) {
      float au = fabsf(u), av = fabsf(v);
      return ((au < 0.16f && av < 0.52f) || (av < 0.16f && au < 0.52f)) ? W : H(0xD52B1E);
    });
  else if (!strcmp(c, "CZK"))
    badge(cx, cy, r, [&](float u, float v) { return u + 1 < (1 - fabsf(v)) * 1.1f ? H(0x11457E) : (v < 0 ? W : H(0xD7141A)); });
  else if (!strcmp(c, "NOK") || !strcmp(c, "DKK") || !strcmp(c, "SEK")) {
    bool se = !strcmp(c, "SEK"), no = !strcmp(c, "NOK");
    uint16_t base = se ? H(0x006AA7) : H(0xC8102E), cross = se ? H(0xFECC00) : W;
    badge(cx, cy, r, [&](float u, float v) {
      float du = fabsf(u + 0.3f), dv = fabsf(v);
      if (no && (du < 0.1f || dv < 0.1f)) return H(0x00205B);
      if (du < 0.2f || dv < 0.2f) return cross;
      return base;
    });
  } else if (!strcmp(c, "JPY")) badge(cx, cy, r, [&](float u, float v) { return u * u + v * v < 0.25f ? H(0xBC002D) : W; });
  else if (!strcmp(c, "HUF")) badge(cx, cy, r, [&](float u, float v) { return v < -0.33f ? H(0xCE2939) : (v < 0.33f ? W : H(0x477050)); });
  else if (!strcmp(c, "RON")) badge(cx, cy, r, [&](float u, float v) { return u < -0.33f ? H(0x002B7F) : (u < 0.33f ? H(0xFCD116) : H(0xCE1126)); });
  else if (!strcmp(c, "BGN")) badge(cx, cy, r, [&](float u, float v) { return v < -0.33f ? W : (v < 0.33f ? H(0x00966E) : H(0xD62612)); });
  else if (!strcmp(c, "CAD"))
    badge(cx, cy, r, [&](float u, float v) {
      if (fabsf(u) > 0.5f) return H(0xD52B1E);
      return (fabsf(u) + fabsf(v + 0.05f) < 0.32f) ? H(0xD52B1E) : W;
    });
  else if (!strcmp(c, "CNY")) badge(cx, cy, r, [&](float u, float v) { return (u + 0.45f) * (u + 0.45f) + (v + 0.4f) * (v + 0.4f) < 0.04f ? H(0xFFDE00) : H(0xDE2910); });
  else if (!strcmp(c, "TRY"))
    badge(cx, cy, r, [&](float u, float v) {
      bool inA = (u + 0.1f) * (u + 0.1f) + v * v < 0.25f, inB = (u + 0.0f) * (u + 0.0f) + v * v < 0.16f;
      return inA && !inB ? W : H(0xE30A17);
    });
  else if (!strcmp(c, "AUD") || !strcmp(c, "NZD"))
    badge(cx, cy, r, [&](float u, float v) {
      if (u < 0 && v < 0 && (fabsf(u + 0.5f) < 0.1f || fabsf(v + 0.5f) < 0.1f)) return H(0xC8102E);
      return H(0x012169);
    });
  else {
    badge(cx, cy, r, [&](float u, float v) { return mix(TH.accent, TH.accent2, (uint8_t)constrain((u + v + 2) * 64, 0.f, 255.f)); });
    char t[4] = {c[0], c[1], c[2], 0};
    text(F11, t, cx, cy + 4, hex(0xFFFFFF), AL_C);
  }
  ring(cx, cy, r - 0.5f, 1, TH.stroke, 40);
}

const char *ccyName(const char *c) {
  struct N {
    const char *c, *pl, *en;
  } ns[] = {{"PLN", "Złoty polski", "Polish zloty"},     {"EUR", "Euro", "Euro"},
            {"USD", "Dolar amerykański", "US dollar"},  {"GBP", "Funt brytyjski", "British pound"},
            {"CHF", "Frank szwajcarski", "Swiss franc"}, {"CZK", "Korona czeska", "Czech koruna"},
            {"NOK", "Korona norweska", "Norwegian krone"}, {"SEK", "Korona szwedzka", "Swedish krona"},
            {"DKK", "Korona duńska", "Danish krone"},   {"HUF", "Forint węgierski", "Hungarian forint"},
            {"JPY", "Jen japoński", "Japanese yen"},    {"CNY", "Juan chiński", "Chinese yuan"},
            {"CAD", "Dolar kanadyjski", "Canadian dollar"}, {"AUD", "Dolar australijski", "Australian dollar"},
            {"TRY", "Lira turecka", "Turkish lira"},    {"RON", "Lej rumuński", "Romanian leu"},
            {"BGN", "Lew bułgarski", "Bulgarian lev"},  {"NZD", "Dolar nowozelandzki", "NZ dollar"}};
  for (auto &n : ns)
    if (!strcmp(n.c, c)) return cfg.lang == 1 ? n.en : n.pl;
  return "";
}

// ---------- tekst ----------
int wrap(const AAFont &f, const char *s, int x, int y, int w, int lh, uint16_t c, int maxLines) {
  String rest(s);
  int lines = 0;
  while (rest.length() && lines < maxLines) {
    int nl = rest.indexOf('\n');
    String para = nl >= 0 ? rest.substring(0, nl) : rest;
    rest = nl >= 0 ? rest.substring(nl + 1) : "";
    String line;
    int i = 0;
    while (i <= (int)para.length() && lines < maxLines) {
      int sp = para.indexOf(' ', i);
      if (sp < 0) sp = para.length();
      String word = para.substring(i, sp);
      String test = line.length() ? line + " " + word : word;
      if (textW(f, test.c_str()) > w && line.length()) {
        if (lines == maxLines - 1) {  // ostatnia linia – wielokropek
          while (line.length() > 1 && textW(f, (line + "…").c_str()) > w) line.remove(line.length() - 1);
          line += "…";
          text(f, line.c_str(), x, y + lines * lh, c);
          return ++lines;
        }
        text(f, line.c_str(), x, y + lines * lh, c);
        lines++;
        line = word;
      } else line = test;
      i = sp + 1;
    }
    if (line.length() && lines < maxLines) text(f, line.c_str(), x, y + lines * lh, c), lines++;
  }
  return lines;
}

int priceW(const AAFont &f, const char *s) {
  int w = 0;
  char buf[48];
  strlcpy(buf, s, sizeof(buf));
  for (char *t = strtok(buf, " "); t; t = strtok(nullptr, " ")) w += textW(f, t) + f.asc / 5;
  return w - f.asc / 5;
}

int price(const AAFont &f, const char *s, int x, int y, uint16_t c, Align al) {
  int w = priceW(f, s);
  if (al == AL_C) x -= w / 2;
  else if (al == AL_R) x -= w;
  char buf[48];
  strlcpy(buf, s, sizeof(buf));
  for (char *t = strtok(buf, " "); t; t = strtok(nullptr, " ")) x = text(f, t, x, y, c) + f.asc / 5;
  return x - f.asc / 5;
}

}  // namespace UI
