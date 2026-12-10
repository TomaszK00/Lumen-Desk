<p align="center">
  <img src="docs/images/banner.png" alt="Lumen Desk" width="100%">
</p>

<p align="center">
  <b>Piękny, otwartoźródłowy wyświetlacz biurkowy dla płytki ESP32-C5 z ekranem dotykowym 2,8".</b><br>
  Zegar · Pogoda · Prognoza · Kryptowaluty · Spółki · Kursy walut · Monitor PC · Minutnik · Album zdjęć
</p>

<p align="center"><a href="README.md">English version</a></p>

<p align="center">
  <img src="docs/images/pl/demo.gif" alt="Lumen Desk – demo" width="560">
</p>

## ✨ Najważniejsze cechy

- **Dopracowany wygląd**: wygładzane czcionki (Inter, z polskimi znakami), wektorowe kształty, gradienty i poświaty, wszystko rysowane na ESP32-C5 w buforze ramki w PSRAM.
- **Płynne animacje**: przesuwanie stron, przenikanie, animowane intro przy starcie, płynna wskazówka sekundowa i pulsujący budzik.
- **13 ekranów**:
  - zegar cyfrowy albo tarcza analogowa (wybór w ustawieniach zegara),
  - do 5 alarmów: codziennie, w wybrane dni tygodnia albo jednorazowo,
  - pogoda z jakością powietrza oraz prognoza na 24 h i 5 dni,
  - kryptowaluty, **spółki giełdowe** (USA, GPW, Londyn, indeksy) i kursy walut z wykresami,
  - monitor PC,
  - odliczanie,
  - minutnik, stoper i Pomodoro,
  - skaner Wi-Fi, informacje o systemie i album zdjęć.
- **Karuzela**: powiąż ekrany (np. krypto, spółki i waluty), a będą się przewijać razem w kółko.
- **Zegar z wyborem informacji o pogodzie**: odczuwalna, wilgotność, wiatr, ciśnienie, AQI, UV, wschód/zachód, szansa opadów.
- **Dane z jasnymi licencjami**: pogoda z MET Norway (CC BY 4.0, wolno też komercyjnie), kryptowaluty z CoinGecko API, spółki z USA z Twelve Data (własny darmowy klucz), kursy walut z EBC (przez Frankfurter). Jakość powietrza z Open-Meteo/CAMS można wyłączyć. Szczegóły w panelu: *Narzędzia → Źródła danych i licencje*.
- **Dwupasmowe Wi-Fi 6** (2.4 i 5 GHz). Wbudowany **hotspot serwisowy** pozwala dostać się do panelu w sieciach firmowych i hotelowych, które izolują urządzenia od siebie.
- **Panel WWW** po polsku i angielsku: ustawienia, podgląd ekranu na żywo, wgrywanie zdjęć, aktualizacja OTA, kopia zapasowa i przywracanie ustawień.
- **Alarmy**: do 5, każdy codziennie, w wybrane dni tygodnia albo jednorazowo, z nazwą i odliczaniem „następny za…”. Ustawisz je na urządzeniu i w panelu WWW.
- **Ustawienia na urządzeniu**: dotknięcie ikony w menu włącza lub wyłącza ekran, przytrzymanie otwiera jego ustawienia; osobne kafelki **Ekran** (jasność, motyw, tryb nocny i jego godziny) i **Dźwięk** (głośność, rodzaj dźwięków, dźwięk dotyku, sygnał co godzinę).
- **Przyjemne dźwięki**: łagodne, wygasające tony zamiast pisku: krótkie „tuk” przy dotyku, dzwonek na start i o pełnej godzinie. Opcjonalnie tryb *Syntezator* z sinusowymi dzwonkami.
- **API REST** do powiadomień i sterowania (np. z Home Assistant) oraz skrypt monitora PC.

<p align="center"><img src="docs/images/pl/screens.png" width="90%" alt="Ekrany"></p>

<p align="center">
  <img src="docs/images/pl/alarms.png" width="30%" alt="Alarmy">
  <img src="docs/images/pl/alarm-edit.png" width="30%" alt="Edycja alarmu">
  <img src="docs/images/pl/menu.png" width="30%" alt="Menu"><br>
  <img src="docs/images/pl/display-settings.png" width="30%" alt="Ustawienia ekranu">
  <img src="docs/images/pl/sound-settings.png" width="30%" alt="Ustawienia dźwięku">
  <img src="docs/images/pl/screen-settings.png" width="30%" alt="Ustawienia kryptowalut">
</p>

## 🚀 Instalacja

1. Pobierz `lumen-desk-full-0x0.bin` ze strony [Releases](../../releases).
2. Otwórz **https://espressif.github.io/esptool-js/** w Chrome lub Edge i podłącz płytkę kablem USB-C.
3. Kliknij **Connect**. Jeśli to nie zadziała: przytrzymaj **BOOT**, naciśnij **RST**, puść BOOT i spróbuj ponownie.
4. Wpisz **Flash Address** `0x0`, wybierz plik i kliknij **Program**. Na koniec naciśnij **RST**.

Z wiersza poleceń:

```bash
pip install esptool
esptool --chip esp32c5 --port COM5 write-flash 0x0 lumen-desk-full-0x0.bin
```

Ze źródeł: VS Code + PlatformIO, otwórz folder i kliknij **Upload**.

Kolejne wersje wgrasz bez kabla: w panelu WWW wejdź w **Narzędzia → Aktualizacja (OTA)** i wybierz plik `lumen-desk-ota.bin`.

## 🛠 Pierwsze uruchomienie

1. **Kalibracja dotyku**: dotknij 4 celów.
2. **Wi-Fi**: na ekranie pojawi się sieć `LumenDesk-XXXX` i kod QR. Połącz z nią telefon, otwórz `http://192.168.4.1`, wybierz język i swoją sieć.
3. **Panel**: `http://lumendesk.local` (adres IP jest też na stronie *System*, razem z kodem QR).

## 👆 Obsługa

| Gest | Działanie |
|---|---|
| Przesunięcie w lewo/prawo lub dotknięcie krawędzi | następna/poprzednia strona |
| Przytrzymanie (~1 s) | menu: ekrany, ustawienia Ekranu i Dźwięku, auto-przełączanie, hotspot |
| W menu: dotknięcie / przytrzymanie ikony | włączenie/wyłączenie ekranu / jego ustawienia |
| W menu: kafelki Ekran / Dźwięk | jasność, motyw, tryb nocny, głośność, dźwięki |
| Dotknięcie środka | akcja strony (następna pozycja, zdjęcie, odświeżenie) |
| Na ekranie *Alarmy*: dotknięcie alarmu / przełącznika | edycja / włączenie lub wyłączenie |
| **BOOT** krótko / długo | następna strona / menu |
| **BOOT** przy włączaniu | kalibracja dotyku |

## 🔌 Konfiguracja przez kabel USB

Nie masz pod ręką Wi-Fi albo urządzenie nie łączy się z siecią? Podłącz je kablem USB-C do komputera, otwórz w Chrome lub Edge **https://tomaszk00.github.io/Lumen-Desk/usb/** i kliknij *Connect to the device* (strona jest po angielsku). Otworzy się ten sam panel co przez Wi-Fi, ze wszystkimi ustawieniami (także sieci Wi-Fi, kopii zapasowej, zdjęć i aktualizacji). Strona jest też w repozytorium (`docs/usb/index.html`) i działa po otwarciu z dysku. Szybsze jest złącze z natywnym USB.

W czasie połączenia urządzenie wstrzymuje pobieranie danych i animacje i pokazuje ekran „Połączono przez USB”. Po kliknięciu **Zapisz i rozłącz USB** w nagłówku panelu (albo zamknięciu strony) zapisuje ustawienia i uruchamia się ponownie.

## ⬇ Aktualizacje

Od wersji 2.10.0 Lumen Desk sam sprawdza na GitHubie, czy jest nowa wersja (minutę po starcie i potem co 6 godzin). Gdy jest, pokazuje na ekranie opis zmian i pyta: **Zainstaluj** albo **Później** (przypomni po dobie, nigdy w nocy). To samo znajdziesz w panelu www: **Narzędzia → Aktualizacja z GitHuba**. Plik jest pobierany po HTTPS z weryfikacją certyfikatu i sprawdzany sumą SHA-256, a ustawienia zostają.

## 🏢 Sieć firmowa lub hotelowa

Jeśli panel nie otwiera się pod adresem IP, przytrzymaj palec na ekranie i w menu kliknij **Hotspot** (albo przytrzymaj kartę Wi-Fi na stronie *System*). Połącz telefon z siecią `LumenDesk-XXXX` (hasło i kod QR są na ekranie) i otwórz `http://192.168.4.1`. Lumen Desk przez cały czas korzysta z internetu przez firmowe Wi-Fi.

## 🔌 Home Assistant

```yaml
rest_command:
  lumen_notify:
    url: "http://lumendesk.local/api/notify?color={{ color | default('38bdf8') }}"
    method: POST
    content_type: "application/json"
    payload: '{"title": "{{ title }}", "text": "{{ message }}"}'
```

## 🔊 Głośnik

Wzmacniacz audio (SC8002B) jest już na płytce, więc **nie potrzeba żadnego dodatkowego modułu**. Wystarczy podłączyć mały głośniczek 8 Ω (0,5–2 W) bezpośrednio do złącza **SPEAK** (2 piny, raster 1,25 mm, w sklepach jako „MX1.25 2P” lub „JST 1.25”). Biegunowość nie ma znaczenia. Wyjście jest mostkowe, więc **nie łącz żadnego przewodu głośnika z masą (GND)**.

Pełne API jest opisane w pliku [docs/API.md](docs/API.md), a sprzęt i piny w [docs/HARDWARE.md](docs/HARDWARE.md).

## 📄 Licencja

[MIT](LICENSE). Czcionki i biblioteki mają własne licencje, opisane w [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
