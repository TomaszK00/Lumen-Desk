// Lumen Desk – silnik grafiki z wygładzaniem krawędzi (rysuje bezpośrednio w buforze ramki RGB565)
#pragma once
#include <Arduino.h>

struct AAGlyph {
  uint16_t code;
  uint8_t w, h;
  int8_t xo, yo;
  uint8_t adv;
  uint32_t off;
};
struct AAFont {
  const AAGlyph *g;
  uint16_t n;
  const uint8_t *bm;
  uint8_t asc, desc;
};

enum Align : uint8_t { AL_L, AL_C, AL_R };

namespace G {
extern uint16_t *fb;  // bufor ramki 320x240
void bind(uint16_t *buffer);
void setClip(int x, int y, int w, int h);
void resetClip();

uint16_t rgb(uint8_t r, uint8_t g, uint8_t b);
uint16_t hex(uint32_t c);
uint16_t mix(uint16_t a, uint16_t b, uint8_t t);  // t: 0..255 (0 = a)
void px(int x, int y, uint16_t c, uint8_t a);     // a: 0..255

// wypełnienia
void fill(uint16_t c);
void rect(int x, int y, int w, int h, uint16_t c, uint8_t a = 255);
void vgrad(int x, int y, int w, int h, uint16_t top, uint16_t bot, uint8_t a = 255);
void hgrad(int x, int y, int w, int h, uint16_t l, uint16_t r, uint8_t a = 255);
void rrect(int x, int y, int w, int h, int r, uint16_t c, uint8_t a = 255);
void rrectV(int x, int y, int w, int h, int r, uint16_t top, uint16_t bot, uint8_t a = 255);
void rrectStroke(int x, int y, int w, int h, int r, uint16_t c, uint8_t a = 255);
void glow(int cx, int cy, int r, uint16_t c, uint8_t a);  // miękka plama światła

// kształty
void circle(float cx, float cy, float r, uint16_t c, uint8_t a = 255);
void circleV(float cx, float cy, float r, uint16_t top, uint16_t bot, uint8_t a = 255);
void ring(float cx, float cy, float r, float w, uint16_t c, uint8_t a = 255);
void arc(float cx, float cy, float r, float w, float a0, float a1, uint16_t c, uint8_t a = 255);  // stopnie, 0 = góra, zgodnie z zegarem
void line(float x0, float y0, float x1, float y1, float w, uint16_t c, uint8_t a = 255);           // kapsuła
void poly(const float *xy, int n, uint16_t c, uint8_t a = 255);
void crescent(float cx, float cy, float r, float ox, float oy, float r2, uint16_t c);

// wykres: linia + wypełnienie gradientem
void chart(const float *v, int n, int x, int y, int w, int h, uint16_t c, bool area, float lw = 2.0f, float vmin = NAN,
           float vmax = NAN);

// tekst
int textW(const AAFont &f, const char *s);
int text(const AAFont &f, const char *s, int x, int y, uint16_t c, Align al = AL_L, uint8_t a = 255);
int textV(const AAFont &f, const char *s, int x, int y, uint16_t top, uint16_t bot, Align al = AL_L);
void iconC(const AAFont &f, const char *s, int cx, int cy, uint16_t c, uint8_t a = 255);
int textFit(const AAFont *const *fonts, int nf, const char *s, int x, int y, int maxW, uint16_t c, Align al = AL_L);
}  // namespace G
