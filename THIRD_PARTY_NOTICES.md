# Third-party notices

Lumen Desk's own source code is MIT-licensed. It includes or depends on the following third-party work:

| Component | Use | License |
|---|---|---|
| [Inter](https://github.com/rsms/inter) typeface © Rasmus Andersson | Glyph bitmaps generated into `src/fonts_aa.cpp` | SIL Open Font License 1.1 |
| [Lucide](https://github.com/lucide-icons/lucide) icons | Icon bitmaps in `src/fonts_aa.cpp`, `tools/lucide.ttf` | ISC |
| [GFX Library for Arduino](https://github.com/moononournation/Arduino_GFX) | Display driver, frame buffer | BSD |
| [JPEGDEC](https://github.com/bitbank2/JPEGDEC) | Photo decoding | Apache 2.0 |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson) | JSON | MIT |
| [U8g2](https://github.com/olikraus/u8g2) | Fallback bitmap fonts | BSD 2-Clause (fonts: various open licenses) |
| [Arduino-ESP32](https://github.com/espressif/arduino-esp32) / ESP-IDF | Framework, QR code component | LGPL 2.1 / Apache 2.0 |

Online data sources:
- [MET Norway](https://api.met.no) (yr.no): weather forecasts. Data from MET Norway, licensed under CC BY 4.0 and NLOD; commercial use allowed. Requests identify the app in the User-Agent header as the terms require.
- [Open-Meteo](https://open-meteo.com): optional weather source and air quality (Copernicus CAMS). Free API for non-commercial use; data CC BY 4.0.
- [CoinGecko API](https://www.coingecko.com/en/api): cryptocurrency prices. Powered by CoinGecko API; free Demo plan with attribution, commercial use requires a paid plan.
- [Twelve Data](https://twelvedata.com): stock prices, with the user's own API key. The free plan is for personal use; commercial use requires a paid plan.
- [Frankfurter](https://frankfurter.dev): European Central Bank reference exchange rates.

The SIL OFL 1.1 lets the Inter font be bundled and embedded with software. The font may not be sold on its own.
