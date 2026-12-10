# Changelog

## 2.18.2
- USB: the device now restarts whenever the USB session ends – after **Save & disconnect USB**, after closing the page, or 10 s after the cable is unplugged – so a lost “end” message no longer leaves it running without a restart
- USB: the bridge task runs at the same priority as the main loop, so it can no longer hold off screen drawing while it is busy (a likely reason why the “Connected over USB” screen did not appear)
- USB page: the end message is sent immediately instead of waiting behind queued requests; the heartbeat keeps running when the tab is in the background; the live preview is off by default over USB; the header badge shows the firmware version and whether USB mode is on

## 2.18.1
- Fix: installing an update from GitHub on the device ended with “Server returned an error”. GitHub redirects the download to another server (objects.githubusercontent.com) and the built-in redirect handling reused the old TLS connection. Each redirect now opens a fresh connection
- The update error screen shows the HTTP code, and connection errors appear in the web panel's device status

## 2.18.0
- **Menu in pages**: the menu shows 8 tiles at a time (2 rows of 4) with bigger icons; switch pages with the arrows at the bottom or by swiping. It opens on the page with the current screen
- **Carousel settings on the device**: new *Carousel* tile in the menu – turn the carousel on or off, set the step time and choose which screens it includes
- The stocks screen now says where to add the Twelve Data key (web panel → Stocks)

## 2.17.2
- Fix: weather, prices and update checks could fail with “Cannot reach the servers (-1)” because the device ran short of internal RAM for HTTPS. The large TLS buffers (2 × 16 kB) now live in PSRAM, the USB bridge task stack moved to PSRAM and the USB receive buffers are smaller, which frees roughly 50 kB of internal RAM
- Diagnostics: the web panel's device status shows the largest free RAM block, the lowest free RAM since start and the last connection error (host, TLS/DNS reason and free RAM at that moment)

## 2.17.1
- When neither MET Norway nor Open-Meteo can be reached, the weather error now says so (“Cannot reach the servers”, with both error codes) instead of showing only the Open-Meteo error. Code -1 means the connection could not be opened, which usually means the Wi-Fi network has no internet access (for example a guest network waiting for a login page)

## 2.17.0
- **Saved locations**: keep up to 6 weather locations in the web panel (Weather tab → *My locations*) and switch between them with one click, or on the device in the Weather screen settings (menu → hold the Weather icon → *Location*)
- **Clock card interval**: type any value from 1 to 120 s in the web panel; on the device the − / + buttons step by 1 s up to 10 s, by 5 s up to 60 s and by 10 s above that
- **USB page**: one header instead of two – logo, *Lumen Desk*, a green *USB* badge and a **Save & disconnect USB** button that saves all settings, ends the session and restarts the device
- Fix: the device could stay on its last screen instead of showing “Connected over USB”. The USB page now sends a heartbeat every 2 s, the session check is safe against the USB task updating it mid-read, and USB mode lasts 10 s after the last message
- The USB page warns when the device runs firmware older than 2.17.0; `/api/status` reports `usb` (USB mode on/off)

## 2.16.0
- **USB mode**: while the USB setup page is connected, the device pauses data downloads, page changes and animations and shows a “Connected over USB” screen, so settings and uploads get the device's full attention. Alarms still ring. When you click ✕ on the page or close it, the device restarts cleanly with the new settings; if the cable is just unplugged, normal work resumes 8 s after the last request

## 2.15.1
- Fix: weather could stay on “Loading weather…”. The MET Norway forecast is now downloaded with HTTP/1.1 into memory first (chunked replies and HTTP 203 are handled) and then parsed
- If MET Norway fails, the device falls back to Open-Meteo for that refresh, so the weather keeps working
- Weather errors are shown on the screen (with the HTTP code) instead of an endless “Loading…”, and the web panel's device status shows the weather source, the last update and any error

## 2.15.0
- **Web panel reorganised into tabs**: Preview, Clock (clock face and card, alarms, countdown, Pomodoro timer), Weather (location, units, sources), Crypto, Stocks, Currencies, Photos, Settings (Wi-Fi, hotspot, language and time, display, sound and LED, active screens, carousel) and Tools. Every tab has its own *Save* button; the tab bar scrolls on phones
- **Reliable USB connection**: request bodies are now sent in 3 KB parts and the device confirms each one before the next is sent, so the USB receive buffer can no longer overflow (this is why settings saved over USB were sometimes lost). The device checks the total length, the page checks every reply and repeats a damaged request automatically. The USB receive buffer is larger, too
- Saving shows a clear error message when it fails instead of failing silently

## 2.14.1
- Fix: the device could freeze on one screen after the USB setup page was closed or the cable unplugged. Log output on the native USB port waited up to several seconds per line for a computer that no longer reads; it now gives up after 10 ms, and the USB bridge stops sending after 3 s without progress
- New safety net: if the main loop stops for more than 45 s (outside firmware updates and touch calibration), the device restarts by itself

## 2.14.0
- **Update screen**: every firmware update – from GitHub, from a file in the web panel or over the USB cable – shows a full-screen status with the source, the version, a progress ring and bar with megabytes, the current step (connecting, downloading or receiving, verifying, saving) and a “do not power off” warning
- Clear success and error screens (e.g. corrupted file, wrong file, interrupted upload); after an error the device keeps running the current version
- Upload progress from the web panel is now exact (it was estimated before); the success screen stays until the restart, and sound is stopped before restarting

## 2.13.0
- **Clock info card**: show the weather, crypto, stocks or exchange rates below the clock, or mix them. The card cycles through the weather and every chosen ticker; set what it shows and how often it switches (5–60 s) in the clock settings on the device (menu → hold the Clock icon) or in the web panel
- Tickers chosen for the clock card are downloaded even when their own pages are turned off
- Fix: checking for and installing updates from GitHub could crash the device when started from the web panel or the update prompt, because verified TLS needs more stack than the main loop had (the loop stack is now 20 kB)
- The System settings now show when an update check failed, with the error code

## 2.12.0
- **Weather from MET Norway** (yr.no) by default: CC BY 4.0, commercial use allowed. Current conditions, 24-hour and 6-day forecasts, feels-like temperature, UV; sunrise and sunset are now calculated on the device. Open-Meteo stays available as an option (non-commercial use)
- Air quality (Open-Meteo / CAMS) can be turned off
- **Stocks from Twelve Data** with your own free key instead of the unofficial Yahoo Finance endpoint. The free plan covers US exchanges and 800 requests a day; the refresh interval adapts to the number of stocks (about 2 min per stock). Old index symbols are migrated to ETFs (`^GSPC` → `SPY`, `^IXIC` → `QQQ`, `^DJI` → `DIA`)
- Web panel: suggestions while typing when searching for stocks (name or symbol, Twelve Data search plus a built-in list) and cryptocurrencies (CoinGecko); company names are saved and shown on the device
- New *Data sources and licences* section in the web panel and the README

## 2.11.0
- **Set up over a USB cable**: open https://tomaszk00.github.io/Lumen-Desk/usb/ in Chrome or Edge, click *Connect* and pick the device's port. The same web panel as over Wi-Fi opens and every setting works, including Wi-Fi, backup and restore, photos and firmware upload, even when the device is not on a network
- How it works: the page tunnels the panel's HTTP requests over the serial port (Web Serial); the device passes them to its own web server at 127.0.0.1. Both USB-C ports are supported (native USB is much faster than the CH340 port at 115200 baud); log lines on the port are ignored
- The page reconnects by itself after the device restarts; the screenshot link in Tools is now a normal download

## 2.10.0
- **Updates from GitHub**: the device checks the latest release a minute after start and then every 6 hours. When a newer version is out, it shows a prompt with the release notes (*Install* / *Later*, reminder after 24 h; never at night). Also in the web panel (*Tools → Update from GitHub*, plus a banner at the top) and in the System screen settings
- Downloads use verified HTTPS (ESP-IDF certificate bundle) and the file is checked against the SHA-256 digest published by GitHub before it is installed; settings are kept and the device restarts by itself
- Menu, screen settings and the alarm editor close after 10 s without a touch
- Release workflow: fails if the tag does not match `FW_VERSION`, and keeps your own release notes (flashing info is appended)

## 2.9.0
- One clock screen: choose **digital** or **analog dial** in the clock settings (menu → hold the Clock icon) or in the web panel; a setup that used only the analog clock switches to the dial automatically
- New **Alarms** screen in place of the analog clock: up to 5 alarms, each ringing every day, on chosen weekdays or once (a one-time alarm turns itself off after ringing, optionally on a set date from the web panel); shows the next alarm and how long until it
- On-device alarm editor: hour and minute −/+, mode, weekday chips, delete
- Web panel: a new Alarms section (on/off, time, mode, weekdays, date for one-time alarms, optional name); the old single alarm is migrated automatically
- The ringing screen shows the alarm's name; settings with more than four rows get page arrows

## 2.8.1
- Menu: the brightness slider is removed (brightness is now under Display), and the icon grid uses the freed space

## 2.8.0
- Menu: two new tiles, **Display** and **Sound**, with general settings on the device (tap or hold to open; swipe or use the arrows for the next page)
- Display: brightness, colour theme, transitions, rotate 180°, night mode on/off, night start and end, night brightness
- Sound: volume, sound style, touch sound, hourly chime, alarm on/off, alarm time and days
- New setting controls: sliders and −/+ steppers for times; the System screen settings now hold only the hotspot option

## 2.7.1
- Simple sound style: one frequency change per note using `ledc_set_freq` instead of re-configuring the LEDC timer every millisecond, which caused crackles; no more pitch glides
- Touch sound is a clear 45 ms "tock" at 1.1 kHz instead of a very short burst that sounded like a crackle
- Notes end cleanly once the pulse width gets too narrow, instead of fading into noise

## 2.7.0
- New **Sound style** setting (web panel → Sound, and on the device: hold the System icon in the menu): *Simple* (default) or *Synthesizer*
- *Simple*: the tone is generated in hardware by LEDC, as in the older versions, so it stays clean on any board, but each note now fades out (envelope updated every 1 ms by a separate task), the touch sound is a short falling "tick" and melodies sound like small bells instead of a beeping alarm
- *Synthesizer*: the sine-tone engine from 2.6, now with a higher-priority timer interrupt; on some boards its signal path picks up noise, so it is marked experimental

## 2.6.2
- Cleaner sound on the board: the output is now unipolar (it rests at zero and its average level follows the note's envelope), so the speaker line no longer sits at half supply during and after sounds, where it picked up crackles from the display and Wi-Fi
- 8-bit output with error-feedback noise shaping for a smoother tone; the output switches off ~30 ms after the last note

## 2.6.1
- Fix a quiet "busy processor" hiss between sounds: the sigma-delta output is now switched off completely in silence and the speaker pin is held low, as in older versions; it fades in for ~16 ms before a sound and out ~2 s after the last one

## 2.6.0
- New, softer sounds: a small 4-voice synthesizer (sine tones with natural decay) played through the ESP32-C5 sigma-delta modulator instead of a square-wave PWM beep
- Touch is now a short wooden "tock" instead of a beep; new start-up chime (C–E–G–C), a "ding-dong" hourly chime, a gentler notification, timer and alarm, and a soft "bump" when an action is not allowed
- Slow fade-in of the speaker output at start-up to avoid a pop; falls back to the old PWM beep if the sigma-delta peripheral is unavailable

## 2.5.1
- Fix ESP32-C5 builds by decoding photos through JPEGDEC's file callbacks instead of the unavailable `open(File&)` overload

## 2.5.0
- Menu: tap an icon to turn that screen on or off; press and hold to open the screen's own settings, with *Open screen* and *Done* buttons
- On-device settings: clock (24 h, seconds bar, weather details), weather units, items per screen, chart and refresh for crypto, stocks and currencies, photo interval and clock, Pomodoro times, and system options (animations, hotspot always on, touch sound)
- Smaller menu icons, so they no longer touch the labels; disabled screens are struck through

## 2.4.0
- Web panel: crypto, stocks and currencies share one layout (selected, popular, search, then currency, refresh, chart and items per screen in one row)
- Currencies: add any ECB currency by code, reorder the selection, and choose a 7, 30 or 90-day chart
- Service hotspot: an icon next to Wi-Fi in the status bar while it is on, and a hotspot button next to the network name on the System page
- Settings from version 1.x: the old network name `smalltv` is changed to `lumendesk` automatically

## 2.3.0
- Settings **backup and restore** (Tools → Settings backup, `GET /api/backup`, `POST /api/restore`)
- Items per screen (1–4) set **separately** for crypto, stocks and currencies, with new 2- and 3-item layouts
- Carousel: its own step interval in seconds
- System: a tappable "Service hotspot" link with its status
- Web panel: navigation in the header row, a smaller and smoother live preview
- The first-time setup page defaults to English

## 2.2.0
- New **Stocks** screen (Yahoo Finance, no key): US stocks, Warsaw (.WA), London (.L) and indices; 1D / 5D / 1M charts; shows when the market is closed
- **Carousel**: linked screens (e.g. crypto + stocks + currencies) cycle together in a loop, even with auto-rotation off
- Clock: choose which weather details to show (feels-like, humidity, wind, pressure, AQI, UV, sun, rain); more than 3 rotate
- System: the QR code fills its whole area; press and hold the Wi-Fi card to see the service hotspot details
- New hotspot screen with an explanation and an on/off button
- Menu: 5-column grid with precisely centred icons; carousel screens are marked

## 2.1.0
- New name and identity: **Lumen Desk**, with a new logo and an animated boot intro
- Full English version of the web panel and setup portal, with a language switch; the language is chosen during first setup
- New default network name `LumenDesk-XXXX` and host `lumendesk.local`

## 2.0.0
- New anti-aliased graphics engine: Inter typeface, vector shapes, gradients, glows
- Lucide icons, colour vector weather icons, currency flags, coin badges
- Page slide and cross-fade transitions, a smooth second hand and seconds bar, a pulsing alarm
- All screens redesigned; 6 themes
- Adaptive frame rate

## 1.2.0
- Crypto and currency tickers: up to 8 items, single-item or list view, coin search, refresh intervals, 24 h / 7 d charts

## 1.1.0
- Service hotspot for networks with client isolation

## 1.0.0
- First release: 12 pages, web panel, REST API, OTA, photo album, alarm, night mode
