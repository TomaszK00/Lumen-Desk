# Lumen Desk – REST API

All endpoints use plain HTTP on port 80 at `http://lumendesk.local` or the device IP. In service-hotspot mode, use `http://192.168.4.1`.

## Notifications

`GET|POST /api/notify`

| Parameter | Description |
|---|---|
| `title` | Title (required if `text` is empty) |
| `text` | Message body |
| `color` | Accent colour as hex, e.g. `00ff00` |
| `beep` | `0` disables the sound (default `1`) |
| `sec` | Display time in seconds, 2–3600 (default 15) |

A JSON body (`{"title":"…","text":"…"}`) is also accepted. Query parameters still apply for `color`, `beep` and `sec`.

```bash
curl "http://lumendesk.local/api/notify?title=Door&text=Someone%20is%20at%20the%20door&color=f59e0b"
```

## Pages

`GET /api/page?go=next|prev|<index>`

| Index | Page | Index | Page |
|---|---|---|---|
| 0 | Clock | 6 | Photo album |
| 1 | Alarms | 7 | Countdown |
| 2 | Weather | 8 | PC monitor |
| 3 | Forecast | 9 | Timer / Pomodoro |
| 4 | Crypto | 10 | Wi-Fi scanner |
| 5 | Exchange rates | 11 | System |
| | | 12 | Stocks |

## PC monitor

`POST /api/pc` with a JSON body:

```json
{"name":"My-PC","cpu":37,"ram":62,"ramUsed":19.8,"ramTotal":32,"gpu":88,"cpuT":61,"gpuT":72,"disk":55,"down":2350,"up":140}
```

`down` and `up` are in kB/s. GPU, temperatures and disk are optional. See `tools/pc_monitor.py`.

## Device

| Endpoint | Description |
|---|---|
| `GET /api/status` | Firmware version, IP, Wi-Fi, memory, uptime, current page |
| `GET /api/backup` | Download all settings as JSON (includes Wi-Fi passwords) |
| `POST /api/restore` | Restore settings from a backup JSON and restart |
| `GET /api/config` | Settings (passwords masked) |
| `POST /api/config` | Update settings (JSON, partial updates allowed) |
| `GET /api/scan` | Nearby Wi-Fi networks |
| `GET /api/screenshot.bmp` | Current screen as a 320×240 BMP |
| `GET /api/refresh?what=crypto\|fx\|stocks` | Refresh data now (all data if `what` is omitted) |
| `GET /api/hotspot?on=1\|0` | Service hotspot on or off |
| `GET /api/alarm/stop` | Stop a ringing alarm |
| `GET /api/update/check` | Ask GitHub for the latest release now; returns `current`, `latest`, `avail`, `notes`, `code` |
| *(USB)* | Every endpoint is also reachable over the serial port: send `@LDQ <id> <METHOD> <path> <len> <content-type|->` + newline, then the body in base64 on one line if `len` > 0; the reply is `@LDR <id> <status> <content-type> <len>` + newline + body in base64. See `src/usbcfg.cpp` and `docs/usb/index.html`. Serial-only paths: `/api/usb/ping` (heartbeat, keeps USB mode on) and `/api/usb/end` (ends the session and restarts the device). `GET /api/status` reports `usb: true` while USB mode is on. The config holds `locs` – up to 6 saved locations `[{n, a, o}]` (name, latitude, longitude) – and `clockCardSec` (1–120) |
| `POST /api/update/install` | Download and install the available update (progress on the device screen, then restart) |
| `POST /api/calibrate` | Start touch calibration |
| `POST /api/reboot` | Restart |
| `POST /api/reset` | Factory reset (photos are kept) |
| `POST /update` | OTA firmware upload (multipart, field `fw`) |
| `GET /api/photos`, `POST /api/photo?dest=fs\|sd`, `DELETE /api/photo?p=…` | Photo management |
