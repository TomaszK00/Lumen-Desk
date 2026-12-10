<p align="center">
  <img src="docs/images/banner.png" alt="Lumen Desk" width="100%">
</p>

<p align="center">
  <b>A beautiful, open-source smart desk display for the ESP32-C5 2.8" touch board.</b><br>
  Clock · Alarms · Weather · Forecast · Crypto · Stocks · Exchange rates · PC monitor · Timer · Photo album
</p>

<p align="center">
  <a href="../../actions"><img src="https://img.shields.io/badge/build-PlatformIO-orange" alt="Build"></a>
  <img src="https://img.shields.io/badge/chip-ESP32--C5-blue" alt="ESP32-C5">
  <img src="https://img.shields.io/badge/Wi--Fi%206-2.4%20%2B%205%20GHz-8b5cf6" alt="Wi-Fi 6">
  <img src="https://img.shields.io/badge/license-MIT-green" alt="MIT">
  <a href="README.pl.md"><img src="https://img.shields.io/badge/README-po%20polsku-red" alt="Polski"></a>
</p>

<p align="center">
  <a href="case/photos/touch-demo.webm"><img src="case/photos/lumen-desk-real-demo.gif" alt="Real Lumen Desk running in its 3D-printed enclosure" width="480"></a><br>
  <a href="case/photos/touch-demo.webm">▶ Watch the full video of the real device</a> · <a href="case/photos/">Real build photos</a>
</p>

---

## ✨ Highlights

- **Polished UI**: anti-aliased typography (Inter), smooth vector shapes, gradients and soft glows, all rendered on the ESP32-C5 into a PSRAM frame buffer.
- **Fluid animations**: page slides, cross-fades, an animated boot intro, a sweeping second hand and a pulsing alarm.
- **13 screens**: a clock (digital or analog dial), up to 5 alarms, current weather with air quality, a 24 h and 5-day forecast, crypto, **stock** and currency tickers with charts, a PC monitor, a countdown, a timer / stopwatch / Pomodoro, a Wi-Fi scanner, system info and a photo slideshow.
- **Carousel**: link screens such as crypto, stocks and currencies so they cycle together in a loop.
- **Configurable clock**: choose which weather details the clock shows: feels-like, humidity, wind, pressure, AQI, UV, sunrise/sunset, chance of rain.
- **Clearly licensed data**: weather from [MET Norway](https://api.met.no) (CC BY 4.0, commercial use allowed), crypto from the [CoinGecko API](https://www.coingecko.com/en/api), US stocks from [Twelve Data](https://twelvedata.com) with your own free key, exchange rates from the European Central Bank via [Frankfurter](https://frankfurter.dev). See [Data sources and licences](#-data-sources-and-licences).
- **Dual-band Wi-Fi 6**: the board joins 2.4 GHz or 5 GHz networks. A built-in **service hotspot** keeps the web panel reachable on office and hotel networks that isolate devices from each other.
- **Web panel** in English and Polish: settings, a live screen preview, photo upload (resized in the browser), OTA updates, screenshots and settings backup/restore.
- **Automation-friendly**: a REST API for notifications and page control (works with Home Assistant), plus a PC monitor script.
- **Alarms**: up to 5, each ringing every day, on chosen weekdays or just once, with a name and a "next alarm in…" countdown. Set them on the device or in the web panel.
- **Settings on the device**: tap a menu icon to turn a screen on or off, hold it for that screen's settings; separate **Display** (brightness, theme, night mode and hours) and **Sound** (volume, sound style, touch sound, hourly chime) tiles.
- **Pleasant sounds**: soft, fading tones instead of beeps: a short "tock" on touch, a chime at start-up and on the hour. A *Synthesizer* style with sine-wave bells is available as an option.
- **USB setup**: the full web panel also works over a USB cable from Chrome or Edge – no Wi-Fi needed.
- **Extras**: night mode, 6 colour themes, RGB LED effects and touch or swipe navigation.

## 📸 Screens

| | | |
|:-:|:-:|:-:|
| <img src="docs/images/clock.png" width="260"><br>Clock | <img src="docs/images/clock-dial.png" width="260"><br>Clock – analog dial | <img src="docs/images/alarms.png" width="260"><br>Alarms |
| <img src="docs/images/alarm-edit.png" width="260"><br>Alarm editor | <img src="docs/images/weather.png" width="260"><br>Weather | <img src="docs/images/forecast.png" width="260"><br>Forecast |
| <img src="docs/images/crypto.png" width="260"><br>Crypto | <img src="docs/images/stocks.png" width="260"><br>Stocks | <img src="docs/images/currencies.png" width="260"><br>Exchange rates |
| <img src="docs/images/stocks-list.png" width="260"><br>Ticker list mode | <img src="docs/images/clock-details.png" width="260"><br>Clock with weather details | <img src="docs/images/pc-monitor.png" width="260"><br>PC monitor |
| <img src="docs/images/timer.png" width="260"><br>Timer / Pomodoro | <img src="docs/images/countdown.png" width="260"><br>Countdown | <img src="docs/images/wifi-scanner.png" width="260"><br>Wi-Fi scanner |
| <img src="docs/images/system.png" width="260"><br>System | <img src="docs/images/menu.png" width="260"><br>Menu | <img src="docs/images/screen-settings.png" width="260"><br>Screen settings |
| <img src="docs/images/display-settings.png" width="260"><br>Display settings | <img src="docs/images/sound-settings.png" width="260"><br>Sound settings | <img src="docs/images/alarm.png" width="260"><br>Ringing alarm |
| <img src="docs/images/notification.png" width="260"><br>Notification | <img src="docs/images/wifi-setup.png" width="260"><br>First-time setup | <img src="docs/images/boot.png" width="260"><br>Boot screen |

## 🔌 Set up over USB – no Wi-Fi needed

Plug Lumen Desk into a computer with a USB-C cable, open **[tomaszk00.github.io/Lumen-Desk/usb](https://tomaszk00.github.io/Lumen-Desk/usb/)** in Chrome or Edge and click **Connect to the device**. The same web panel as over Wi-Fi opens through the cable, with every setting: Wi-Fi networks, pages, tickers, alarms, backup and restore, photos and firmware upload. Handy for first setup, for networks that block access to devices, or when the device cannot connect at all.

<p align="center"><img src="docs/images/usb-setup.png" width="90%" alt="Setting up Lumen Desk over USB"></p>

- While connected, the device pauses downloads and animations and shows a “Connected over USB” screen; after you click **Save & disconnect USB** (or close the page) it restarts with the new settings.
- Works with both USB-C ports; the native USB port is much faster than the CH340 one.
- Needs firmware 2.11.0 or newer, and Chrome or Edge on a desktop computer (Web Serial).
- Offline? Open `docs/usb/index.html` (also attached to each release as `lumen-desk-usb.html`) straight from disk.
- How it works: the page sends the panel's HTTP requests over the serial port, and the device answers them from its own web server – see `src/usbcfg.cpp`.

## 📊 Data sources and licences

Every device downloads its data by itself, for its own owner. The defaults are chosen so that the licences are clear:

| Data | Source | Key | Licence / terms |
|---|---|---|---|
| Weather and forecast | [MET Norway](https://api.met.no) (yr.no) – default | none | CC BY 4.0 / NLOD, commercial use allowed, attribution “Data from MET Norway” |
| Weather (optional) | [Open-Meteo](https://open-meteo.com) | none | free API for non-commercial use only |
| Air quality (can be turned off) | Open-Meteo / Copernicus CAMS | none | non-commercial use |
| Crypto | [CoinGecko API](https://www.coingecko.com/en/api) | optional Demo key | free plan with attribution (“Powered by CoinGecko API”); paid plans for commercial use |
| Stocks | [Twelve Data](https://twelvedata.com) | your own free key | free plan for personal use, US exchanges, 800 requests a day; paid plans for commercial use |
| Exchange rates | [European Central Bank](https://www.ecb.europa.eu/stats/policy_and_exchange_rates/) via [Frankfurter](https://frankfurter.dev) | none | public reference rates |

Planning to use Lumen Desk commercially? Keep MET Norway, turn off air quality and use paid CoinGecko and Twelve Data plans. The web panel lists the sources under *Tools → Data sources and licences*.

## 🧩 Hardware

<img src="docs/images/board.jpg" align="right" width="260" alt="NM-CYD-C5 board">

**RockBase NM-CYD-C5** ("Cheap Yellow Display" with an ESP32-C5):

- ESP32-C5 (RISC-V, 240 MHz), Wi-Fi 6 at **2.4 + 5 GHz**, BLE 5
- 16 MB flash, 8 MB PSRAM
- 2.8" 320×240 ST7789 TFT with an XPT2046 resistive touch panel
- microSD slot, a WS2812 RGB LED, an on-board SC8002B audio amplifier: plug a small 8 Ω speaker straight into **SPEAK**, no extra amplifier module needed
- two USB-C ports (native USB and CH340)

Pin mapping and details: [docs/HARDWARE.md](docs/HARDWARE.md)

<br clear="right">

## 🚀 Installation

### Option A: flash a ready-made image (easiest)

1. Download `lumen-desk-full-0x0.bin` from the [Releases](../../releases) page.
2. Open **https://espressif.github.io/esptool-js/** in Chrome or Edge and connect the board over USB-C.
3. Click **Connect**. If it fails: hold **BOOT**, tap **RST**, release BOOT, then try again.
4. Set **Flash Address** to `0x0`, choose the file and click **Program**.
5. Press **RST** to start.

Or from the command line:

```bash
pip install esptool
esptool --chip esp32c5 --port COM5 write-flash 0x0 lumen-desk-full-0x0.bin
```

### Option B: build from source

1. Install [VS Code](https://code.visualstudio.com/) with the [PlatformIO](https://platformio.org/) extension.
2. Clone this repository and open the folder.
3. Click **Upload**. Libraries and the [pioarduino](https://github.com/pioarduino/platform-espressif32) platform (Arduino-ESP32 3.3+, required for the ESP32-C5) are downloaded automatically.

Later updates install over the air. From version 2.10.0 the device checks GitHub for new releases by itself and asks before installing (on the screen or in the web panel under **Tools → Update from GitHub**). You can also upload `lumen-desk-ota.bin` yourself under **Tools → Firmware update**.

> **Maintainers:** a release tag must match `FW_VERSION` in `src/app.h` (e.g. `v2.10.0`), otherwise the release build fails. The workflow attaches `lumen-desk-ota.bin`, which is the file devices download.

## 🛠 First start

1. **Touch calibration**: tap the four targets.
2. **Wi-Fi**: the screen shows a `LumenDesk-XXXX` network and a QR code. Connect your phone, open `http://192.168.4.1`, choose a language and your network.
3. **Web panel**: open `http://lumendesk.local` (or the IP shown on the *System* page, which also has a QR code) and set your city, pages, tickers, alarms and more.

## 👆 Controls

| Action | Result |
|---|---|
| Swipe left / right, or tap the screen edges | Next / previous page |
| Press and hold (~1 s) | Menu: screens, Display and Sound settings, auto-rotate, hotspot |
| In the menu: tap / hold an icon | Turn that screen on or off / open its settings |
| In the menu: Display / Sound tiles | Brightness, theme, night mode, volume, sounds |
| Tap the centre | Page action: next ticker or photo, refresh, rescan |
| On *Alarms*: tap an alarm / its switch | Edit it / turn it on or off |
| Press and hold the Wi-Fi card on *System* | Service hotspot details and on/off |
| **BOOT** short / long press | Next page / menu |
| Hold **BOOT** while powering on | Touch calibration |

## 🔌 API and Home Assistant

```bash
curl "http://lumendesk.local/api/notify?title=Laundry&text=Done!&color=00ff00&sec=20"
curl "http://lumendesk.local/api/page?go=next"
```

```yaml
# configuration.yaml
rest_command:
  lumen_notify:
    url: "http://lumendesk.local/api/notify?color={{ color | default('38bdf8') }}"
    method: POST
    content_type: "application/json"
    payload: '{"title": "{{ title }}", "text": "{{ message }}"}'
```

The full API is in [docs/API.md](docs/API.md).

### PC monitor

```bash
pip install psutil requests        # optional: nvidia-ml-py for NVIDIA GPUs
python tools/pc_monitor.py lumendesk.local
```

## 🧱 Project structure

```
src/main.cpp       boot, main loop
src/pages.cpp      all screens, overlays, transitions, UI logic
src/gfx2.cpp       anti-aliased graphics engine (text, shapes, gradients, charts)
src/ui2.cpp        design system: theme, cards, weather icons, flags, coin badges
src/fonts_aa.cpp   generated fonts and icons (python tools/gen_fonts.py)
src/net.cpp        Wi-Fi 2.4/5 GHz, setup portal, service hotspot, NTP, data fetching
src/web.cpp        web server, REST API, OTA, photo upload, screenshot
src/webpage.h      web panel (HTML/JS, EN + PL)
src/touch.cpp      XPT2046 driver, gestures, calibration
src/sound.cpp      sounds (LEDC tones with envelopes, optional synthesizer) and the RGB LED
src/synth.h        small 4-voice sine synthesizer
src/config.cpp     settings (LittleFS) and translations
tools/             font generator, PC monitor script
```

## ❓ Troubleshooting

| Problem | Fix |
|---|---|
| Colours look like a negative | Settings → Display → *Invert colours* |
| Image upside down | *Rotate screen 180°* (touch rotates with it) |
| Touch is offset | Tools → *Calibrate touch*, or hold BOOT at power-on |
| Image noise or glitches | Set `-DTFT_SPI_HZ=20000000` in `platformio.ini` |
| Web panel unreachable on an office network | Menu → **Hotspot** (or hold the Wi-Fi card on *System*), then open `http://192.168.4.1` |
| Stocks show “Twelve Data key missing” | Create a free account at twelvedata.com and paste the key on the *Stocks* tab of the web panel |
| Stocks show “Symbols not on free plan” | The free Twelve Data plan covers US exchanges; use US tickers or ETFs (e.g. `SPY` for the S&P 500) |
| Crypto shows a rate-limit message | Use a longer refresh interval or add a free CoinGecko Demo API key |
| Animations feel slow | Settings → Display → turn off *Page transition animations* |

## 🙏 Credits

- Fonts: [Inter](https://rsms.me/inter/) by Rasmus Andersson (SIL OFL 1.1). Icons: [Lucide](https://lucide.dev) (ISC).
- Libraries: [GFX Library for Arduino](https://github.com/moononournation/Arduino_GFX), [JPEGDEC](https://github.com/bitbank2/JPEGDEC), [ArduinoJson](https://arduinojson.org), [U8g2](https://github.com/olikraus/u8g2).
- Data: weather forecasts from MET Norway (yr.no), CC BY 4.0; air quality from Open-Meteo / Copernicus CAMS; crypto prices powered by the CoinGecko API; stock prices from Twelve Data; exchange rates from the European Central Bank (via Frankfurter).

See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## 📄 License

[MIT](LICENSE). Third-party components keep their own licenses.
