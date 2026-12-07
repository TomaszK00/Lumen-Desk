// Lumen Desk – system projektowy: kolory, tło, karty, ikony pogody, flagi, odznaki
#pragma once
#include "app.h"
#include "gfx2.h"
#include "fonts_aa.h"

struct Th {
  uint16_t bg0, bg1, card0, card1, stroke, text, text2, text3, accent, accent2, good, bad, warn, blue;
};
extern Th TH;

namespace UI {
void theme(uint8_t idx);            // ustawia kolory + przebudowuje tło
void bgBuild();                     // tło z gradientem i poświatą (bufor w PSRAM)
void bg();                          // kopiuje tło do bufora ramki
void card(int x, int y, int w, int h, int r = 14);
void cardFlat(int x, int y, int w, int h, int r, uint16_t c, uint8_t a);
void status(const char *icon, const char *title, const char *sub = nullptr);
void pill(int x, int y, int w, int h, uint16_t bg, uint8_t a);
int changePill(float ch, int rx, int y, const char *suffix = nullptr);  // zwraca szerokość
void dots(int n, int cur, int y = 235, uint16_t c = 0);
void progress(int x, int y, int w, int h, float v, uint16_t c);
void wicon(float cx, float cy, float s, int code, bool day);  // kolorowa ikona pogody, s ~ promień
void cloud(float cx, float cy, float s, uint16_t top, uint16_t bot);
void coinBadge(float cx, float cy, float r, const char *sym);
void flagBadge(float cx, float cy, float r, const char *ccy);
const char *ccyName(const char *ccy);
int wrap(const AAFont &f, const char *s, int x, int y, int w, int lh, uint16_t c, int maxLines);
int price(const AAFont &f, const char *s, int x, int y, uint16_t c, Align al = AL_L);  // spacje = wąska przerwa
int priceW(const AAFont &f, const char *s);
uint16_t tempCol(float c);
uint16_t loadCol(float p);
}  // namespace UI
