# Hardware – RockBase NM-CYD-C5

<img src="images/board.jpg" width="420" alt="NM-CYD-C5">

| Part | Details |
|---|---|
| MCU | ESP32-C5 (single-core RISC-V, 240 MHz, no FPU) |
| Wireless | Wi-Fi 6 at 2.4 + 5 GHz, Bluetooth LE 5 |
| Memory | 16 MB flash, 8 MB PSRAM |
| Display | 2.8" 320×240 ST7789 (SPI), no colour inversion, RGB order |
| Touch | XPT2046 resistive panel (shared SPI bus, polled) |
| Storage | microSD slot (SPI) |
| Audio | SC8002B amplifier, 2-pin `SPEAK` connector (JST 1.25 mm) |
| LED | WS2812 RGB |
| USB | 2× USB-C: native USB (Serial/JTAG) and CH340 |

## Pins

| Function | GPIO |
|---|---|
| SPI SCK / MOSI / MISO | 6 / 7 / 2 |
| TFT CS / DC / backlight | 23 / 24 / 25 |
| Touch CS | 1 |
| SD CS | 10 |
| WS2812 LED | 27 |
| Speaker (PWM) | 26 |
| BOOT button | 0 |

## Memory layout (16 MB)

| Partition | Size | Purpose |
|---|---|---|
| app0 / app1 | 3 MB each | firmware + OTA slot |
| spiffs (LittleFS) | ~9.9 MB | settings and photos |
| coredump | 64 kB | crash dumps |

## Notes

- The display runs at a 40 MHz SPI clock. If you see image noise, lower it to 20 MHz with `-DTFT_SPI_HZ=20000000`.
- Without an FPU, the graphics engine keeps anti-aliasing math to the edges of shapes. The frame rate adapts automatically if a screen takes longer to draw.
- **Speaker:** the amplifier is already on the board, so no extra amplifier module is needed. Plug a small 8 Ω, 0.5–2 W speaker straight into `SPEAK` (2-pin, 1.25 mm pitch, sold as "MX1.25 2P" / "JST 1.25"). Polarity doesn't matter.
- The SC8002B output is bridged (BTL): **never connect either speaker wire to GND**, and don't use it as a line output for headphones or another amplifier.
