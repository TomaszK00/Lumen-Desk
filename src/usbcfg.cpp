/*
 * Konfiguracja przez kabel USB (Web Serial).
 *
 * Strona https://tomaszk00.github.io/Lumen-Desk/usb/ (albo plik docs/usb/index.html otwarty lokalnie)
 * łączy się z urządzeniem przez port szeregowy w Chrome/Edge i wysyła zapytania HTTP „tunelem”:
 *
 *   komputer → urządzenie:  @LDQ <id> <metoda> <ścieżka> <długość> <content-type|-> <części>\n
 *                           <część 1 w base64>\n  …  <część N w base64>\n   (gdy długość > 0)
 *   urządzenie → komputer:  @LDK <id> <k>\n  po każdej części – komputer wysyła następną dopiero
 *                           po potwierdzeniu, więc bufor odbiorczy USB nigdy się nie przepełnia
 *                           (bez pola <części>: stara wersja – cała treść w jednej linii, bez potwierdzeń)
 *   urządzenie → komputer:  @LDR <id> <status> <content-type> <długość>\n
 *                           <odpowiedź w base64>\n
 *
 * Urządzenie przekazuje zapytanie do własnego serwera WWW pod 127.0.0.1, więc przez USB działa
 * dokładnie ten sam panel i to samo API co przez Wi-Fi – także bez połączenia z siecią.
 * Inne linie (logi) są ignorowane po obu stronach.
 */
#include "app.h"
#include <HTTPClient.h>
#include <mbedtls/base64.h>
#include <freertos/idf_additions.h>

volatile uint32_t usbSessionAt = 0;
volatile bool usbRestartReq = false;
// strona USB wysyła sygnał życia co 2 s (/api/usb/ping), panel dodatkowo pyta o stan co 5 s
bool usbSessionActive() {
  uint32_t at = usbSessionAt;  // jeden odczyt – zadanie mostu może go zmienić w trakcie
  return at && (int32_t)(millis() - at) < 10000;
}
static inline void usbMark() {
  if (!usbSessionActive()) needRedraw = true;  // pokaż ekran USB od razu
  usbSessionAt = millis() | 1;
}

static const size_t MAX_LINE = 4 * 1024 * 1024;  // do ~3 MB danych (np. plik aktualizacji)

// bufor rosnący w PSRAM
struct Buf {
  uint8_t *p = nullptr;
  size_t n = 0, cap = 0;
  bool reserve(size_t need) {
    if (need <= cap) return true;
    size_t nc = max<size_t>(need, cap ? cap * 2 : 1024);
    uint8_t *q = (uint8_t *)(p ? ps_realloc(p, nc) : ps_malloc(nc));
    if (!q) return false;
    p = q, cap = nc;
    return true;
  }
  bool add(const uint8_t *d, size_t k) {
    if (!reserve(n + k)) return false;
    memcpy(p + n, d, k);
    n += k;
    return true;
  }
  void clear() { n = 0; }
  void release() {
    free(p);
    p = nullptr, n = cap = 0;
  }
};

// strumień zapisujący odpowiedź HTTP do bufora (HTTPClient sam rozkoduje „chunked”)
class BufStream : public Stream {
 public:
  Buf &b;
  explicit BufStream(Buf &x) : b(x) {}
  size_t write(uint8_t c) override { return b.add(&c, 1) ? 1 : 0; }
  size_t write(const uint8_t *d, size_t k) override { return b.add(d, k) ? k : 0; }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
};

struct Port {
  Stream *s;
  Buf line, body;
  bool wantBody = false, overflow = false, acks = false;
  String id, method, path, ctype;
  size_t bodyLen = 0;
  int parts = 1, got = 0;
};

static void respond(Port &P, const String &id, int status, const String &ctype, const uint8_t *body, size_t len) {
  size_t b64 = 0;
  mbedtls_base64_encode(nullptr, 0, &b64, body, len);
  char hdr[200];
  int h = snprintf(hdr, sizeof hdr, "\n@LDR %s %d %s %u\n", id.c_str(), status, ctype.length() ? ctype.c_str() : "-", (unsigned)len);
  Buf out;
  if (!out.reserve(h + b64 + 2)) {
    P.s->printf("\n@LDR %s 507 - 0\n\n", id.c_str());
    return;
  }
  memcpy(out.p, hdr, h);
  size_t w = 0;
  mbedtls_base64_encode(out.p + h, b64 + 1, &w, body, len);
  out.p[h + w] = '\n';
  out.n = h + w + 1;
  // jednym zapisem, żeby logi z innych zadań nie wpadły w środek ramki
  size_t done = 0;
  uint32_t lastProgress = millis();
  while (done < out.n && millis() - lastProgress < 3000) {  // 3 s bez postępu = komputer już nie odbiera
    size_t k = P.s->write(out.p + done, min<size_t>(out.n - done, 4096));
    if (k) done += k, lastProgress = millis();
    else vTaskDelay(2);
  }
  out.release();
}

static void execute(Port &P, const uint8_t *body, size_t len) {
  String path = P.path;
  if (!path.startsWith("/")) path = "/" + path;
  if (path == "/" || path.startsWith("/?")) path = "/?full=1";  // przez USB zawsze pełny panel
  HTTPClient http;
  http.setTimeout(30000);
  http.setReuse(false);
  if (!http.begin(String("http://127.0.0.1") + path)) {
    respond(P, P.id, 502, "text/plain", (const uint8_t *)"bridge", 6);
    return;
  }
  const char *keys[] = {"Content-Type", "Content-Disposition"};
  http.collectHeaders(keys, 2);
  if (P.ctype.length() && P.ctype != "-") http.addHeader("Content-Type", P.ctype);
  int code = http.sendRequest(P.method.c_str(), (uint8_t *)body, len);
  if (code <= 0) {
    String e = http.errorToString(code);
    http.end();
    respond(P, P.id, 502, "text/plain", (const uint8_t *)e.c_str(), e.length());
    return;
  }
  Buf resp;
  BufStream bs(resp);
  int sz = http.getSize();
  if (sz > 0) resp.reserve(sz);
  http.writeToStream(&bs);
  String ct = http.header("Content-Type");
  ct.replace(" ", "");
  http.end();
  respond(P, P.id, code, ct, resp.p ? resp.p : (const uint8_t *)"", resp.n);
  resp.release();
}

static void handleLine(Port &P) {
  Buf &L = P.line;
  // zdejmij \r i ewentualne śmieci przed znacznikiem
  while (L.n && (L.p[L.n - 1] == '\r' || L.p[L.n - 1] == ' ')) L.n--;
  if (P.wantBody) {
    size_t outLen = 0;
    Buf &body = P.body;
    if (!body.reserve(body.n + L.n * 3 / 4 + 4) ||
        mbedtls_base64_decode(body.p + body.n, body.cap - body.n, &outLen, L.p, L.n) != 0) {
      P.wantBody = false;
      respond(P, P.id, 400, "text/plain", (const uint8_t *)"base64", 6);
      body.release();
      return;
    }
    body.n += outLen;
    P.got++;
    if (P.acks) P.s->printf("\n@LDK %s %d\n", P.id.c_str(), P.got);
    usbMark();
    if (P.got < P.parts) return;  // czekamy na kolejną część
    P.wantBody = false;
    if (body.n != P.bodyLen) {  // coś zginęło po drodze – komputer powtórzy zapytanie
      respond(P, P.id, 400, "text/plain", (const uint8_t *)"length", 6);
      body.release();
      return;
    }
    execute(P, body.p, body.n);
    body.release();
    return;
  }
  if (L.n < 6) return;
  if (!L.reserve(L.n + 1)) return;
  L.p[L.n] = 0;
  const char *s = strstr((const char *)L.p, "@LDQ ");
  if (!s) return;  // zwykła linia – pomijamy
  char id[24], method[12], path[512], ctype[128] = "";
  unsigned len = 0;
  int parts = 0;
  int nf = sscanf(s, "@LDQ %23s %11s %511s %u %127s %d", id, method, path, &len, ctype, &parts);
  if (nf < 4) return;
  P.id = id, P.method = method, P.path = path, P.bodyLen = len;
  P.ctype = (strlen(ctype) && strcmp(ctype, "-")) ? ctype : "";
  P.acks = nf >= 6 && parts > 0;
  P.parts = P.acks ? parts : 1;
  P.got = 0;
  P.body.clear();
  usbMark();
  if (P.path == "/api/usb/ping") {  // sygnał życia strony USB – utrzymuje tryb USB
    respond(P, P.id, 200, "text/plain", (const uint8_t *)"OK", 2);
    return;
  }
  if (P.path == "/api/usb/end") {  // strona zamyka połączenie – wracamy od razu do normalnej pracy
    respond(P, P.id, 200, "text/plain", (const uint8_t *)"OK", 2);
    usbRestartReq = true;  // urządzenie uruchomi się ponownie z zapisanymi ustawieniami
    return;
  }
  if (len > 0) P.wantBody = true;
  else execute(P, nullptr, 0);
}

static void bridgeTask(void *) {
  static Port ports[2];
  ports[0].s = &Serial;   // natywne USB (USB-Serial/JTAG)
  ports[1].s = &Serial0;  // złącze USB z konwerterem CH340
  uint8_t chunk[512];
  for (;;) {
    bool idle = true;
    for (Port &P : ports) {
      int av = P.s->available();
      while (av > 0) {
        idle = false;
        int n = P.s->readBytes(chunk, min(av, (int)sizeof chunk));
        if (n <= 0) break;
        int st = 0;
        for (int i = 0; i < n; i++) {
          if (chunk[i] != '\n') continue;
          if (!P.overflow) P.line.add(chunk + st, i - st);
          if (!P.overflow) handleLine(P);
          P.overflow = false;
          P.line.clear();
          if (P.line.cap > 65536 && !P.wantBody) P.line.release();  // oddaj duży bufor po wysyłce pliku
          st = i + 1;
        }
        if (st < n && !P.overflow) {
          if (P.line.n + (n - st) > MAX_LINE || !P.line.add(chunk + st, n - st)) P.overflow = true, P.wantBody = false;
        }
        av = P.s->available();
        vTaskDelay(1);  // nie zagładzaj innych zadań przy ciągłym strumieniu (np. zakłócenia na linii UART)
      }
    }
    if (idle) vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void usbConfigBegin() {
  // komputer wysyła kolejną część (~4 kB) dopiero po potwierdzeniu, więc 6 kB bufora wystarcza
  Serial0.setRxBufferSize(6144);
  Serial0.begin(115200);
  Serial.setRxBufferSize(6144);
  // priorytet jak pętla główna – most nie może zagłodzić rysowania ekranu
  // stos mostu w PSRAM – most nie zapisuje do pamięci flash, a pamięć wewnętrzna jest potrzebna dla Wi-Fi i TLS
  if (xTaskCreateWithCaps(bridgeTask, "usbcfg", 8192, nullptr, 1, nullptr, MALLOC_CAP_SPIRAM) != pdPASS)
    xTaskCreate(bridgeTask, "usbcfg", 8192, nullptr, 1, nullptr);
}
