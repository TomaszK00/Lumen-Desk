#include "gfx2.h"
#include <algorithm>

namespace G {

static const int W = 320, H = 240;
uint16_t *fb = nullptr;
static int cx0 = 0, cy0 = 0, cx1 = W, cy1 = H;

void bind(uint16_t *b) { fb = b; }
void setClip(int x, int y, int w, int h) {
  cx0 = max(0, x);
  cy0 = max(0, y);
  cx1 = min(W, x + w);
  cy1 = min(H, y + h);
}
void resetClip() {
  cx0 = cy0 = 0;
  cx1 = W;
  cy1 = H;
}

uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
uint16_t hex(uint32_t c) { return rgb(c >> 16, c >> 8, c); }

// mieszanie RGB565 (a: 0..32)
static inline uint16_t blend32(uint16_t bg, uint16_t fg, uint32_t a) {
  uint32_t b = (bg | ((uint32_t)bg << 16)) & 0x07E0F81F;
  uint32_t f = (fg | ((uint32_t)fg << 16)) & 0x07E0F81F;
  b += ((f - b) * a) >> 5;
  b &= 0x07E0F81F;
  return (uint16_t)(b | (b >> 16));
}
uint16_t mix(uint16_t a, uint16_t b, uint8_t t) { return blend32(a, b, (t + 4) >> 3); }

static inline void put(int x, int y, uint16_t c, uint32_t a /*0..255*/) {
  if (x < cx0 || x >= cx1 || y < cy0 || y >= cy1 || a < 4) return;
  uint16_t &d = fb[y * W + x];
  d = a >= 252 ? c : blend32(d, c, (a + 4) >> 3);
}
void px(int x, int y, uint16_t c, uint8_t a) { put(x, y, c, a); }

static inline uint8_t mul8(uint32_t a, uint32_t b) { return (a * b + 127) / 255; }
static inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

void fill(uint16_t c) {
  for (int i = 0; i < W * H; i++) fb[i] = c;
}

void rect(int x, int y, int w, int h, uint16_t c, uint8_t a) {
  int x0 = max(x, cx0), x1 = min(x + w, cx1), y0 = max(y, cy0), y1 = min(y + h, cy1);
  for (int yy = y0; yy < y1; yy++) {
    uint16_t *p = fb + yy * W;
    if (a >= 252)
      for (int xx = x0; xx < x1; xx++) p[xx] = c;
    else {
      uint32_t a5 = (a + 4) >> 3;
      for (int xx = x0; xx < x1; xx++) p[xx] = blend32(p[xx], c, a5);
    }
  }
}

void vgrad(int x, int y, int w, int h, uint16_t top, uint16_t bot, uint8_t a) {
  for (int i = 0; i < h; i++) rect(x, y + i, w, 1, mix(top, bot, h > 1 ? i * 255 / (h - 1) : 0), a);
}
void hgrad(int x, int y, int w, int h, uint16_t l, uint16_t r, uint8_t a) {
  for (int i = 0; i < w; i++) rect(x + i, y, 1, h, mix(l, r, w > 1 ? i * 255 / (w - 1) : 0), a);
}

// pokrycie piksela w narożniku zaokrąglonego prostokąta
static inline uint8_t cornerCov(float dx, float dy, float r) {
  float d = sqrtf(dx * dx + dy * dy);
  return (uint8_t)(clamp01(r - d + 0.5f) * 255);
}

static void rrectImpl(int x, int y, int w, int h, int r, uint16_t top, uint16_t bot, uint8_t a, bool grad) {
  if (w <= 0 || h <= 0) return;
  r = min(r, min(w, h) / 2);
  for (int i = 0; i < h; i++) {
    int yy = y + i;
    if (yy < cy0 || yy >= cy1) continue;
    uint16_t c = grad ? mix(top, bot, h > 1 ? i * 255 / (h - 1) : 0) : top;
    float fy = i + 0.5f;
    float dy = fy < r ? r - fy : (fy > h - r ? fy - (h - r) : 0);
    if (dy <= 0) {
      rect(x, yy, w, 1, c, a);
      continue;
    }
    // środek wiersza
    float span = sqrtf(max(0.0f, r * r - dy * dy));
    int inner = (int)(r - span + 1.0f);
    rect(x + inner, yy, w - 2 * inner, 1, c, a);
    for (int k = 0; k < inner && k < w / 2; k++) {
      uint8_t cv = cornerCov(r - (k + 0.5f), dy, r);
      cv = mul8(cv, a);
      put(x + k, yy, c, cv);
      put(x + w - 1 - k, yy, c, cv);
    }
  }
}
void rrect(int x, int y, int w, int h, int r, uint16_t c, uint8_t a) { rrectImpl(x, y, w, h, r, c, c, a, false); }
void rrectV(int x, int y, int w, int h, int r, uint16_t t, uint16_t b, uint8_t a) { rrectImpl(x, y, w, h, r, t, b, a, true); }

void rrectStroke(int x, int y, int w, int h, int r, uint16_t c, uint8_t a) {
  r = min(r, min(w, h) / 2);
  // proste odcinki
  rect(x + r, y, w - 2 * r, 1, c, a);
  rect(x + r, y + h - 1, w - 2 * r, 1, c, a);
  rect(x, y + r, 1, h - 2 * r, c, a);
  rect(x + w - 1, y + r, 1, h - 2 * r, c, a);
  // narożniki – pierścień o grubości 1 px
  for (int j = 0; j < r; j++)
    for (int i = 0; i < r; i++) {
      float dx = r - (i + 0.5f), dy = r - (j + 0.5f);
      float d = sqrtf(dx * dx + dy * dy);
      float cov = clamp01(1.0f - fabsf(d - (r - 0.5f)));
      uint8_t cv = mul8(cov * 255, a);
      if (!cv) continue;
      put(x + i, y + j, c, cv);
      put(x + w - 1 - i, y + j, c, cv);
      put(x + i, y + h - 1 - j, c, cv);
      put(x + w - 1 - i, y + h - 1 - j, c, cv);
    }
}

void glow(int cx, int cy, int r, uint16_t c, uint8_t a) {
  int r2 = r * r;
  for (int y = max(cy0, cy - r); y < min(cy1, cy + r); y++)
    for (int x = max(cx0, cx - r); x < min(cx1, cx + r); x++) {
      int dx = x - cx, dy = y - cy, d2 = dx * dx + dy * dy;
      if (d2 >= r2) continue;
      uint32_t t = 255 - (uint32_t)d2 * 255 / r2;  // 1 - d²/r²
      t = t * t / 255;                              // miękkie wygaszanie
      put(x, y, c, mul8(t, a));
    }
}

// ---------- okręgi ----------
static void circleImpl(float cx, float cy, float r, uint16_t top, uint16_t bot, uint8_t a, bool grad) {
  int y0 = max(cy0, (int)floorf(cy - r - 1)), y1 = min(cy1, (int)ceilf(cy + r + 1));
  float ri = r - 0.75f, ro = r + 0.75f;
  float ri2 = ri > 0 ? ri * ri : 0, ro2 = ro * ro;
  for (int y = y0; y < y1; y++) {
    float dy = y + 0.5f - cy;
    float dy2 = dy * dy;
    if (dy2 > ro2) continue;
    uint16_t c = grad ? mix(top, bot, (uint8_t)(clamp01((y - (cy - r)) / (2 * r)) * 255)) : top;
    float hw = sqrtf(ro2 - dy2);
    int x0 = max(cx0, (int)floorf(cx - hw)), x1 = min(cx1, (int)ceilf(cx + hw));
    // pełny środek
    float hin = dy2 < ri2 ? sqrtf(ri2 - dy2) : -1;
    int i0 = hin > 0 ? (int)ceilf(cx - hin) : x1, i1 = hin > 0 ? (int)floorf(cx + hin) : x1;
    for (int x = x0; x < x1; x++) {
      if (x >= i0 && x < i1) {
        rect(i0, y, i1 - i0, 1, c, a);
        x = i1 - 1;
        continue;
      }
      float dx = x + 0.5f - cx;
      float d = sqrtf(dx * dx + dy2);
      float cov = clamp01(r - d + 0.5f);
      if (cov > 0) put(x, y, c, mul8(cov * 255, a));
    }
  }
}
void circle(float cx, float cy, float r, uint16_t c, uint8_t a) { circleImpl(cx, cy, r, c, c, a, false); }
void circleV(float cx, float cy, float r, uint16_t t, uint16_t b, uint8_t a) { circleImpl(cx, cy, r, t, b, a, true); }

// kąt (0 = góra, zgodnie z ruchem wskazówek) dla wektora – szybkie przybliżenie bez atan2
static float angleOf(float dx, float dy) {
  // atan2(dx, -dy) w stopniach 0..360
  float ax = fabsf(dx), ay = fabsf(dy);
  float mn = min(ax, ay), mx = max(ax, ay);
  if (mx < 1e-6f) return 0;
  float t = mn / mx, s = t * t;
  float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * t + t;  // atan(t) [rad]
  if (ay > ax) r = 1.5707963f - r;
  // r = atan2(|dy|,|dx|) w ćwiartce
  float ang;  // standard: od osi X, przeciwnie do zegara, y w górę
  float X = dx, Y = -dy;
  if (X >= 0 && Y >= 0) ang = r;
  else if (X < 0 && Y >= 0) ang = 3.14159265f - r;
  else if (X < 0) ang = 3.14159265f + r;
  else ang = 6.2831853f - r;
  // konwersja: 0 = góra, zgodnie z zegarem
  float deg = 90.0f - ang * 57.2957795f;
  while (deg < 0) deg += 360;
  while (deg >= 360) deg -= 360;
  return deg;
}

void ring(float cx, float cy, float r, float w, uint16_t c, uint8_t a) { arc(cx, cy, r, w, 0, 360, c, a); }

void arc(float cx, float cy, float r, float w, float a0, float a1, uint16_t c, uint8_t a) {
  if (a1 - a0 <= 0.01f) return;
  bool full = a1 - a0 >= 359.99f;
  float ro = r + w / 2, ri = r - w / 2;
  float ro2 = (ro + 1) * (ro + 1), ri2 = ri > 1 ? (ri - 1) * (ri - 1) : 0;
  float hw = w / 2;
  // końcówki (zaokrąglone)
  float s0 = a0 * 0.0174533f, s1 = a1 * 0.0174533f;
  float e0x = cx + sinf(s0) * r, e0y = cy - cosf(s0) * r;
  float e1x = cx + sinf(s1) * r, e1y = cy - cosf(s1) * r;
  float A0 = fmodf(a0, 360), A1 = A0 + (a1 - a0);
  if (A0 < 0) {
    A0 += 360;
    A1 += 360;
  }
  int y0 = max(cy0, (int)(cy - ro - 1)), y1 = min(cy1, (int)(cy + ro + 2));
  int x0 = max(cx0, (int)(cx - ro - 1)), x1 = min(cx1, (int)(cx + ro + 2));
  for (int y = y0; y < y1; y++) {
    float dy = y + 0.5f - cy;
    for (int x = x0; x < x1; x++) {
      float dx = x + 0.5f - cx;
      float d2 = dx * dx + dy * dy;
      if (d2 > ro2 || d2 < ri2) continue;
      float d = sqrtf(d2);
      float cov = clamp01(hw - fabsf(d - r) + 0.5f);
      if (cov <= 0) continue;
      if (!full) {
        float ang = angleOf(dx, dy);
        bool inside = (ang >= A0 && ang <= A1) || (ang + 360 >= A0 && ang + 360 <= A1);
        if (!inside) {
          // zaokrąglone końce
          float px0 = x + 0.5f - e0x, py0 = y + 0.5f - e0y, px1 = x + 0.5f - e1x, py1 = y + 0.5f - e1y;
          float dc = min(sqrtf(px0 * px0 + py0 * py0), sqrtf(px1 * px1 + py1 * py1));
          cov = clamp01(hw - dc + 0.5f);
          if (cov <= 0) continue;
        }
      }
      put(x, y, c, mul8(cov * 255, a));
    }
  }
}

// ---------- linia (kapsuła) ----------
void line(float x0, float y0, float x1, float y1, float w, uint16_t c, uint8_t a) {
  float r = w / 2;
  float dx = x1 - x0, dy = y1 - y0;
  float L2 = dx * dx + dy * dy;
  float inv = L2 > 1e-6f ? 1.0f / L2 : 0;
  int bx0 = max(cx0, (int)floorf(min(x0, x1) - r - 1)), bx1 = min(cx1, (int)ceilf(max(x0, x1) + r + 1));
  int by0 = max(cy0, (int)floorf(min(y0, y1) - r - 1)), by1 = min(cy1, (int)ceilf(max(y0, y1) + r + 1));
  float L = sqrtf(L2);
  for (int y = by0; y < by1; y++) {
    float py = y + 0.5f;
    // zakres x, w którym odległość od prostej <= r+1 (ogranicza liczbę obliczeń)
    int xs = bx0, xe = bx1;
    if (L > 1e-3f && fabsf(dy) > 1e-3f) {
      // odległość = |dy*(px-x0) - dx*(py-y0)| / L
      float k = (r + 1.5f) * L / fabsf(dy);
      float xc = x0 + dx * (py - y0) / dy;
      xs = max(bx0, (int)floorf(xc - k));
      xe = min(bx1, (int)ceilf(xc + k));
    }
    for (int x = xs; x < xe; x++) {
      float px = x + 0.5f;
      float t = ((px - x0) * dx + (py - y0) * dy) * inv;
      t = t < 0 ? 0 : (t > 1 ? 1 : t);
      float qx = px - (x0 + t * dx), qy = py - (y0 + t * dy);
      float d2 = qx * qx + qy * qy;
      if (d2 > (r + 1) * (r + 1)) continue;
      float cov = clamp01(r - sqrtf(d2) + 0.5f);
      if (cov > 0) put(x, y, c, mul8(cov * 255, a));
    }
  }
}

// ---------- wielokąt (wypukły lub nie) z wygładzaniem przez nadpróbkowanie 4x pionowo ----------
void poly(const float *xy, int n, uint16_t c, uint8_t a) {
  float mny = 1e9, mxy = -1e9;
  for (int i = 0; i < n; i++) {
    mny = min(mny, xy[i * 2 + 1]);
    mxy = max(mxy, xy[i * 2 + 1]);
  }
  int y0 = max(cy0, (int)floorf(mny)), y1 = min(cy1, (int)ceilf(mxy));
  static uint16_t cov[W];
  for (int y = y0; y < y1; y++) {
    memset(cov, 0, sizeof(cov));
    for (int s = 0; s < 4; s++) {
      float sy = y + (s + 0.5f) / 4;
      float xs[16];
      int nx = 0;
      for (int i = 0; i < n && nx < 16; i++) {
        float ax = xy[i * 2], ay = xy[i * 2 + 1], bx = xy[((i + 1) % n) * 2], by = xy[((i + 1) % n) * 2 + 1];
        if ((ay <= sy && by > sy) || (by <= sy && ay > sy)) xs[nx++] = ax + (sy - ay) * (bx - ax) / (by - ay);
      }
      std::sort(xs, xs + nx);
      for (int k = 0; k + 1 < nx; k += 2) {
        float l = max((float)cx0, xs[k]), r = min((float)cx1, xs[k + 1]);
        if (r <= l) continue;
        int il = (int)l, ir = (int)r;
        if (il == ir) {
          cov[il] += (r - l) * 64;
          continue;
        }
        cov[il] += (il + 1 - l) * 64;
        for (int x = il + 1; x < ir; x++) cov[x] += 64;
        if (ir < W) cov[ir] += (r - ir) * 64;
      }
    }
    for (int x = cx0; x < cx1; x++)
      if (cov[x]) put(x, y, c, mul8(min(255, (int)cov[x]), a));
  }
}

void crescent(float cx, float cy, float r, float ox, float oy, float r2, uint16_t c) {
  int y0 = max(cy0, (int)(cy - r - 1)), y1 = min(cy1, (int)(cy + r + 2));
  int x0 = max(cx0, (int)(cx - r - 1)), x1 = min(cx1, (int)(cx + r + 2));
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++) {
      float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
      float c1 = clamp01(r - sqrtf(dx * dx + dy * dy) + 0.5f);
      if (c1 <= 0) continue;
      float ex = x + 0.5f - (cx + ox), ey = y + 0.5f - (cy + oy);
      float c2 = clamp01(r2 - sqrtf(ex * ex + ey * ey) + 0.5f);
      float cv = c1 * (1 - c2);
      if (cv > 0) put(x, y, c, cv * 255);
    }
}

// ---------- wykres ----------
void chart(const float *v, int n, int x, int y, int w, int h, uint16_t c, bool area, float lw, float vmin, float vmax) {
  if (n < 2) return;
  float mn = vmin, mx = vmax;
  if (isnan(mn) || isnan(mx)) {
    mn = mx = v[0];
    for (int i = 1; i < n; i++) {
      mn = min(mn, v[i]);
      mx = max(mx, v[i]);
    }
    float pad = (mx - mn) * 0.08f;
    mn -= pad;
    mx += pad;
  }
  if (mx - mn < 1e-9f) {
    mx += 1;
    mn -= 1;
  }
  auto X = [&](int i) { return x + (float)i * (w - 1) / (n - 1); };
  auto Y = [&](int i) { return y + (h - 1) * (1 - (v[i] - mn) / (mx - mn)); };
  if (area) {
    // wypełnienie: gradient od koloru (ok. 40%) do przezroczystości
    for (int xx = x; xx < x + w; xx++) {
      float fi = (xx - x) * (float)(n - 1) / (w - 1);
      int i = min(n - 2, (int)fi);
      float t = fi - i;
      float yy = Y(i) * (1 - t) + Y(i + 1) * t;
      int ys = (int)ceilf(yy);
      for (int k = ys; k < y + h; k++) {
        uint32_t al = 105 * (uint32_t)(y + h - k) / h;
        put(xx, k, c, al);
      }
    }
  }
  for (int i = 0; i < n - 1; i++) line(X(i), Y(i), X(i + 1), Y(i + 1), lw, c);
}

// ---------- tekst ----------
static uint32_t utf8next(const char *&s) {
  uint8_t c = *s++;
  if (c < 0x80) return c;
  if ((c >> 5) == 6) {
    uint32_t r = ((c & 0x1F) << 6) | (*s & 0x3F);
    if (*s) s++;
    return r;
  }
  if ((c >> 4) == 14) {
    uint32_t r = ((c & 0x0F) << 12) | ((s[0] & 0x3F) << 6) | (s[1] & 0x3F);
    if (s[0]) s++;
    if (s[0]) s++;
    return r;
  }
  return '?';
}

static const AAGlyph *find(const AAFont &f, uint32_t code) {
  int lo = 0, hi = f.n - 1;
  while (lo <= hi) {
    int m = (lo + hi) / 2;
    uint16_t c = f.g[m].code;
    if (c == code) return &f.g[m];
    if (c < code) lo = m + 1;
    else hi = m - 1;
  }
  return nullptr;
}

int textW(const AAFont &f, const char *s) {
  int w = 0;
  while (*s) {
    const AAGlyph *g = find(f, utf8next(s));
    if (!g) g = find(f, '?');
    if (g) w += g->adv;
  }
  return w;
}

static int drawText(const AAFont &f, const char *s, int x, int y, uint16_t c, Align al, uint8_t alpha, bool grad, uint16_t top,
                    uint16_t bot) {
  int w = textW(f, s);
  if (al == AL_C) x -= w / 2;
  else if (al == AL_R) x -= w;
  int gy0 = y - f.asc, gh = f.asc;  // gradient od góry wersalików do linii bazowej
  while (*s) {
    const AAGlyph *g = find(f, utf8next(s));
    if (!g) g = find(f, '?');
    if (!g) continue;
    const uint8_t *bm = f.bm + g->off;
    int idx = 0;
    for (int j = 0; j < g->h; j++) {
      int yy = y + g->yo + j;
      uint16_t col = grad ? mix(top, bot, (uint8_t)constrain((yy - gy0) * 255 / max(1, gh), 0, 255)) : c;
      for (int i = 0; i < g->w; i++, idx++) {
        uint8_t b = bm[idx >> 1];
        uint8_t v = (idx & 1) ? (b & 15) : (b >> 4);
        if (v) put(x + g->xo + i, yy, col, mul8(v * 17, alpha));
      }
    }
    x += g->adv;
  }
  return x;
}

int text(const AAFont &f, const char *s, int x, int y, uint16_t c, Align al, uint8_t a) {
  return drawText(f, s, x, y, c, al, a, false, 0, 0);
}
int textV(const AAFont &f, const char *s, int x, int y, uint16_t top, uint16_t bot, Align al) {
  return drawText(f, s, x, y, top, al, 255, true, top, bot);
}
void iconC(const AAFont &f, const char *s, int cx, int cy, uint16_t c, uint8_t a) {
  const char *p = s;
  const AAGlyph *g = find(f, utf8next(p));
  if (!g) return;
  // lewy górny róg obrysu w (cx - w/2, cy - h/2)
  int x = cx - g->w / 2 - g->xo, y = cy - g->h / 2 - g->yo;
  drawText(f, s, x, y, c, AL_L, a, false, 0, 0);
}
int textFit(const AAFont *const *fonts, int nf, const char *s, int x, int y, int maxW, uint16_t c, Align al) {
  for (int i = 0; i < nf; i++)
    if (textW(*fonts[i], s) <= maxW || i == nf - 1) return text(*fonts[i], s, x, y, c, al);
  return x;
}

}  // namespace G
