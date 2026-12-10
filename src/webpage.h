#pragma once
// Interfejs WWW (jedna strona, bez zewnętrznych zależności)
static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pl"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Lumen Desk</title><link rel="icon" href="data:image/svg+xml,%3Csvg xmlns=%27http://www.w3.org/2000/svg%27 viewBox=%270 0 32 32%27%3E%3Cdefs%3E%3ClinearGradient id=%27g%27 x1=%270%27 y1=%270%27 x2=%271%27 y2=%271%27%3E%3Cstop offset=%270%27 stop-color=%27%2338bdf8%27/%3E%3Cstop offset=%271%27 stop-color=%27%23a78bfa%27/%3E%3C/linearGradient%3E%3C/defs%3E%3Crect width=%2732%27 height=%2732%27 rx=%2710%27 fill=%27url(%23g)%27/%3E%3Ccircle cx=%2716%27 cy=%2716%27 r=%277%27 fill=%27none%27 stroke=%27white%27 stroke-width=%272.5%27/%3E%3Ccircle cx=%2716%27 cy=%2716%27 r=%272.4%27 fill=%27white%27/%3E%3C/svg%3E">
<style>
:root{--bg:#0d1117;--card:#161b22;--card2:#21262d;--tx:#e6edf3;--dim:#8b949e;--ac:#00c8ff;--ok:#3fdc78;--bad:#ff5a5a}
*{box-sizing:border-box}body{margin:0;font-family:system-ui,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--tx)}
header{display:flex;align-items:center;gap:12px;padding:10px 18px;flex-wrap:wrap;background:var(--card);border-bottom:1px solid #30363d;position:sticky;top:0;z-index:5}
header h1{font-size:18px;margin:0;display:flex;align-items:center;white-space:nowrap}.logo{display:inline-block;width:24px;height:24px;border-radius:8px;background:linear-gradient(135deg,#38bdf8,#a78bfa);position:relative;margin-right:10px;box-shadow:0 0 16px #38bdf866}.logo:after{content:"";position:absolute;inset:6px;border-radius:50%;border:2px solid #fff;box-shadow:0 0 8px #fff}.logo:before{content:"";position:absolute;left:10px;top:10px;width:4px;height:4px;border-radius:50%;background:#fff}header .st{margin-left:auto;font-size:12px;color:var(--dim);text-align:right}
nav{display:flex;gap:4px;margin:0 auto;overflow-x:auto}header .st{margin-left:0}@media(max-width:900px){nav{order:5;width:100%;justify-content:flex-start;margin:0;-webkit-overflow-scrolling:touch;scrollbar-width:none}nav{gap:0}nav button{padding:7px 6px;font-size:13px}header .st{margin-left:auto}}
nav button{background:none;border:0;color:var(--dim);padding:8px 10px;border-radius:8px;font-size:14px;cursor:pointer;white-space:nowrap}
nav button.on{background:var(--card2);color:var(--tx)}
main{max-width:860px;margin:0 auto;padding:16px}
.sec{display:none}.sec.on{display:block}
.box{background:var(--card);border:1px solid #30363d;border-radius:12px;padding:16px;margin-bottom:14px}
.box h2{font-size:15px;margin:0 0 12px;color:var(--ac)}
label{display:block;font-size:13px;color:var(--dim);margin:10px 0 4px}
input,select{width:100%;padding:9px 10px;border-radius:8px;border:1px solid #30363d;background:var(--bg);color:var(--tx);font-size:14px}
input[type=checkbox]{width:auto;margin-right:8px;transform:scale(1.2)}
input[type=range]{padding:0}
.ck{display:flex;align-items:center;color:var(--tx);font-size:14px;margin:8px 0}
.g2{display:grid;grid-template-columns:1fr 1fr;gap:0 14px}.g4{display:grid;grid-template-columns:repeat(4,1fr);gap:0 12px}.g3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:0 14px}
@media(max-width:560px){.g2,.g3{grid-template-columns:1fr}.g4{grid-template-columns:1fr 1fr}}
.btn{background:var(--ac);color:#001018;border:0;border-radius:8px;padding:10px 16px;font-weight:600;cursor:pointer;font-size:14px;margin:4px 4px 0 0}
.btn.sec2{background:var(--card2);color:var(--tx)}.btn.red{background:var(--bad);color:#fff}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
#shot{width:100%;max-width:400px;aspect-ratio:4/3;image-rendering:auto;box-shadow:0 8px 30px #0008;border-radius:10px;background:#000;display:block;margin:0 auto 10px}
.pgs{display:grid;grid-template-columns:repeat(auto-fill,minmax(170px,1fr));gap:4px}
.ph{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:10px}
.ph div{background:var(--card2);border-radius:8px;overflow:hidden;font-size:11px;color:var(--dim)}
.ph img{width:100%;display:block;aspect-ratio:4/3;object-fit:cover}.ph span{display:flex;justify-content:space-between;padding:6px}
.ph a{color:var(--bad);cursor:pointer}
.kv{display:grid;grid-template-columns:auto 1fr;gap:6px 14px;font-size:14px}.kv b{color:var(--dim);font-weight:400}
#toast{position:fixed;bottom:20px;left:50%;transform:translateX(-50%);background:var(--ok);color:#002;padding:10px 18px;border-radius:10px;font-weight:600;display:none;z-index:9}
.chips{display:flex;flex-wrap:wrap;gap:6px}.chip{background:var(--card2);border:1px solid #30363d;border-radius:16px;padding:5px 11px;font-size:13px;cursor:pointer;user-select:none}.chip.on{background:var(--ac);color:#001018;border-color:var(--ac)}.chip b{margin-left:6px}
small a,.kv a{color:var(--ac)}.res div{padding:8px;border-radius:6px;cursor:pointer}.locs{display:grid;gap:6px}.loc{display:flex;align-items:center;gap:10px;padding:8px 10px;border:1px solid var(--card2);border-radius:10px;cursor:pointer}.loc:hover{background:var(--card2)}.loc.on{border-color:var(--ac)}.loc b{flex:1}.loc small{color:var(--dim)}.loc .x{background:none;border:0;color:var(--dim);font-size:16px;cursor:pointer;padding:2px 6px}.loc .x:hover{color:var(--bad)}.res div:hover{background:var(--card2)}
small{color:var(--dim)}code{background:var(--card2);padding:2px 5px;border-radius:4px;font-size:12px}
.prog{height:8px;background:var(--card2);border-radius:4px;overflow:hidden;margin-top:8px}.prog i{display:block;height:100%;width:0;background:var(--ac)}
</style></head><body>
<header><h1><span class="logo"></span>Lumen Desk</h1><nav id="nav"><button data-s="home" class="on">Podgląd</button><button data-s="clk">Zegar</button><button data-s="wx">Pogoda</button><button data-s="cr">Krypto</button><button data-s="stk">Akcje</button><button data-s="fxs">Waluty</button><button data-s="photo">Zdjęcia</button><button data-s="set">Ustawienia</button><button data-s="tools">Narzędzia</button></nav><div class="st" id="hst">…</div><button id="langBtn" class="btn sec2" style="margin:0 0 0 8px;padding:6px 10px" onclick="setLang()">EN</button></header>
<div id="updBanner" style="display:none;background:var(--ac);color:#04121f;padding:8px 14px;border-radius:10px;margin:10px auto 0;max-width:980px;font-weight:600;cursor:pointer" onclick="document.querySelector('nav button[data-s=tools]').click()">⬇ <span data-i>Dostępna nowa wersja</span> <b></b> – <span data-i>kliknij, aby zobaczyć</span></div>
<main>
<section class="sec on" id="home">
 <div class="box"><img id="shot" alt="ekran"><div class="row" style="justify-content:center">
  <button class="btn sec2" onclick="api('/api/page?go=prev')">◀ Poprzednia</button>
  <select id="goPage" style="width:auto" onchange="api('/api/page?go='+this.value)"></select>
  <button class="btn sec2" onclick="api('/api/page?go=next')">Następna ▶</button>
  <label class="ck" style="margin-left:10px"><input type="checkbox" id="live" checked>na żywo</label></div></div>
 <div class="box"><h2>Stan urządzenia</h2><div class="kv" id="stat"></div></div>
 <div class="box"><h2>Wyślij powiadomienie</h2>
  <div class="g2"><div><label>Tytuł</label><input id="nT" value="Cześć!"></div><div><label>Kolor</label><input id="nC" type="color" value="#00c8ff" style="height:40px"></div></div>
  <label>Treść</label><input id="nX" value="To jest testowe powiadomienie">
  <div class="row"><label class="ck"><input type="checkbox" id="nS" checked>z dźwiękiem</label><button class="btn" onclick="notify()">Wyślij</button></div>
 </div>
</section>

<section class="sec" id="clk">
<form class="cfg" onsubmit="return false">
 <div class="box"><h2>Zegar</h2>
  <div class="g2"><div><label>Wygląd zegara</label><select name="clockFace" data-n><option value="0">Cyfrowy</option><option value="1">Tarcza (analogowy)</option></select></div><div></div></div>
  <label class="ck"><input type="checkbox" name="h24">Format 24-godzinny</label>
  <label class="ck"><input type="checkbox" name="showSeconds">Pokazuj sekundy</label>
  <label>Karta pod zegarem pokazuje</label>
  <div class="row" style="gap:14px;flex-wrap:wrap"><label class="ck" style="margin:0"><input type="checkbox" class="cc" data-bit="0">Pogoda</label><label class="ck" style="margin:0"><input type="checkbox" class="cc" data-bit="1">Kryptowaluty</label><label class="ck" style="margin:0"><input type="checkbox" class="cc" data-bit="2">Spółki</label><label class="ck" style="margin:0"><input type="checkbox" class="cc" data-bit="3">Kursy walut</label></div>
  <div class="g2"><div><label>Zmiana pozycji co (s, 1–120)</label><input name="clockCardSec" type="number" min="1" max="120" step="1"></div><div></div></div>
  <small>Gdy zaznaczysz kilka, karta przewija po kolei pogodę i każdą pozycję z wybranych notowań (te same, które wybierasz w zakładkach Krypto, Akcje i Waluty).</small>
  <label style="margin-top:12px">Szczegóły pogody na karcie</label>
  <small>Wybierz, co ma się pokazywać na karcie pogody pod zegarem. Gdy wybierzesz więcej niż 3, będą się zmieniać co 4 s.</small>
  <div class="pgs" id="cinfo" style="margin-top:8px"></div></div>
 <div class="box"><h2>Alarmy</h2>
  <small>Do 5 alarmów. Każdy może dzwonić codziennie, w wybrane dni tygodnia albo jednorazowo (taki po zadzwonieniu sam się wyłącza). Na urządzeniu alarmy ustawisz na ekranie „Alarmy”.</small>
  <div id="alarms" style="margin-top:8px"></div>
  <button type="button" class="btn sec2" id="alAdd" onclick="addAlarm()">+ Dodaj alarm</button></div>
 <div class="box"><h2>Odliczanie</h2>
  <div class="g2"><div><label>Nazwa wydarzenia</label><input name="cdLabel" placeholder="Wigilia / Christmas Eve"></div><div><label>Data i godzina</label><input name="cdDate" type="datetime-local"></div></div></div>
 <div class="box"><h2>Minutnik (Pomodoro)</h2>
  <div class="g2"><div><label>Pomodoro: praca (min)</label><input name="pomoWork" type="number" min="1" max="120"></div><div><label>Pomodoro: przerwa (min)</label><input name="pomoBreak" type="number" min="1" max="60"></div></div>
  <small>Minutnik uruchamiasz na ekranie „Minutnik” na urządzeniu. Tu ustawiasz długość pracy i przerwy.</small></div>
 <div class="box" style="position:sticky;bottom:0"><button class="btn" type="button" onclick="save()">💾 Zapisz</button><small class="savest"></small></div>
</form>
</section>

<section class="sec" id="wx">
<form class="cfg" onsubmit="return false">
 <div class="box"><h2>Pogoda i lokalizacja</h2>
  <label>Szukaj miasta</label><div class="row"><input id="q" placeholder="np. Kraków" style="flex:1"><button class="btn sec2" type="button" onclick="geo()">Szukaj</button></div>
  <div class="res" id="geores"></div>
  <div class="g3"><div><label>Miasto (wyświetlana nazwa)</label><input name="city"></div><div><label>Szer. geogr.</label><input name="lat" type="number" step="0.0001"></div><div><label>Dł. geogr.</label><input name="lon" type="number" step="0.0001"></div></div>
  <h3 style="margin:16px 0 6px;font-size:15px">Moje lokalizacje (do 6)</h3>
  <div class="locs" id="locList"></div>
  <div class="row" style="margin-top:6px"><button class="btn sec2" type="button" id="locAddB" onclick="locAdd()">＋ Dodaj bieżącą do listy</button></div>
  <small>Wybierz lokalizację z listy i kliknij „Zapisz”. Na urządzeniu zmienisz ją też w ustawieniach ekranu Pogoda (przytrzymaj jego ikonę w menu).</small>
  <label class="ck"><input type="checkbox" name="fahrenheit">Stopnie Fahrenheita i mph</label>
  <div class="g2"><div><label>Źródło prognozy pogody</label><select name="wxSrc" data-n><option value="0">MET Norway (yr.no) – wolno też komercyjnie</option><option value="1">Open-Meteo – tylko użytek niekomercyjny</option></select></div><div></div></div>
  <label class="ck"><input type="checkbox" name="aqOn">Jakość powietrza (Open-Meteo / CAMS – użytek prywatny)</label>
 </div>
 <div class="box" style="position:sticky;bottom:0"><button class="btn" type="button" onclick="save()">💾 Zapisz</button><small class="savest"></small></div>
</form>
</section>

<section class="sec" id="cr">
<form class="cfg" onsubmit="return false">
 <div class="box"><h2>Kryptowaluty (CoinGecko)</h2>
  <label>Wybrane (maks. 8, kliknij ✕ aby usunąć, ◀ aby przesunąć wyżej)</label><div class="chips" id="selC"></div>
  <input type="hidden" name="coins" id="coinsF">
  <label>Popularne</label><div class="chips" id="popC"></div>
  <label>Szukaj innej</label><div class="row"><input id="cq" placeholder="np. kaspa, sui, pepe" style="flex:1" autocomplete="off" oninput="cLive()" onkeydown="if(event.key=='Enter'){event.preventDefault();csearch()}"><button class="btn sec2" type="button" onclick="csearch()">Szukaj</button></div>
  <div class="res" id="cres"></div>
  <div class="g4"><div><label>Waluta cen</label><select name="vs"><option value="usd">USD</option><option value="eur">EUR</option><option value="pln">PLN</option><option value="gbp">GBP</option><option value="chf">CHF</option><option value="btc">BTC</option></select></div>
  <div><label>Odświeżanie co</label><select name="cryptoRefresh" data-n><option value="1">1 min</option><option value="2">2 min</option><option value="5">5 min</option><option value="10">10 min</option><option value="15">15 min</option><option value="30">30 min</option><option value="60">60 min</option></select></div>
  <div><label>Wykres</label><select name="cryptoChart" data-n><option value="0">24 godziny</option><option value="1">7 dni</option></select></div>
  <div><label>Pozycji na ekranie</label><select name="cryptoPer" data-n><option value="1">1 – duży widok</option><option value="2">2</option><option value="3">3</option><option value="4">4</option></select></div></div>
  <label>Klucz CoinGecko Demo API (opcjonalny – przy odświeżaniu co 1–2 min)</label><input name="cgKey" placeholder="CG-...">
  <button class="btn sec2" type="button" onclick="api('/api/refresh?what=crypto')">🔄 Odśwież teraz</button></div>
 <div class="box" style="position:sticky;bottom:0"><button class="btn" type="button" onclick="save()">💾 Zapisz</button><small class="savest"></small></div>
</form>
</section>

<section class="sec" id="stk">
<form class="cfg" onsubmit="return false">
 <div class="box"><h2>Spółki giełdowe (Twelve Data)</h2>
  <label>Wybrane (maks. 8, kliknij ✕ aby usunąć, ◀ aby przesunąć wyżej)</label><div class="chips" id="selS"></div>
  <input type="hidden" name="stocks" id="stocksF"><input type="hidden" name="stockNames" id="snF">
  <label>Popularne</label><div class="chips" id="popS"></div>
  <label>Szukaj spółki – wpisz nazwę albo symbol</label><div class="row"><input id="sq" placeholder="np. apple, nvidia, AMD" style="flex:1" autocomplete="off" oninput="sLive()" onkeydown="if(event.key=='Enter'){event.preventDefault();addS()}"><button class="btn sec2" type="button" onclick="addS()">Dodaj</button></div>
  <div class="res" id="sres"></div>
  <label>Klucz API Twelve Data (darmowy, wymagany)</label><input name="tdKey" placeholder="np. 1a2b3c…" autocomplete="off">
  <small>Załóż darmowe konto na <a href="https://twelvedata.com/register" target="_blank" rel="noopener">twelvedata.com</a> i skopiuj klucz z zakładki <i>API Keys</i>. Plan darmowy obejmuje giełdy w USA (akcje i ETF-y, np. SPY zamiast indeksu S&amp;P 500) i 800 zapytań dziennie – urządzenie samo dobiera odstęp odświeżania (ok. 2 min na każdą spółkę). Dane do użytku osobistego.</small>
  <div class="g4"><div><label>Waluta cen</label><select disabled><option>wg giełdy</option></select></div>
  <div><label>Odświeżanie co</label><select name="stocksRefresh" data-n><option value="1">1 min</option><option value="2">2 min</option><option value="5">5 min</option><option value="10">10 min</option><option value="15">15 min</option><option value="30">30 min</option><option value="60">60 min</option></select></div>
  <div><label>Wykres</label><select name="stocksRange" data-n><option value="0">1 dzień</option><option value="1">5 dni</option><option value="2">1 miesiąc</option></select></div>
  <div><label>Pozycji na ekranie</label><select name="stocksPer" data-n><option value="1">1 – duży widok</option><option value="2">2</option><option value="3">3</option><option value="4">4</option></select></div></div>
  <button class="btn sec2" type="button" onclick="api('/api/refresh?what=stocks')">🔄 Odśwież teraz</button></div>
 <div class="box" style="position:sticky;bottom:0"><button class="btn" type="button" onclick="save()">💾 Zapisz</button><small class="savest"></small></div>
</form>
</section>

<section class="sec" id="fxs">
<form class="cfg" onsubmit="return false">
 <div class="box"><h2>Kursy walut (EBC)</h2>
  <label>Wybrane (maks. 8, kliknij ✕ aby usunąć, ◀ aby przesunąć wyżej)</label><div class="chips" id="selF"></div>
  <input type="hidden" name="fxSymbols" id="fxF">
  <label>Popularne</label><div class="chips" id="fxC"></div>
  <label>Szukaj innej</label><div class="row"><input id="fq" placeholder="np. INR, MXN" style="flex:1"><button class="btn sec2" type="button" onclick="addF()">Dodaj</button></div>
  <div class="g4"><div><label>Waluta bazowa (1 … =)</label><select name="fxBase" id="fxBase"></select></div>
  <div><label>Odświeżanie co</label><select name="fxRefresh" data-n><option value="30">30 min</option><option value="60">1 godz.</option><option value="180">3 godz.</option><option value="360">6 godz.</option><option value="720">12 godz.</option></select></div>
  <div><label>Wykres</label><select name="fxDays" data-n><option value="7">7 dni</option><option value="30">30 dni</option><option value="90">90 dni</option></select></div>
  <div><label>Pozycji na ekranie</label><select name="fxPer" data-n><option value="1">1 – duży widok</option><option value="2">2</option><option value="3">3</option><option value="4">4</option></select></div></div>
  <small>Europejski Bank Centralny publikuje kursy raz dziennie w dni robocze (ok. 16:00 CET), więc częstsze odświeżanie nic nie zmieni.</small><br>
  <button class="btn sec2" type="button" onclick="api('/api/refresh?what=fx')">🔄 Odśwież teraz</button></div>
 <div class="box" style="position:sticky;bottom:0"><button class="btn" type="button" onclick="save()">💾 Zapisz</button><small class="savest"></small></div>
</form>
</section>

<section class="sec" id="set">
<form class="cfg" onsubmit="return false">
 <div class="box"><h2>Wi-Fi</h2>
  <div class="g2"><div><label>Sieć (SSID)</label><input name="ssid" list="ssids"><datalist id="ssids"></datalist></div><div><label>Hasło</label><input name="pass" type="password"></div>
  <div><label>Sieć zapasowa</label><input name="ssid2" list="ssids"></div><div><label>Hasło zapasowe</label><input name="pass2" type="password"></div>
  <div><label>Nazwa w sieci (http://nazwa.local)</label><input name="hostname"></div>
  <div><label>Pasmo (ESP32-C5 obsługuje 5 GHz)</label><select name="band" data-n><option value="0">Automatycznie 2.4 + 5 GHz</option><option value="1">Tylko 2.4 GHz</option><option value="2">Tylko 5 GHz</option></select></div></div>
  <button class="btn sec2" type="button" onclick="scan()">🔍 Skanuj sieci</button> <small id="scanst"></small>
 </div>
 <div class="box"><h2>Hotspot serwisowy</h2>
  <small>Dla sieci firmowych/hotelowych, w których urządzenia nie widzą się nawzajem. Lumen Desk zostaje w Wi-Fi (internet działa), a dodatkowo wystawia własną sieć – połącz z nią telefon i otwórz <b>http://192.168.4.1</b>. Na ekranie: przytrzymaj palec → przycisk „Hotspot”.</small>
  <label class="ck"><input type="checkbox" name="svcAlways">Hotspot zawsze włączony (inaczej wyłącza się po 30 min)</label>
  <div class="g2"><div><label>Hasło hotspotu (min. 8 znaków, puste = domyślne z ekranu)</label><input name="svcPass" type="password"></div>
  <div><label>&nbsp;</label><button class="btn sec2" type="button" onclick="api('/api/hotspot?on=1')">Włącz teraz</button><button class="btn sec2" type="button" onclick="api('/api/hotspot?on=0')">Wyłącz</button></div></div>
 </div>
 <div class="box"><h2>Język i czas</h2>
  <div class="g2"><div><label>Strefa czasowa</label><select name="tzName" id="tzSel"></select></div><div><label>Reguła POSIX TZ</label><input name="tz" id="tzPosix"></div></div>
  <div class="g2"><div><label>Język ekranu</label><select name="lang" data-n><option value="0">Polski</option><option value="1">English</option></select></div><div></div></div>
 </div>
 <div class="box"><h2>Ekran</h2>
  <label>Jasność: <span id="bv"></span></label><input name="brightness" type="range" min="5" max="255" oninput="bv.textContent=this.value">
  <div class="g2"><div><label>Motyw kolorystyczny</label><select name="theme" data-n><option value="0">Ocean (błękit / fiolet)</option><option value="1">Zachód słońca (pomarańcz / róż)</option><option value="2">Mięta (zieleń / turkus)</option><option value="3">Ametyst (fiolet / róż)</option><option value="4">Rubin (czerwień / złoto)</option><option value="5">Retro bursztyn</option></select></div><div></div></div>
  <label class="ck"><input type="checkbox" name="anim">Animacje przejść między stronami</label>
  <label class="ck"><input type="checkbox" name="flip">Obróć ekran o 180°</label>
  <label class="ck"><input type="checkbox" name="invert">Odwróć kolory (gdy kolory wyglądają jak negatyw)</label>
  <label class="ck"><input type="checkbox" name="nightOn">Tryb nocny (przyciemnienie, LED wył., bez dźwięków godzinowych)</label>
  <div class="g3"><div><label>Od</label><input name="nightStart" type="time" data-t></div><div><label>Do</label><input name="nightEnd" type="time" data-t></div><div><label>Jasność nocna (0 = wył.)</label><input name="nightBrightness" type="number" min="0" max="255"></div></div>
 </div>
 <div class="box"><h2>Dźwięk i LED</h2>
  <label>Głośność: <span id="vv"></span>%</label><input name="volume" type="range" min="0" max="100" oninput="vv.textContent=this.value">
  <label>Rodzaj dźwięków</label><select name="soundMode" data-n><option value="0">Proste – czyste na każdej płytce</option><option value="1">Syntezator – miękkie dzwonki (eksperymentalny)</option></select>
  <label class="ck"><input type="checkbox" name="touchBeep">Dźwięk dotyku</label>
  <label class="ck"><input type="checkbox" name="chime">Sygnał o pełnej godzinie</label>
  <div class="g2"><div><label>Dioda RGB</label><select name="ledMode" data-n><option value="0">Wyłączona</option><option value="1">Tylko powiadomienia i budzik</option><option value="2">Kolor wg temperatury</option><option value="3">Tęcza</option></select></div>
  <div><label>Jasność LED</label><input name="ledBright" type="range" min="1" max="255"></div></div>
 </div>
 <div class="box"><h2>Aktywne strony</h2><div class="pgs" id="pages"></div>
  <label class="ck"><input type="checkbox" name="autoRotate">Automatyczne przełączanie stron</label>
  <label>Czas wyświetlania strony (s)</label><input name="pageInterval" type="number" min="3" max="3600">
 </div>
 <div class="box"><h2>Karuzela – powiązane ekrany</h2>
  <small>Zaznaczone ekrany są ze sobą powiązane i przewijają się razem, np. kryptowaluty, spółki i waluty. Gdy wejdziesz na jeden z nich, urządzenie samo pokaże wszystkie po kolei, w kółko, nawet przy wyłączonym automatycznym przełączaniu. Przy włączonym przełączaniu cała grupa jest pokazywana jako jeden blok.</small>
  <div class="g2"><div><label class="ck"><input type="checkbox" name="groupOn">Włącz karuzelę</label></div>
  <div><label>Przewijaj co (s, 0 = jak zwykłe strony)</label><input name="groupSec" type="number" min="0" max="3600"></div></div>
  <div class="pgs" id="grp"></div></div>
 <div class="box"><h2>Notowania – wyświetlanie</h2>
  <div class="g2"><div><label>Czas na pozycję / stronę listy (s)</label><input name="tickerSec" type="number" min="2" max="120"></div><div></div></div>
  <small>Liczbę pozycji na ekranie ustawiasz osobno w zakładkach Krypto, Akcje i Waluty. Strona notowań zostaje na ekranie, dopóki nie pokaże wszystkich pozycji. Dotknięcie środka ekranu = następna pozycja.</small></div>
 <div class="box" style="position:sticky;bottom:0"><button class="btn" type="button" onclick="save()">💾 Zapisz</button><small class="savest"></small></div>
</form>
</section>

<section class="sec" id="photo">
<form class="cfg" onsubmit="return false">
 <div class="box"><h2>Album zdjęć</h2>
  <label>Zmiana zdjęcia co (s)</label><input name="photoInterval" type="number" min="2" max="3600">
  <label class="ck"><input type="checkbox" name="photoClock">Pokazuj zegar na zdjęciach</label> <button class="btn" type="button" onclick="save()">💾 Zapisz</button></div>
</form>
 <div class="box"><h2>Wgraj zdjęcia</h2>
  <small>Zdjęcia są automatycznie przycinane i zmniejszane do 320×240 w przeglądarce, więc możesz wgrywać zdjęcia prosto z telefonu.</small>
  <div class="row" style="margin-top:10px"><input type="file" id="files" accept="image/*" multiple style="flex:1">
  <select id="dest" style="width:auto"><option value="fs">Pamięć wewnętrzna</option><option value="sd">Karta SD</option></select>
  <button class="btn" onclick="upload()">Wgraj</button></div>
  <div class="prog"><i id="upb"></i></div><small id="upst"></small></div>
 <div class="box"><h2>Zdjęcia na urządzeniu</h2><small id="fsinfo"></small><div class="ph" id="plist" style="margin-top:10px"></div></div>
</section>

<section class="sec" id="tools">
 <div class="box"><h2>Źródła danych i licencje</h2>
  <div class="kv" style="grid-template-columns:auto 1fr">
  <span>Pogoda</span><span><a href="https://api.met.no/" target="_blank" rel="noopener">MET Norway</a> (yr.no) – CC BY 4.0, wolno też komercyjnie · opcjonalnie <a href="https://open-meteo.com/" target="_blank" rel="noopener">Open-Meteo</a> (tylko niekomercyjnie)</span>
  <span>Jakość powietrza</span><span>Open-Meteo / Copernicus CAMS – użytek prywatny (można wyłączyć)</span>
  <span>Kryptowaluty</span><span><a href="https://www.coingecko.com/en/api" target="_blank" rel="noopener">Powered by CoinGecko API</a> – darmowy plan z podaniem źródła</span>
  <span>Spółki</span><span><a href="https://twelvedata.com/" target="_blank" rel="noopener">Twelve Data</a> – Twój własny darmowy klucz, do użytku osobistego</span>
  <span>Kursy walut</span><span><a href="https://www.ecb.europa.eu/stats/policy_and_exchange_rates/" target="_blank" rel="noopener">Europejski Bank Centralny</a> przez Frankfurter – dane publiczne</span>
  </div><small>Każde urządzenie pobiera dane samo, dla swojego właściciela. Jeśli chcesz użyć Lumen Desk komercyjnie, wybierz MET Norway, wyłącz jakość powietrza i użyj płatnych planów CoinGecko i Twelve Data.</small></div>
 <div class="box"><h2>Konfiguracja przez USB</h2>
  <small>Gdy nie ma Wi-Fi: podłącz urządzenie kablem USB-C do komputera i otwórz w Chrome lub Edge stronę <a href="https://tomaszk00.github.io/Lumen-Desk/usb/" target="_blank" rel="noopener">tomaszk00.github.io/Lumen-Desk/usb</a>. Otworzy się ten sam panel, przez kabel.</small></div>
 <div class="box"><h2>Aktualizacja z GitHuba</h2>
  <small>Lumen Desk sam sprawdza (co 6 godzin), czy na GitHubie jest nowsza wersja. Instaluje ją dopiero po Twojej zgodzie – tutaj albo na ekranie urządzenia. Plik jest sprawdzany sumą SHA-256, a ustawienia zostają.</small>
  <label class="ck" style="margin-top:8px"><input type="checkbox" id="updChk" onchange="saveUpdChk()">Sprawdzaj automatycznie</label>
  <div id="updBox" style="margin-top:6px"></div>
  <div class="row" style="margin-top:8px"><button type="button" class="btn sec2" onclick="updCheck()">🔍 Sprawdź teraz</button><button type="button" class="btn" id="updInst" style="display:none" onclick="updInstall()">⬇ Zainstaluj</button></div></div>
 <div class="box"><h2>Aktualizacja oprogramowania (OTA)</h2>
  <small>Wybierz plik <code>firmware.bin</code> zbudowany w PlatformIO.</small>
  <div class="row" style="margin-top:10px"><input type="file" id="fw" accept=".bin" style="flex:1"><button class="btn" onclick="ota()">Aktualizuj</button></div>
  <div class="prog"><i id="otab"></i></div><small id="otast"></small></div>
 <div class="box"><h2>Kopia zapasowa ustawień</h2>
  <small>Zapisuje wszystkie ustawienia (Wi-Fi, miasto, strony, notowania, budzik, kalibrację dotyku) w pliku JSON. Plik zawiera hasła Wi-Fi – przechowuj go bezpiecznie. Zdjęć nie obejmuje.</small>
  <div class="row" style="margin-top:10px"><a class="btn" href="/api/backup" download="lumen-desk-settings.json" style="text-decoration:none">⬇ Pobierz kopię</a>
  <input type="file" id="rst" accept=".json,application/json" style="display:none" onchange="restore(this.files[0])"><button class="btn sec2" onclick="$('#rst').click()">⬆ Przywróć z pliku</button></div></div>
 <div class="box"><h2>Urządzenie</h2><div class="row">
  <button class="btn sec2" onclick="api('/api/calibrate',1)">🎯 Kalibruj dotyk</button>
  <button class="btn sec2" onclick="api('/api/beep')">🔊 Test dźwięku</button>
  <button class="btn sec2" onclick="api('/api/refresh')">🔄 Odśwież dane</button>
  <a class="btn sec2" href="/api/screenshot.bmp" download="lumen-desk-screen.bmp" style="text-decoration:none">📷 Zrzut ekranu</a>
  <button class="btn sec2" onclick="api('/api/reboot',1)">⏻ Restart</button>
  <button class="btn red" onclick="if(confirm(L('Przywrócić ustawienia fabryczne? Zdjęcia zostaną.','Restore factory settings? Photos are kept.')))api('/api/reset',1)">Ustawienia fabryczne</button></div></div>
 <div class="box"><h2>API dla automatyki (np. Home Assistant)</h2><small>
  <p><code>GET /api/notify?title=Pranie&text=Pralka+skończyła&color=00ff00&beep=1&sec=20</code> – powiadomienie na ekranie</p>
  <p><code>GET /api/page?go=next|prev|0..11</code> – zmiana strony</p>
  <p><code>POST /api/pc</code> JSON <code>{"cpu":12,"ram":40,"gpu":5,"cpuT":55,...}</code> – monitor PC (skrypt <code>tools/pc_monitor.py</code>)</p>
  <p><code>GET /api/status</code>, <code>GET/POST /api/config</code>, <code>GET /api/screenshot.bmp</code>, <code>GET /api/alarm/stop</code></p></small></div>
</section>
</main>
<div id="toast"></div>
<script>
const $=s=>document.querySelector(s),$$=s=>[...document.querySelectorAll(s)];
const D={"Krypto": "Crypto", "Akcje": "Stocks", "Waluty": "Currencies", "Pogoda i lokalizacja": "Weather and location", "Język i czas": "Language and time", "Minutnik (Pomodoro)": "Timer (Pomodoro)", "Minutnik uruchamiasz na ekranie „Minutnik” na urządzeniu. Tu ustawiasz długość pracy i przerwy.": "Start the timer on the device's “Timer” screen. Set the focus and break length here.", "Gdy zaznaczysz kilka, karta przewija po kolei pogodę i każdą pozycję z wybranych notowań (te same, które wybierasz w zakładkach Krypto, Akcje i Waluty).": "With several selected, the card cycles through the weather and every item of the chosen tickers (the ones picked on the Crypto, Stocks and Currencies tabs).", "Czas na pozycję / stronę listy (s)": "Time per item / list page (s)", "Zegar": "Clock", "Szczegóły pogody na karcie": "Weather details on the card", "Karta pod zegarem pokazuje": "The card below the clock shows", "Zmiana pozycji co (s, 1–120)": "Switch item every (s, 1–120)", "Moje lokalizacje (do 6)": "My locations (up to 6)", "＋ Dodaj bieżącą do listy": "＋ Add current to the list", "Wybierz lokalizację z listy i kliknij „Zapisz”. Na urządzeniu zmienisz ją też w ustawieniach ekranu Pogoda (przytrzymaj jego ikonę w menu).": "Pick a location from the list and click “Save”. On the device you can also switch it in the Weather screen settings (hold its icon in the menu).", "Gdy zaznaczysz kilka, karta przewija po kolei pogodę i każdą pozycję z wybranych notowań (te same, które ustawiasz w zakładce Strony).": "With several selected, the card cycles through the weather and every item of the chosen tickers (the ones set on the Pages tab).", "Zegar – informacje na karcie": "Clock – info card", "Źródło prognozy pogody": "Weather forecast source", "MET Norway (yr.no) – wolno też komercyjnie": "MET Norway (yr.no) – commercial use allowed", "Open-Meteo – tylko użytek niekomercyjny": "Open-Meteo – non-commercial use only", "Jakość powietrza (Open-Meteo / CAMS – użytek prywatny)": "Air quality (Open-Meteo / CAMS – personal use)", "Spółki giełdowe (Twelve Data)": "Stocks (Twelve Data)", "Szukaj spółki – wpisz nazwę albo symbol": "Find a stock – type a name or symbol", "Klucz API Twelve Data (darmowy, wymagany)": "Twelve Data API key (free, required)", "Załóż darmowe konto na": "Create a free account at", "i skopiuj klucz z zakładki": "and copy the key from", ". Plan darmowy obejmuje giełdy w USA (akcje i ETF-y, np. SPY zamiast indeksu S&P 500) i 800 zapytań dziennie – urządzenie samo dobiera odstęp odświeżania (ok. 2 min na każdą spółkę). Dane do użytku osobistego.": ". The free plan covers US exchanges (stocks and ETFs, e.g. SPY instead of the S&P 500 index) and 800 requests a day – the device picks the refresh interval by itself (about 2 min per stock). Data for personal use.", "Źródła danych i licencje": "Data sources and licences", "Pogoda": "Weather", "Jakość powietrza": "Air quality", "Kryptowaluty": "Crypto", "Spółki": "Stocks", "Kursy walut": "Exchange rates", "(yr.no) – CC BY 4.0, wolno też komercyjnie · opcjonalnie": "(yr.no) – CC BY 4.0, commercial use allowed · optionally", "(tylko niekomercyjnie)": "(non-commercial only)", "Open-Meteo / Copernicus CAMS – użytek prywatny (można wyłączyć)": "Open-Meteo / Copernicus CAMS – personal use (can be turned off)", "– darmowy plan z podaniem źródła": "– free plan with attribution", "– Twój własny darmowy klucz, do użytku osobistego": "– your own free key, for personal use", "Europejski Bank Centralny": "European Central Bank", "przez Frankfurter – dane publiczne": "via Frankfurter – public data", "Każde urządzenie pobiera dane samo, dla swojego właściciela. Jeśli chcesz użyć Lumen Desk komercyjnie, wybierz MET Norway, wyłącz jakość powietrza i użyj płatnych planów CoinGecko i Twelve Data.": "Each device fetches data by itself, for its owner. To use Lumen Desk commercially, choose MET Norway, turn off air quality and use paid CoinGecko and Twelve Data plans.", "Podgląd": "Preview", "Ustawienia": "Settings", "Strony": "Pages", "Zdjęcia": "Photos", "Narzędzia": "Tools", "◀ Poprzednia": "◀ Previous", "Następna ▶": "Next ▶", "na żywo": "live", "Stan urządzenia": "Device status", "Wyślij powiadomienie": "Send a notification", "Tytuł": "Title", "Kolor": "Colour", "Treść": "Message", "z dźwiękiem": "with sound", "Wyślij": "Send", "Sieć (SSID)": "Network (SSID)", "Hasło": "Password", "Sieć zapasowa": "Backup network", "Hasło zapasowe": "Backup password", "Nazwa w sieci (http://nazwa.local)": "Network name (http://name.local)", "Pasmo (ESP32-C5 obsługuje 5 GHz)": "Band (the ESP32-C5 supports 5 GHz)", "Automatycznie 2.4 + 5 GHz": "Automatic 2.4 + 5 GHz", "Tylko 2.4 GHz": "2.4 GHz only", "Tylko 5 GHz": "5 GHz only", "🔍 Skanuj sieci": "🔍 Scan networks", "Hotspot serwisowy": "Service hotspot", "Dla sieci firmowych/hotelowych, w których urządzenia nie widzą się nawzajem. Lumen Desk zostaje w Wi-Fi (internet działa), a dodatkowo wystawia własną sieć – połącz z nią telefon i otwórz": "For office/hotel networks where devices cannot see each other. Lumen Desk stays on Wi-Fi (internet keeps working) and also opens its own network – connect your phone to it and open", ". Na ekranie: przytrzymaj palec → przycisk „Hotspot”.": ". On the screen: press and hold → “Hotspot” button.", "Hotspot zawsze włączony (inaczej wyłącza się po 30 min)": "Hotspot always on (otherwise it turns off after 30 min)", "Hasło hotspotu (min. 8 znaków, puste = domyślne z ekranu)": "Hotspot password (min. 8 characters, empty = default shown on screen)", "Włącz teraz": "Turn on now", "Wyłącz": "Turn off", "Lokalizacja i czas": "Location and time", "Szukaj miasta": "Search for a city", "np. Kraków": "e.g. London", "Szukaj": "Search", "Miasto (wyświetlana nazwa)": "City (display name)", "Szer. geogr.": "Latitude", "Dł. geogr.": "Longitude", "Strefa czasowa": "Time zone", "Reguła POSIX TZ": "POSIX TZ rule", "Język ekranu": "Language", "Format 24-godzinny": "24-hour clock", "Pokazuj sekundy": "Show seconds", "Stopnie Fahrenheita i mph": "Fahrenheit and mph", "Ekran": "Display", "Jasność:": "Brightness:", "Motyw kolorystyczny": "Colour theme", "Ocean (błękit / fiolet)": "Ocean (blue / violet)", "Zachód słońca (pomarańcz / róż)": "Sunset (orange / pink)", "Mięta (zieleń / turkus)": "Mint (green / teal)", "Ametyst (fiolet / róż)": "Amethyst (violet / pink)", "Rubin (czerwień / złoto)": "Ruby (red / gold)", "Retro bursztyn": "Retro amber", "Animacje przejść między stronami": "Page transition animations", "Obróć ekran o 180°": "Rotate screen 180°", "Odwróć kolory (gdy kolory wyglądają jak negatyw)": "Invert colours (if colours look like a negative)", "Tryb nocny (przyciemnienie, LED wył., bez dźwięków godzinowych)": "Night mode (dimmed, LED off, no hourly chime)", "Od": "From", "Do": "To", "Jasność nocna (0 = wył.)": "Night brightness (0 = off)", "Dźwięk i LED": "Sound and LED", "Alarmy": "Alarms", "Do 5 alarmów. Każdy może dzwonić codziennie, w wybrane dni tygodnia albo jednorazowo (taki po zadzwonieniu sam się wyłącza). Na urządzeniu alarmy ustawisz na ekranie „Alarmy”.": "Up to 5 alarms. Each can ring every day, on chosen weekdays or just once (a one-time alarm turns itself off after ringing). On the device, set them on the “Alarms” screen.", "+ Dodaj alarm": "+ Add alarm", "Wygląd zegara": "Clock style", "Cyfrowy": "Digital", "Tarcza (analogowy)": "Analog dial", "Głośność:": "Volume:", "Dźwięk dotyku": "Touch sound", "Rodzaj dźwięków": "Sound style", "Proste – czyste na każdej płytce": "Simple – clean on every board", "Syntezator – miękkie dzwonki (eksperymentalny)": "Synthesizer – soft bells (experimental)", "Sygnał o pełnej godzinie": "Hourly chime", "Budzik włączony": "Alarm on", "Godzina budzika": "Alarm time", "Dni": "Days", "Dioda RGB": "RGB LED", "Wyłączona": "Off", "Tylko powiadomienia i budzik": "Notifications and alarm only", "Kolor wg temperatury": "Colour by temperature", "Tęcza": "Rainbow", "Jasność LED": "LED brightness", "Pomodoro: praca (min)": "Pomodoro: focus (min)", "Pomodoro: przerwa (min)": "Pomodoro: break (min)", "💾 Zapisz ustawienia": "💾 Save settings", "Aktywne strony": "Active pages", "Automatyczne przełączanie stron": "Rotate pages automatically", "Czas wyświetlania strony (s)": "Time per page (s)", "Notowania – wyświetlanie": "Tickers – display", "Tryb": "Mode", "Jedna pozycja na ekranie (duży widok)": "One item per screen (large view)", "Lista – do 4 pozycji na ekranie": "List – up to 4 items per screen", "Czas na pozycję / stronę listy (s)": "Time per item / list page (s)", "Strona notowań zostaje na ekranie, dopóki nie pokaże wszystkich pozycji. Dotknięcie środka ekranu = następna pozycja.": "The ticker page stays until all items have been shown. Tap the middle of the screen for the next item.", "Kryptowaluty (CoinGecko)": "Cryptocurrencies (CoinGecko)", "Wybrane (maks. 8, kliknij ✕ aby usunąć, ◀ aby przesunąć wyżej)": "Selected (max. 8, click ✕ to remove, ◀ to move up)", "Popularne": "Popular", "Szukaj innej monety": "Search for another coin", "np. kaspa, sui, pepe": "e.g. kaspa, sui, pepe", "Waluta cen": "Price currency", "Odświeżanie co": "Refresh every", "Wykres": "Chart", "24 godziny": "24 hours", "7 dni": "7 days", "Klucz CoinGecko Demo API (opcjonalny – przy odświeżaniu co 1–2 min)": "CoinGecko Demo API key (optional – for 1–2 min refresh)", "🔄 Odśwież teraz": "🔄 Refresh now", "Kursy walut (EBC)": "Exchange rates (ECB)", "Waluta bazowa (1 … =)": "Base currency (1 … =)", "1 godz.": "1 hour", "3 godz.": "3 hours", "6 godz.": "6 hours", "12 godz.": "12 hours", "Pokazywane waluty (maks. 8, kolejność = kolejność klikania)": "Shown currencies (max. 8, in the order you click them)", "Europejski Bank Centralny publikuje kursy raz dziennie w dni robocze (ok. 16:00 CET), więc częstsze odświeżanie nic nie zmieni.": "The European Central Bank publishes rates once per working day (around 16:00 CET), so refreshing more often changes nothing.", "Odliczanie": "Countdown", "Nazwa wydarzenia": "Event name", "Data i godzina": "Date and time", "Album zdjęć": "Photo album", "Zmiana zdjęcia co (s)": "Change photo every (s)", "Pokazuj zegar na zdjęciach": "Show the clock on photos", "💾 Zapisz": "💾 Save", "Wgraj zdjęcia": "Upload photos", "Zdjęcia są automatycznie przycinane i zmniejszane do 320×240 w przeglądarce, więc możesz wgrywać zdjęcia prosto z telefonu.": "Photos are cropped and resized to 320×240 in your browser, so you can upload straight from your phone.", "Pamięć wewnętrzna": "Internal memory", "Karta SD": "SD card", "Wgraj": "Upload", "Zdjęcia na urządzeniu": "Photos on the device", "Aktualizacja oprogramowania (OTA)": "Firmware update from a file (OTA)", "Aktualizacja z GitHuba": "Update from GitHub", "Konfiguracja przez USB": "Set up over USB", "Gdy nie ma Wi-Fi: podłącz urządzenie kablem USB-C do komputera i otwórz w Chrome lub Edge stronę": "No Wi-Fi? Connect the device to a computer with a USB-C cable and open in Chrome or Edge", ". Otworzy się ten sam panel, przez kabel.": ". The same panel opens, over the cable.", "Lumen Desk sam sprawdza (co 6 godzin), czy na GitHubie jest nowsza wersja. Instaluje ją dopiero po Twojej zgodzie – tutaj albo na ekranie urządzenia. Plik jest sprawdzany sumą SHA-256, a ustawienia zostają.": "Lumen Desk checks GitHub for a newer version every 6 hours. It installs it only after you agree – here or on the device screen. The file is verified with SHA-256 and your settings are kept.", "Sprawdzaj automatycznie": "Check automatically", "Dostępna nowa wersja": "New version available", "kliknij, aby zobaczyć": "click to see", "🔍 Sprawdź teraz": "🔍 Check now", "⬇ Zainstaluj": "⬇ Install", "Wybierz plik": "Choose the", "zbudowany w PlatformIO.": "file built with PlatformIO.", "Aktualizuj": "Update", "Urządzenie": "Device", "🎯 Kalibruj dotyk": "🎯 Calibrate touch", "🔊 Test dźwięku": "🔊 Sound test", "🔄 Odśwież dane": "🔄 Refresh data", "📷 Zrzut ekranu": "📷 Screenshot", "⏻ Restart": "⏻ Restart", "Ustawienia fabryczne": "Factory reset", "API dla automatyki (np. Home Assistant)": "Automation API (e.g. Home Assistant)", "– powiadomienie na ekranie": "– on-screen notification", "– zmiana strony": "– change page", "– monitor PC (skrypt": "– PC monitor (script", "Zegar – informacje o pogodzie": "Clock – weather details", "Wybierz, co ma się pokazywać na karcie pogody pod zegarem. Gdy wybierzesz więcej niż 3, będą się zmieniać co 4 s.": "Choose what the weather card under the clock shows. If you pick more than 3, they rotate every 4 s.", "Karuzela – powiązane ekrany": "Carousel – linked screens", "Zaznaczone ekrany są ze sobą powiązane i przewijają się razem, np. kryptowaluty, spółki i waluty. Gdy wejdziesz na jeden z nich, urządzenie samo pokaże wszystkie po kolei, w kółko, nawet przy wyłączonym automatycznym przełączaniu. Przy włączonym przełączaniu cała grupa jest pokazywana jako jeden blok.": "The selected screens are linked and scroll together, e.g. crypto, stocks and currencies. When you open one of them, the device cycles through all of them in a loop, even if automatic rotation is off. With rotation on, the whole group is shown as one block.", "Włącz karuzelę": "Enable carousel", "Spółki giełdowe (Yahoo Finance)": "Stocks (Yahoo Finance)", "Dodaj symbol": "Add a symbol", "np. AMD, CDR.WA, ^GSPC": "e.g. AMD, CDR.WA, ^GSPC", "Dodaj": "Add", "Symbole jak na finance.yahoo.com: spółki z USA bez sufiksu (AAPL), GPW z końcówką .WA (CDR.WA), Londyn .L (BP.L), indeksy z ^ (^GSPC = S&P 500). Dane mogą mieć opóźnienie do 15 min.": "Symbols as on finance.yahoo.com: US stocks without a suffix (AAPL), Warsaw with .WA (CDR.WA), London with .L (BP.L), indices with ^ (^GSPC = S&P 500). Quotes may be delayed by up to 15 min.", "Zakres wykresu": "Chart range", "1 dzień": "1 day", "5 dni": "5 days", "1 miesiąc": "1 month", "Liczbę pozycji na ekranie ustawiasz osobno w zakładkach Krypto, Akcje i Waluty. Strona notowań zostaje na ekranie, dopóki nie pokaże wszystkich pozycji. Dotknięcie środka ekranu = następna pozycja.": "Items per screen are set separately on the Crypto, Stocks and Currencies tabs. A ticker page stays until all items have been shown. Tap the middle of the screen for the next item.", "Pozycji na ekranie": "Items per screen", "1 – duży widok z wykresem": "1 – large view with chart", "2 na ekranie": "2 per screen", "3 na ekranie": "3 per screen", "4 na ekranie": "4 per screen", "Przewijaj co (s, 0 = jak zwykłe strony)": "Step every (s, 0 = same as normal pages)", "Kopia zapasowa ustawień": "Settings backup", "Zapisuje wszystkie ustawienia (Wi-Fi, miasto, strony, notowania, budzik, kalibrację dotyku) w pliku JSON. Plik zawiera hasła Wi-Fi – przechowuj go bezpiecznie. Zdjęć nie obejmuje.": "Saves all settings (Wi-Fi, city, pages, tickers, alarm, touch calibration) to a JSON file. The file contains your Wi-Fi passwords – keep it safe. Photos are not included.", "⬇ Pobierz kopię": "⬇ Download backup", "⬆ Przywróć z pliku": "⬆ Restore from file", "Szukaj innej": "Search for another", "1 – duży widok": "1 – large view", "wg giełdy": "per exchange", "np. INR, MXN": "e.g. INR, MXN", "30 dni": "30 days", "90 dni": "90 days"};
let LANG=0;
const L=(p,e)=>LANG?e:p;
function translateDom(){if(!LANG)return;document.documentElement.lang='en';
 const tw=document.createTreeWalker(document.body,NodeFilter.SHOW_TEXT);let n;
 while((n=tw.nextNode())){const t=n.nodeValue.trim();if(t&&D[t])n.nodeValue=n.nodeValue.replace(t,D[t])}
 $$('[placeholder]').forEach(e=>{if(D[e.placeholder])e.placeholder=D[e.placeholder]})}
function setLang(){fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({lang:LANG?0:1})}).then(()=>location.reload())}

const PAGES_PL=["Zegar (cyfrowy lub tarcza)","Alarmy","Pogoda","Prognoza","Kryptowaluty","Kursy walut","Album zdjęć","Odliczanie","Monitor PC","Minutnik / Pomodoro","Skaner Wi-Fi","System / info","Spółki (akcje)"];
const PAGES_EN=["Clock (digital or dial)","Alarms","Weather","Forecast","Crypto","Exchange rates","Photo album","Countdown","PC monitor","Timer / Pomodoro","Wi-Fi scanner","System / info","Stocks"];
const ORD=[0,1,2,3,4,12,5,6,7,8,9,10,11];
let PAGES=PAGES_PL;
const DAYS_PL=["Pn","Wt","Śr","Cz","Pt","So","Nd"],DAYS_EN=["Mo","Tu","We","Th","Fr","Sa","Su"];
const TZ=[["Europe/London","GMT0BST,M3.5.0/1,M10.5.0"],["Europe/Dublin","GMT0IST,M3.5.0/1,M10.5.0"],["Europe/Warsaw","CET-1CEST,M3.5.0,M10.5.0/3"],["Europe/Berlin","CET-1CEST,M3.5.0,M10.5.0/3"],["Europe/Paris","CET-1CEST,M3.5.0,M10.5.0/3"],["Europe/Amsterdam","CET-1CEST,M3.5.0,M10.5.0/3"],["Europe/Oslo","CET-1CEST,M3.5.0,M10.5.0/3"],["Europe/Helsinki","EET-2EEST,M3.5.0/3,M10.5.0/4"],["Europe/Kyiv","EET-2EEST,M3.5.0/3,M10.5.0/4"],["Europe/Moscow","MSK-3"],["America/New_York","EST5EDT,M3.2.0,M11.1.0"],["America/Chicago","CST6CDT,M3.2.0,M11.1.0"],["America/Denver","MST7MDT,M3.2.0,M11.1.0"],["America/Los_Angeles","PST8PDT,M3.2.0,M11.1.0"],["Asia/Dubai","<+04>-4"],["Asia/Tokyo","JST-9"],["Australia/Sydney","AEST-10AEDT,M10.1.0,M4.1.0/3"],["UTC","UTC0"],["custom","custom"]];
let cfg={};
const POPC=[["bitcoin","BTC"],["ethereum","ETH"],["solana","SOL"],["ripple","XRP"],["binancecoin","BNB"],["dogecoin","DOGE"],["cardano","ADA"],["tron","TRX"],["avalanche-2","AVAX"],["chainlink","LINK"],["polkadot","DOT"],["litecoin","LTC"],["shiba-inu","SHIB"],["the-open-network","TON"],["sui","SUI"],["pepe","PEPE"],["monero","XMR"],["stellar","XLM"]];
const FXL=["PLN","EUR","USD","GBP","CHF","CZK","NOK","SEK","DKK","HUF","RON","JPY","CNY","CAD","AUD","TRY","UAH"].filter(c=>c!="UAH");
const ECB=["AUD","BGN","BRL","CAD","CHF","CNY","CZK","DKK","EUR","GBP","HKD","HUF","IDR","ILS","INR","ISK","JPY","KRW","MXN","MYR","NOK","NZD","PHP","PLN","RON","SEK","SGD","THB","TRY","USD","ZAR"];
const csv=v=>(v||'').split(',').map(x=>x.trim()).filter(x=>x);
let coinNames={};POPC.forEach(c=>coinNames[c[0]]=c[1]);
function coinsList(){return csv($('#coinsF').value.toLowerCase())}
function setCoins(a){$('#coinsF').value=a.slice(0,8).join(',');drawCoins()}
function drawCoins(){const a=coinsList();
 $('#selC').innerHTML=a.map((c,i)=>`<span class="chip on">${i?`<b onclick="mvC(${i})">◀</b> `:''}${coinNames[c]||c}<b onclick="rmC(${i})">✕</b></span>`).join('')||`<small>${L('nic nie wybrano','nothing selected')}</small>`;
 $('#popC').innerHTML=POPC.map(c=>`<span class="chip ${a.includes(c[0])?'on':''}" onclick="tgC('${c[0]}')">${c[1]}</span>`).join('')}
function tgC(id){const a=coinsList();const i=a.indexOf(id);if(i>=0)a.splice(i,1);else{if(a.length>=8)return toast(L('Maksymalnie 8 monet','Max. 8 coins'),false);a.push(id)}setCoins(a)}
function rmC(i){const a=coinsList();a.splice(i,1);setCoins(a)}
function mvC(i){const a=coinsList();[a[i-1],a[i]]=[a[i],a[i-1]];setCoins(a)}
async function csearch(){const q=$('#cq').value.trim();if(!q)return;try{const j=await (await fetch('https://api.coingecko.com/api/v3/search?query='+encodeURIComponent(q))).json();if($('#cq').value.trim()!==q)return;
 $('#cres').innerHTML=(j.coins||[]).slice(0,8).map(c=>`<div onclick="coinNames['${c.id}']='${c.symbol}';tgC('${c.id}');$('#cres').innerHTML=''">${c.thumb?`<img src="${c.thumb}" width=16> `:''}<b>${c.symbol}</b> ${c.name} <small>(${c.id})</small></div>`).join('')||L('Nie znaleziono','Not found')}
 catch(e){$('#cres').innerHTML=L('<small>Wyszukiwanie wymaga internetu w przeglądarce. Możesz też wpisać ID monety z adresu coingecko.com/en/coins/<b>id</b>:</small>','<small>Search needs internet in your browser. You can also type the coin ID from coingecko.com/en/coins/<b>id</b>:</small>')+' <input id="cid" style="width:160px"> <button class="btn sec2" type="button" onclick="tgC($(\'#cid\').value.trim().toLowerCase())">Dodaj</button>'}}
const CI=[["Maks./min. temperatura","High / low"],["Temperatura odczuwalna","Feels like"],["Wilgotność","Humidity"],["Wiatr","Wind"],["Ciśnienie","Pressure"],["Jakość powietrza (AQI)","Air quality (AQI)"],["Indeks UV","UV index"],["Wschód / zachód słońca","Sunrise / sunset"],["Szansa opadów","Chance of rain"]];
const POPS=[["NVDA","Nvidia"],["TSLA","Tesla"],["AAPL","Apple"],["MSFT","Microsoft"],["AMZN","Amazon"],["GOOGL","Alphabet"],["META","Meta Platforms"],["AMD","AMD"],["NFLX","Netflix"],["PLTR","Palantir"],["AVGO","Broadcom"],["INTC","Intel"],["COIN","Coinbase"],["MSTR","MicroStrategy"],["SPY","S&P 500 (ETF SPY)"],["QQQ","Nasdaq 100 (ETF QQQ)"]];
const POPX=[["BRK.B","Berkshire Hathaway"],["JPM","JPMorgan Chase"],["V","Visa"],["MA","Mastercard"],["WMT","Walmart"],["KO","Coca-Cola"],["PEP","PepsiCo"],["DIS","Walt Disney"],["NKE","Nike"],["MCD","McDonald's"],["BA","Boeing"],["UBER","Uber"],["ABNB","Airbnb"],["SHOP","Shopify"],["CRM","Salesforce"],["ORCL","Oracle"],["IBM","IBM"],["ADBE","Adobe"],["QCOM","Qualcomm"],["TSM","TSMC"],["ASML","ASML"],["BABA","Alibaba"],["SONY","Sony"],["TM","Toyota"],["XOM","Exxon Mobil"],["CVX","Chevron"],["PFE","Pfizer"],["JNJ","Johnson & Johnson"],["LLY","Eli Lilly"],["NVO","Novo Nordisk"],["RIVN","Rivian"],["LCID","Lucid"],["GME","GameStop"],["SBUX","Starbucks"],["PYPL","PayPal"],["SQ","Block"],["SNAP","Snap"],["SPOT","Spotify"],["DIA","Dow Jones (ETF DIA)"],["IWM","Russell 2000 (ETF IWM)"],["GLD","Złoto (ETF GLD)"],["SLV","Srebro (ETF SLV)"]];
function stList(){return csv($('#stocksF').value.toUpperCase())}
function snMap(){const m={};($('#snF').value||'').split('|').forEach(x=>{const i=x.indexOf('=');if(i>0)m[x.slice(0,i)]=x.slice(i+1)});return m}
function knownName(s){const p=POPS.concat(POPX).find(p=>p[0]==s);return p?p[1]:''}
function setS(a){a=a.slice(0,8);$('#stocksF').value=a.join(',');const m=snMap();
 $('#snF').value=a.map(x=>x+'='+String(m[x]||knownName(x)).replace(/[|=]/g,' ').slice(0,23).trim()).filter(x=>!x.endsWith('=')).join('|');drawS()}
let sT,cT,SR=[];
function showS(list){SR=list;$('#sres').innerHTML=list.map((x,i)=>`<div onclick="pickS(${i})"><b>${escH(x.s)}</b> ${escH(x.n||'')} <small>${escH(x.x||'')}${x.c&&x.c!='United States'?' · '+escH(x.c)+' – '+L('poza planem darmowym','not on the free plan'):''}</small></div>`).join('')}
function pickS(i){const x=SR[i];if(!x)return;const m=snMap();m[x.s]=x.n||'';
 $('#snF').value=Object.entries(m).map(([k,v])=>k+'='+String(v).replace(/[|=]/g,' ').slice(0,23).trim()).join('|');
 if(!stList().includes(x.s))tgS(x.s);else drawS();$('#sq').value='';$('#sres').innerHTML=''}
function sLive(){clearTimeout(sT);const q=$('#sq').value.trim();if(!q){$('#sres').innerHTML='';return}
 const Q=q.toUpperCase(),ql=q.toLowerCase();
 const loc=POPS.concat(POPX).filter(p=>p[0].startsWith(Q)||p[1].toLowerCase().includes(ql)).slice(0,6).map(p=>({s:p[0],n:p[1],x:'',c:'United States'}));
 showS(loc);
 if(q.length<2)return;
 sT=setTimeout(async()=>{try{const k=($('[name=tdKey]').value||'').trim();
  const j=await (await fetch('https://api.twelvedata.com/symbol_search?outputsize=15&symbol='+encodeURIComponent(q)+(k?'&apikey='+encodeURIComponent(k):''))).json();
  if($('#sq').value.trim()!==q)return;
  const r=(j.data||[]).filter(d=>!d.instrument_type||/stock|etf|receipt|fund/i.test(d.instrument_type)).map(d=>({s:d.symbol,n:d.instrument_name,x:d.exchange,c:d.country}));
  r.sort((a,b)=>(b.c=='United States')-(a.c=='United States'));
  const seen=new Set(loc.map(x=>x.s)),all=loc.slice();for(const x of r){const l=all.find(y=>y.s==x.s);if(l){if(x.c=='United States'&&x.n&&!l.x){l.n=x.n;l.x=x.x}}else if(!seen.has(x.s)){seen.add(x.s);all.push(x)}}
  showS(all.slice(0,10))}catch(e){}},350)}
function cLive(){clearTimeout(cT);const q=$('#cq').value.trim();if(q.length<2){$('#cres').innerHTML='';return}cT=setTimeout(csearch,350)}
function drawS(){const a=stList(),mp=snMap();const nm=s=>mp[s]||knownName(s)||s;
 $('#selS').innerHTML=a.map((c,i)=>`<span class="chip on">${i?`<b onclick="mvS(${i})">◀</b> `:''}${nm(c)}<b onclick="rmS(${i})">✕</b></span>`).join('')||`<small>${L('nic nie wybrano','nothing selected')}</small>`;
 $('#popS').innerHTML=POPS.map(p=>`<span class="chip ${a.includes(p[0])?'on':''}" onclick="tgS('${p[0]}')">${p[1]}</span>`).join('')}
function tgS(s){const a=stList();const i=a.indexOf(s);if(i>=0)a.splice(i,1);else{if(a.length>=8)return toast(L('Maksymalnie 8 spółek','Max. 8 stocks'),false);a.push(s)}setS(a)}
function rmS(i){const a=stList();a.splice(i,1);setS(a)}
function mvS(i){const a=stList();[a[i-1],a[i]]=[a[i],a[i-1]];setS(a)}
function addS(){if(SR.length&&$('#sres').innerHTML){pickS(0);return}const v=$('#sq').value.trim().toUpperCase();if(!v)return;if(!stList().includes(v))tgS(v);$('#sq').value='';$('#sres').innerHTML=''}
function fxList(){return csv($('#fxF').value.toUpperCase())}
function drawFx(){const a=fxList(),b=$('#fxBase').value;
 $('#selF').innerHTML=a.map((c,i)=>`<span class="chip on">${i?`<b onclick="mvF(${i})">◀</b> `:''}${c}<b onclick="rmF(${i})">✕</b></span>`).join('')||`<small>${L('nic nie wybrano','nothing selected')}</small>`;
 $('#fxC').innerHTML=FXL.filter(c=>c!=b).map(c=>`<span class="chip ${a.includes(c)?'on':''}" onclick="tgF('${c}')">${c}</span>`).join('')}
function setF(a){$('#fxF').value=a.slice(0,8).join(',');drawFx()}
function tgF(c){const a=fxList();const i=a.indexOf(c);if(i>=0)a.splice(i,1);else{if(a.length>=8)return toast(L('Maksymalnie 8 walut','Max. 8 currencies'),false);a.push(c)}setF(a)}
function rmF(i){const a=fxList();a.splice(i,1);setF(a)}
function mvF(i){const a=fxList();[a[i-1],a[i]]=[a[i],a[i-1]];setF(a)}
function addF(){const v=$('#fq').value.trim().toUpperCase();if(!v)return;if(!ECB.includes(v))return toast(L('EBC nie publikuje kursu ','ECB does not publish ')+v,false);if(v==$('#fxBase').value)return;if(!fxList().includes(v))tgF(v);$('#fq').value=''}
ECB.forEach(c=>$('#fxBase').insertAdjacentHTML('beforeend',`<option value="${c}">${c}</option>`));
$('#fxBase').onchange=()=>{$('#fxF').value=fxList().filter(c=>c!=$('#fxBase').value).join(',');drawFx()};

function toast(t,ok=true){const e=$('#toast');e.textContent=t;e.style.background=ok?'var(--ok)':'var(--bad)';e.style.display='block';clearTimeout(e._t);e._t=setTimeout(()=>e.style.display='none',2500)}
async function api(u,post){try{const r=await fetch(u,{method:post?'POST':'GET'});toast(r.ok?'OK':L('Błąd ','Error ')+r.status,r.ok);return r}catch(e){toast(L('Brak połączenia','No connection'),false)}}
$$('nav button').forEach(b=>b.onclick=()=>{$$('nav button').forEach(x=>x.classList.toggle('on',x==b));$$('.sec').forEach(s=>s.classList.toggle('on',s.id==b.dataset.s));if(b.dataset.s=='photo')photos()});
function buildLists(){PAGES=LANG?PAGES_EN:PAGES_PL;const DAYS=LANG?DAYS_EN:DAYS_PL;
ORD.forEach(i=>{const p=PAGES[i];$('#pages').insertAdjacentHTML('beforeend',`<label class="ck"><input type="checkbox" class="pg" data-bit="${i}">${p}</label>`);$('#goPage').insertAdjacentHTML('beforeend',`<option value="${i}">${p}</option>`);$('#grp').insertAdjacentHTML('beforeend',`<label class="ck"><input type="checkbox" class="gp" data-bit="${i}">${p}</label>`)});
CI.forEach((c,i)=>$('#cinfo').insertAdjacentHTML('beforeend',`<label class="ck"><input type="checkbox" class="ci" data-bit="${i}">${LANG?c[1]:c[0]}</label>`));}
TZ.forEach(t=>$('#tzSel').insertAdjacentHTML('beforeend',`<option value="${t[0]}">${t[0]}</option>`));
$('#tzSel').onchange=e=>{const t=TZ.find(x=>x[0]==e.target.value);if(t&&t[0]!='custom')$('#tzPosix').value=t[1]};
const m2t=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0'),t2m=t=>{const[a,b]=t.split(':');return a*60+ +b};
function fill(){$$('form.cfg [name]').forEach(e=>{const v=cfg[e.name];if(v===undefined)return;if(e.type=='checkbox')e.checked=!!v;else if(e.dataset.t!==undefined)e.value=m2t(v);else e.value=v});
 $$('.pg').forEach(e=>e.checked=(cfg.pages>>e.dataset.bit)&1);$$('.gp').forEach(e=>e.checked=(cfg.groupMask>>e.dataset.bit)&1);$$('.ci').forEach(e=>e.checked=(cfg.clockInfo>>e.dataset.bit)&1);$$('.cc').forEach(e=>e.checked=((cfg.clockCard??1)>>e.dataset.bit)&1);AL=JSON.parse(JSON.stringify(cfg.alarms||[]));drawAl();$('#updChk').checked=cfg.updCheck!==false;
 bv.textContent=cfg.brightness;vv.textContent=cfg.volume;drawCoins();drawFx();drawS();if(!TZ.find(x=>x[0]==cfg.tzName))$('#tzSel').value='custom';LOCS=JSON.parse(JSON.stringify(cfg.locs||[])).slice(0,6);drawLocs()}
let AL=[];
const escH=t=>String(t).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const dfmt=n=>String(n).replace(/(\d{4})(\d\d)(\d\d)/,'$1-$2-$3');
function drawAl(){const DAYS=LANG?DAYS_EN:DAYS_PL,M=[L('Codziennie','Every day'),L('Wybrane dni tygodnia','Chosen weekdays'),L('Jednorazowo','Once')];
 $('#alarms').innerHTML=AL.map((a,i)=>`<div style="border:1px solid var(--card2);border-radius:10px;padding:8px;margin-bottom:8px">
 <div class="row" style="gap:8px;align-items:center;flex-wrap:wrap">
 <label class="ck" style="margin:0"><input type="checkbox" ${a.on?'checked':''} onchange="AL[${i}].on=this.checked">${L('wł.','on')}</label>
 <input type="time" value="${m2t(a.t)}" onchange="AL[${i}].t=t2m(this.value||'00:00')" style="width:140px">
 <select onchange="AL[${i}].m=+this.value;if(AL[${i}].m==2)AL[${i}].dt=0;drawAl()" style="width:auto">${M.map((t,k)=>`<option value="${k}" ${a.m==k?'selected':''}>${t}</option>`).join('')}</select>
 <input placeholder="${L('Nazwa (opcjonalnie)','Name (optional)')}" maxlength="24" value="${escH(a.l||'')}" oninput="AL[${i}].l=this.value" style="flex:1;min-width:120px">
 <button type="button" class="btn sec2" style="margin:0" onclick="AL.splice(${i},1);drawAl()">✕</button></div>
 ${a.m==1?`<div class="row" style="margin-top:6px">${DAYS.map((d,k)=>`<label class="ck" style="margin:0 8px 0 0"><input type="checkbox" ${(a.d>>k)&1?'checked':''} onchange="AL[${i}].d^=${1<<k}">${d}</label>`).join('')}</div>`:''}
 ${a.m==2?`<div class="row" style="margin-top:6px;align-items:center;gap:8px"><small>${L('Dzień (puste = najbliższy raz)','Day (empty = next time)')}</small><input type="date" value="${a.dt?dfmt(a.dt):''}" onchange="AL[${i}].dt=this.value?+this.value.replace(/-/g,''):0" style="width:170px"></div>`:''}
 </div>`).join('')||`<small>${L('Brak alarmów.','No alarms yet.')}</small>`;
 $('#alAdd').disabled=AL.length>=5}
function addAlarm(){if(AL.length<5){AL.push({on:true,t:420,m:0,d:31,dt:0,l:''});drawAl()}}
async function load(){cfg=await (await fetch('/api/config')).json();fill()}
async function save(){const o={};$$('form.cfg [name]').forEach(e=>{if(e.type=='checkbox')o[e.name]=e.checked;else if(e.dataset.t!==undefined)o[e.name]=t2m(e.value||'00:00');else if(e.type=='number'||e.type=='range'||e.dataset.n!==undefined)o[e.name]=Number(e.value);else o[e.name]=e.value});
 o.pages=$$('.pg').reduce((a,e)=>a|(e.checked?1<<e.dataset.bit:0),0);o.groupMask=$$('.gp').reduce((a,e)=>a|(e.checked?1<<e.dataset.bit:0),0);o.clockInfo=$$('.ci').reduce((a,e)=>a|(e.checked?1<<e.dataset.bit:0),0);o.clockCard=$$('.cc').reduce((a,e)=>a|(e.checked?1<<e.dataset.bit:0),0)||1;o.locs=LOCS.map(l=>({n:String(l.n).slice(0,32),a:+l.a,o:+l.o}));o.alarms=AL.map(a=>({on:!!a.on,t:a.t|0,m:a.m|0,d:(a.d&127)||31,dt:a.dt||0,l:(a.l||'').slice(0,24)}));
 let r,j={};try{r=await fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)});j=await r.json()}catch(e){}
 if(!r||!r.ok||!j.ok){toast(L('Nie zapisano – spróbuj ponownie','Not saved – please try again')+(r?' ('+r.status+')':''),false);return false}
 toast(j.reboot?L('Zapisano – restart…','Saved – restarting…'):L('Zapisano','Saved'));if(j.reboot)setTimeout(()=>location.reload(),8000);load();return true}
async function scan(){$('#scanst').textContent=L('skanowanie…','scanning…');const j=await (await fetch('/api/scan')).json();$('#ssids').innerHTML=j.map(n=>`<option value="${n.ssid}">${n.rssi} dBm · ${n.band}</option>`).join('');$('#scanst').textContent=j.length+L(' sieci – wybierz z listy w polu SSID',' networks – pick one in the SSID field')}
let LOCS=[];
function esc(t){return String(t).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]))}
function drawLocs(){const la=+$('[name=lat]').value,lo=+$('[name=lon]').value;
 $('#locList').innerHTML=LOCS.length?LOCS.map((l,i)=>`<div class="loc${Math.abs(l.a-la)<5e-4&&Math.abs(l.o-lo)<5e-4?' on':''}" data-i="${i}"><b>${esc(l.n)}</b><small>${(+l.a).toFixed(2)}, ${(+l.o).toFixed(2)}</small><button type="button" class="x" title="${L('Usuń','Remove')}" data-x="${i}">✕</button></div>`).join(''):`<small>${L('Brak zapisanych lokalizacji – wyszukaj miasto i kliknij „Dodaj bieżącą do listy”.','No saved locations yet – search for a city and click “Add current to the list”.')}</small>`;
 $$('#locList .loc').forEach(d=>d.onclick=e=>{if(e.target.dataset.x!==undefined){LOCS.splice(+e.target.dataset.x,1);drawLocs();return}
  const l=LOCS[+d.dataset.i];$('[name=city]').value=l.n;$('[name=lat]').value=l.a;$('[name=lon]').value=l.o;drawLocs()});
 $('#locAddB').disabled=LOCS.length>=6}
function locAdd(){const n=$('[name=city]').value.trim(),a=+$('[name=lat]').value,o=+$('[name=lon]').value;
 if(!n||isNaN(a)||isNaN(o)||Math.abs(a)>90||Math.abs(o)>180){toast(L('Najpierw wyszukaj miasto albo wpisz nazwę i współrzędne','Search for a city or enter a name and coordinates first'),false);return}
 if(LOCS.length>=6){toast(L('Lista jest pełna (6) – usuń którąś lokalizację','The list is full (6) – remove a location first'),false);return}
 if(LOCS.some(l=>Math.abs(l.a-a)<5e-4&&Math.abs(l.o-o)<5e-4)){toast(L('Ta lokalizacja jest już na liście','This location is already on the list'),false);return}
 LOCS.push({n:n.slice(0,32),a,o});drawLocs();toast(L('Dodano – kliknij „Zapisz”','Added – click “Save”'))}
async function geo(){const q=$('#q').value;if(!q)return;try{const j=await (await fetch('https://geocoding-api.open-meteo.com/v1/search?count=6&language=pl&name='+encodeURIComponent(q))).json();
 $('#geores').innerHTML=(j.results||[]).map(r=>`<div data-r='${JSON.stringify({n:r.name,a:r.latitude,o:r.longitude,t:r.timezone})}'>${r.name}, ${r.admin1||''} ${r.country||''} <small>(${r.latitude.toFixed(2)}, ${r.longitude.toFixed(2)})</small></div>`).join('')||L('Nie znaleziono','Not found');
 $$('#geores div[data-r]').forEach(d=>d.onclick=()=>{const r=JSON.parse(d.dataset.r);$('[name=city]').value=r.n;$('[name=lat]').value=r.a;$('[name=lon]').value=r.o;const t=TZ.find(x=>x[0]==r.t);if(t){$('#tzSel').value=t[0];$('#tzPosix').value=t[1]}$('#geores').innerHTML='';drawLocs()})}catch(e){toast(L('Wyszukiwanie wymaga internetu w przeglądarce','Search needs internet access in your browser'),false)}}
async function notify(){const c=$('#nC').value.slice(1);await api(`/api/notify?title=${encodeURIComponent($('#nT').value)}&text=${encodeURIComponent($('#nX').value)}&color=${c}&beep=${$('#nS').checked?1:0}`)}
async function status(){try{const s=await (await fetch('/api/status')).json();updShow(s.upd,s.fw);$('#hst').innerHTML=`${s.time}<br>${s.ip} · ${s.band}`;
 const up=s.uptime,d=Math.floor(up/86400),h=Math.floor(up%86400/3600),m=Math.floor(up%3600/60);
 $('#stat').innerHTML=Object.entries({[L('Wersja','Version')]:s.fw,[L('Strona','Page')]:PAGES[s.page],'Wi-Fi':`${s.ssid} (${s.rssi} dBm, ${L('kanał','channel')} ${s.ch}, ${s.band})`,[L('Adres','Address')]:`${s.ip} · http://${s.host}.local`,'Hotspot':s.svcAp?`${L('włączony','on')} – ${s.svcSsid}, http://192.168.4.1`:L('wyłączony','off'),[L('Czas pracy','Uptime')]:`${d} d ${h} h ${m} min`,[L('Pamięć RAM','RAM')]:`${(s.heap/1024).toFixed(0)} kB ${L('wolne','free')}`+(s.heapMax?` · ${L('największy blok','largest block')} ${(s.heapMax/1024).toFixed(0)} kB · min ${(s.heapMin/1024).toFixed(0)} kB`:''),'PSRAM':`${(s.psram/1048576).toFixed(1)} MB ${L('wolne','free')}`,[L('Pamięć plików','Storage')]:`${(s.fsUsed/1048576).toFixed(1)} / ${(s.fsTotal/1048576).toFixed(1)} MB`,[L('Karta SD','SD card')]:s.sd?L('wykryta','detected'):L('brak','none'),[L('Temp. układu','Chip temp.')]:s.chipT.toFixed(1)+' °C',[L('Pogoda','Weather')]:s.wx?(s.wx.ok?`${escH(s.wx.src)} · ${L('aktualizacja','updated')} ${Math.round(s.wx.age/60)} min ${L('temu','ago')}`+(s.wx.err?` <span style="color:#f0b429">(${escH(s.wx.err)})</span>`:''):`<span style="color:#f87171">${escH(s.wx.err||L('pobieranie…','loading…'))}</span>`):'–'},...(s.netErr?{[L('Ostatni błąd połączenia','Last connection error')]:`<span style="color:#f0b429">${escH(s.netErr)}</span>`}:{})).map(([k,v])=>`<b>${k}</b><span>${v}</span>`).join('');
 $('#goPage').value=s.page}catch(e){}}
let UPD=null,updBusy=false;
function updShow(u,fw){if(!u)return;UPD=u;const b=$('#updBox');if(!b)return;
 if(updBusy)return;
 if(u.avail){b.innerHTML=`<b style="color:var(--ac)">${L('Dostępna wersja','Version')} ${escH(u.latest)}${L('',' is available')}</b> · ${L('masz','you have')} ${escH(fw)}<pre style="white-space:pre-wrap;max-height:180px;overflow:auto;font-size:12px;opacity:.85;margin:6px 0 0">${escH(u.notes||'')}</pre>`;$('#updInst').style.display=''}
 else{b.innerHTML=u.checked?`✓ ${L('Masz najnowszą wersję','You have the latest version')} (${escH(fw)})`:(u.code?`${L('Nie udało się sprawdzić (HTTP ','Could not check (HTTP ')}${u.code})`:L('Jeszcze nie sprawdzano.','Not checked yet.'));$('#updInst').style.display='none'}
 const bn=$('#updBanner');if(bn)bn.style.display=u.avail?'':'none',bn&&(bn.querySelector('b').textContent=u.latest||'')}
async function updCheck(){$('#updBox').textContent=L('Sprawdzam…','Checking…');try{const r=await (await fetch('/api/update/check')).json();updShow(r,r.current)}catch(e){$('#updBox').textContent=L('Błąd połączenia','Connection error')}}
async function updInstall(){if(!UPD||!UPD.avail)return;if(!confirm(L('Zainstalować wersję ','Install version ')+UPD.latest+'?'))return;
 updBusy=true;$('#updInst').style.display='none';$('#updBox').textContent=L('Pobieranie i instalacja – zobaczysz postęp na ekranie urządzenia. Strona odświeży się sama.','Downloading and installing – the device screen shows the progress. This page will reload by itself.');
 try{await fetch('/api/update/install',{method:'POST'})}catch(e){}
 const want=UPD.latest.replace(/^v/,'');let n=0;const t=setInterval(async()=>{n++;try{const s=await (await fetch('/api/status')).json();if(s.fw==want){clearInterval(t);location.reload()}}catch(e){}if(n>60){clearInterval(t);updBusy=false;$('#updBox').textContent=L('Nie widać nowej wersji – sprawdź ekran urządzenia.','The new version did not show up – check the device screen.')}},4000)}
async function saveUpdChk(){try{await fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({updCheck:$('#updChk').checked})})}catch(e){}}
function shot(){if($('#live').checked&&$('#home').classList.contains('on')&&!document.hidden)$('#shot').src='/api/screenshot.bmp?t='+Date.now()}
$('#shot').onload=()=>setTimeout(shot,window.LD_TUNNEL?4000:1500);$('#shot').onerror=()=>setTimeout(shot,4000);$('#live').onchange=shot;
async function photos(){const j=await (await fetch('/api/photos')).json();$('#fsinfo').textContent=`${L('Pamięć','Storage')}: ${(j.fsUsed/1048576).toFixed(1)} / ${(j.fsTotal/1048576).toFixed(1)} MB · ${j.files.length} ${L('zdjęć','photos')}`;
 $('#plist').innerHTML=j.files.map(f=>`<div><img loading="lazy" src="/photo?p=${encodeURIComponent(f.p)}"><span>${f.src=='sd'?'💾 ':''}${f.n} <a onclick="delp('${f.p}')">${L('usuń','delete')}</a></span></div>`).join('')}
async function delp(p){if(!confirm(L('Usunąć?','Delete?')))return;await fetch('/api/photo?p='+encodeURIComponent(p),{method:'DELETE'});photos()}
function resize(file){return new Promise((ok,err)=>{const img=new Image();img.onload=()=>{const c=document.createElement('canvas');c.width=320;c.height=240;const x=c.getContext('2d');
 const s=Math.max(320/img.width,240/img.height),w=img.width*s,h=img.height*s;x.fillStyle='#000';x.fillRect(0,0,320,240);x.drawImage(img,(320-w)/2,(240-h)/2,w,h);c.toBlob(ok,'image/jpeg',0.88);URL.revokeObjectURL(img.src)};img.onerror=err;img.src=URL.createObjectURL(file)})}
async function upload(){const fl=[...$('#files').files];if(!fl.length)return;let i=0;for(const f of fl){$('#upst').textContent=`${++i}/${fl.length}: ${f.name}`;
 try{const b=await resize(f);const fd=new FormData();const n=(f.name.replace(/\.[^.]+$/,'').replace(/[^a-zA-Z0-9_-]/g,'_').slice(0,24)||'img')+'.jpg';fd.append('file',b,n);
 const r=await fetch('/api/photo?dest='+$('#dest').value,{method:'POST',body:fd});if(!r.ok)throw 0}catch(e){toast(L('Błąd: ','Error: ')+f.name,false)}$('#upb').style.width=(i*100/fl.length)+'%'}
 $('#upst').textContent=L('Gotowe','Done');photos()}
async function restore(f){if(!f)return;let j;try{j=JSON.parse(await f.text())}catch(e){return toast(L('To nie jest plik JSON','Not a JSON file'),false)}
 if(j._app!=='Lumen Desk')return toast(L('To nie jest kopia Lumen Desk','Not a Lumen Desk backup'),false);
 if(!confirm(L('Przywrócić ustawienia z kopii? Urządzenie uruchomi się ponownie.','Restore settings from this backup? The device will restart.')))return;
 const r=await fetch('/api/restore',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(j)});
 toast(r.ok?L('Przywrócono – restart…','Restored – restarting…'):L('Błąd przywracania','Restore failed'),r.ok);if(r.ok)setTimeout(()=>location.reload(),9000)}
function ota(){const f=$('#fw').files[0];if(!f)return;const x=new XMLHttpRequest(),fd=new FormData();fd.append('fw',f);x.upload.onprogress=e=>$('#otab').style.width=(e.loaded*100/e.total)+'%';
 x.onload=()=>{$('#otast').textContent=x.status==200?L('Zaktualizowano! Restart…','Updated! Restarting…'):L('Błąd: ','Error: ')+x.responseText;if(x.status==200)setTimeout(()=>location.reload(),10000)};x.open('POST','/update');x.send(fd);$('#otast').textContent=L('Wysyłanie…','Uploading…')}
(async()=>{try{cfg=await (await fetch('/api/config')).json()}catch(e){}LANG=cfg.lang==1?1:0;$('#langBtn').textContent=LANG?'PL':'EN';
 buildLists();translateDom();if(LANG){$('#nT').value='Hello!';$('#nX').value='This is a test notification'}fill();status();setInterval(status,5000);shot()})();
</script></body></html>)HTML";

// Strona trybu konfiguracji (portal po połączeniu z AP urządzenia)
static const char SETUP_HTML[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="pl"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Lumen Desk – konfiguracja</title>
<style>body{font-family:system-ui,sans-serif;background:#0d1117;color:#e6edf3;max-width:420px;margin:0 auto;padding:20px}h1{font-size:20px}
label{display:block;color:#8b949e;font-size:13px;margin:12px 0 4px}input,select{width:100%;box-sizing:border-box;padding:11px;border-radius:8px;border:1px solid #30363d;background:#161b22;color:#e6edf3;font-size:15px}
button{width:100%;margin-top:18px;padding:12px;border:0;border-radius:8px;background:#00c8ff;color:#001018;font-weight:700;font-size:16px}.n{padding:10px;border-bottom:1px solid #30363d;cursor:pointer;display:flex;justify-content:space-between}small{color:#8b949e}</style></head><body>
<div style="display:flex;justify-content:space-between;align-items:center"><h1>Lumen Desk – Wi-Fi</h1><select id="lg" style="width:auto" onchange="lang(this.value)"><option value="1">English</option><option value="0">Polski</option></select></div><p><small data-t="intro">Wybierz sieć domową. Obsługiwane są sieci 2.4 GHz i 5 GHz.</small></p>
<div id="l"><small data-t="scan">Skanowanie…</small></div>
<label>SSID</label><input id="s"><label data-t="pass">Hasło</label><input id="p" type="password">
<button onclick="go()" data-t="go">Połącz i zapisz</button><p id="m"></p>
<p><small data-t="later">Pozostałe ustawienia (miasto, strony, zdjęcia) zmienisz później pod adresem urządzenia w sieci domowej – pokaże się na ekranie.</small></p>
<script>
const TX={intro:["Wybierz sieć domową. Obsługiwane są sieci 2.4 GHz i 5 GHz.","Choose your home network. Both 2.4 GHz and 5 GHz are supported."],scan:["Skanowanie…","Scanning…"],pass:["Hasło","Password"],go:["Połącz i zapisz","Connect and save"],
later:["Pozostałe ustawienia (miasto, strony, zdjęcia) zmienisz później pod adresem urządzenia w sieci domowej – pokaże się na ekranie.","You can change everything else (city, pages, photos) later at the device address on your home network – it will be shown on the screen."],
done:["Zapisano. Urządzenie uruchamia się ponownie i łączy z siecią…","Saved. The device is restarting and joining your network…"]};
let LG=1; // domyślnie angielski – użytkownik może zmienić
function lang(v){LG=+v;document.getElementById('lg').value=LG;document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t][LG])}
lang(LG);
fetch('/api/scan').then(r=>r.json()).then(j=>{document.getElementById('l').innerHTML=j.map(n=>`<div class="n" onclick="document.getElementById('s').value='${n.ssid.replace(/'/g,"\\'")}'"><span>${n.ssid}</span><small>${n.band} · ${n.rssi} dBm${n.open?'':' 🔒'}</small></div>`).join('')});
function go(){fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({ssid:document.getElementById('s').value,pass:document.getElementById('p').value,lang:LG})}).then(()=>{document.getElementById('m').textContent=TX.done[LG]})}
</script></body></html>)HTML";
