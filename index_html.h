const char indexHTML[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="de">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Adventskranz Steuerung</title>
  <style>
    /* Farbvariablen für ein einheitliches, dunkles Design */
    :root {
      --bg: #0e0d12;
      --surface: #17151f;
      --surface-hover: #1f1c29;
      --border: rgba(255, 255, 255, 0.07);
      --border-lit: rgba(255, 180, 75, 0.32);
      --text: #f3efe6;
      --muted: #8b8594;
    }

    * {
      box-sizing: border-box;
      margin: 0;
      padding: 0;
    }

    body {
      min-height: 100vh;
      background:
        radial-gradient(circle at 50% -10%, rgba(255, 165, 65, 0.12), transparent 55%),
        var(--bg);
      color: var(--text);
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      display: flex;
      flex-direction: column;
      align-items: center;
      padding: 36px 20px 48px;
      -webkit-tap-highlight-color: transparent;
    }

    header {
      width: 100%;
      max-width: 820px;
      display: flex;
      flex-wrap: wrap;
      justify-content: space-between;
      align-items: center;
      gap: 16px;
      margin-bottom: 36px;
    }

    .title-group h1 {
      font-size: 1.5rem;
      font-weight: 600;
      letter-spacing: -0.02em;
    }

    .subtitle {
      font-size: 0.85rem;
      color: var(--muted);
      margin-top: 4px;
      display: flex;
      align-items: center;
      gap: 8px;
    }

    /* Verbindungsindikator (Grün = Verbunden, Rot = Getrennt) */
    .conn-dot {
      width: 7px;
      height: 7px;
      border-radius: 50%;
      background: #4ade80;
      box-shadow: 0 0 8px rgba(74, 222, 128, 0.6);
      transition: background 0.3s, box-shadow 0.3s;
    }

    .conn-dot.offline {
      background: #f87171;
      box-shadow: 0 0 8px rgba(248, 113, 113, 0.6);
    }

    .controls {
      display: flex;
      gap: 10px;
    }

    .ctrl-btn {
      background: var(--surface);
      color: var(--text);
      border: 1px solid var(--border);
      border-radius: 999px;
      padding: 9px 16px;
      font-size: 0.85rem;
      font-weight: 500;
      cursor: pointer;
      transition: background 0.2s, border-color 0.2s, transform 0.12s;
    }

    .ctrl-btn:hover {
      background: var(--surface-hover);
      border-color: rgba(255, 255, 255, 0.16);
    }

    .ctrl-btn:active {
      transform: scale(0.97);
    }

    .ctrl-btn.primary {
      border-color: rgba(255, 174, 66, 0.3);
      color: #ffd38a;
    }

    /* Flexibles Grid für beliebig viele Kerzen */
    .candle-grid {
      width: 100%;
      max-width: 820px;
      display: flex;
      flex-wrap: wrap;
      justify-content: center;
      gap: 20px;
    }

    .candle-card {
      position: relative;
      width: 175px;
      padding: 22px 16px 20px;
      background: var(--surface);
      border: 1px solid var(--border);
      border-radius: 22px;
      display: flex;
      flex-direction: column;
      align-items: center;
      cursor: pointer;
      color: inherit;
      font: inherit;
      overflow: hidden;
      transition: transform 0.2s ease, border-color 0.35s ease, box-shadow 0.45s ease, background 0.25s ease;
    }

    .candle-card:hover {
      transform: translateY(-3px);
      background: var(--surface-hover);
    }

    .candle-card:active {
      transform: scale(0.98);
    }

    .candle-card.is-on {
      border-color: var(--border-lit);
      box-shadow:
        0 14px 36px -14px rgba(255, 145, 35, 0.28),
        inset 0 1px 0 rgba(255, 210, 140, 0.15);
    }

    /* Bühne für Kerzenkörper und Flamme */
    .candle-stage {
      position: relative;
      width: 100px;
      height: 150px;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: flex-end;
      margin-bottom: 14px;
    }

    /* Warmes Umgebungslicht hinter der Flamme */
    .ambient-glow {
      position: absolute;
      top: 4px;
      width: 120px;
      height: 120px;
      border-radius: 50%;
      background: radial-gradient(
        circle,
        rgba(255, 178, 70, 0.42) 0%,
        rgba(255, 120, 25, 0.16) 42%,
        transparent 72%
      );
      opacity: 0;
      transform: scale(0.6);
      pointer-events: none;
      transition: opacity 0.45s ease, transform 0.45s ease;
    }

    .candle-card.is-on .ambient-glow {
      opacity: 1;
      transform: scale(1);
      animation: glowPulse 2.4s ease-in-out infinite alternate;
    }

    /* Flammen-Container */
    .flame-wrap {
      position: relative;
      width: 26px;
      height: 46px;
      margin-bottom: -4px;
      transform-origin: 50% 95%;
      transform: scale(0);
      opacity: 0;
      transition: transform 0.35s cubic-bezier(0.22, 1, 0.36, 1), opacity 0.25s ease;
      z-index: 3;
    }

    .candle-card.is-on .flame-wrap {
      transform: scale(1);
      opacity: 1;
    }

    /* Äußere gelb-orange Flamme */
    .flame-outer {
      position: absolute;
      inset: 0;
      background: linear-gradient(
        to top,
        #ff6a00 0%,
        #ffa61c 45%,
        #ffe066 82%,
        #fff7d6 100%
      );
      border-radius: 50% 50% 38% 38% / 65% 65% 35% 35%;
      box-shadow:
        0 0 14px rgba(255, 160, 30, 0.85),
        0 0 32px rgba(255, 110, 15, 0.45);
      transform-origin: 50% 92%;
      animation: flameFlicker 1.7s ease-in-out infinite;
    }

    /* Innerer heißer Flammenkern */
    .flame-inner {
      position: absolute;
      bottom: 4px;
      left: 50%;
      width: 11px;
      height: 22px;
      transform: translateX(-50%);
      background: linear-gradient(
        to top,
        rgba(85, 155, 255, 0.75) 0%,
        #fff4b8 40%,
        #ffffff 100%
      );
      border-radius: 50% 50% 42% 42% / 65% 65% 35% 35%;
      filter: blur(0.4px);
      transform-origin: 50% 95%;
      animation: coreFlicker 1.3s ease-in-out infinite alternate;
    }

    /* Rauchwolken beim Auspusten der Kerze */
    .smoke {
      position: absolute;
      bottom: 84px;
      left: 50%;
      width: 8px;
      height: 8px;
      margin-left: -4px;
      border-radius: 50%;
      background: rgba(215, 210, 225, 0.55);
      filter: blur(3px);
      opacity: 0;
      pointer-events: none;
      z-index: 4;
    }

    .candle-card.just-blown-out .smoke.s1 {
      animation: smokeRise 1.25s ease-out forwards;
    }

    .candle-card.just-blown-out .smoke.s2 {
      animation: smokeRiseAlt 1.45s ease-out 0.12s forwards;
    }

    /* Docht */
    .wick {
      position: relative;
      width: 3px;
      height: 11px;
      background: linear-gradient(to top, #2c2623, #4a3f38);
      border-radius: 2px;
      margin-bottom: -2px;
      z-index: 2;
      transition: box-shadow 0.3s ease;
    }

    .candle-card.is-on .wick {
      background: linear-gradient(to top, #2c2623, #ff9933);
      box-shadow: 0 -2px 6px rgba(255, 160, 40, 0.9);
    }

    /* Wachskörper */
    .wax {
      position: relative;
      width: 48px;
      height: 78px;
      border-radius: 10px 10px 6px 6px / 6px 6px 6px 6px;
      background: linear-gradient(
        90deg,
        #cfc3ae 0%,
        #f2eadc 35%,
        #e5dac5 72%,
        #bcae97 100%
      );
      box-shadow:
        inset 0 6px 10px rgba(255, 255, 255, 0.35),
        0 8px 16px rgba(0, 0, 0, 0.45);
      z-index: 1;
    }

    /* Lichtschein der Flamme auf der Oberseite des Wachses */
    .wax::before {
      content: "";
      position: absolute;
      inset: 0;
      border-radius: inherit;
      background: radial-gradient(
        ellipse at 50% 0%,
        rgba(255, 185, 75, 0.58) 0%,
        rgba(255, 150, 40, 0.12) 48%,
        transparent 75%
      );
      opacity: 0;
      transition: opacity 0.4s ease;
    }

    .candle-card.is-on .wax::before {
      opacity: 1;
    }

    .wax-drip {
      position: absolute;
      top: 4px;
      right: 9px;
      width: 7px;
      height: 18px;
      border-radius: 0 0 6px 6px;
      background: linear-gradient(to bottom, #f5efe3, #dfd3bc);
      box-shadow: 0 2px 3px rgba(0, 0, 0, 0.12);
    }

    .candle-base {
      width: 64px;
      height: 7px;
      margin-top: -2px;
      border-radius: 50%;
      background: radial-gradient(ellipse, rgba(0, 0, 0, 0.6), transparent 72%);
    }

    .candle-name {
      font-size: 0.98rem;
      font-weight: 600;
      letter-spacing: 0.01em;
      margin-bottom: 6px;
    }

    .candle-status {
      font-size: 0.76rem;
      font-weight: 500;
      color: var(--muted);
      padding: 3px 10px;
      border-radius: 999px;
      background: rgba(255, 255, 255, 0.04);
      transition: color 0.3s ease, background 0.3s ease;
    }

    .candle-card.is-on .candle-status {
      color: #ffd38a;
      background: rgba(255, 174, 66, 0.14);
    }

    /* Keyframe-Animationen für Flackern und Rauch */
    @keyframes flameFlicker {
      0%   { transform: scaleX(1)    scaleY(1)    skewX(0deg); }
      20%  { transform: scaleX(0.95) scaleY(1.06) skewX(-2.5deg); }
      42%  { transform: scaleX(1.04) scaleY(0.96) skewX(2deg); }
      65%  { transform: scaleX(0.97) scaleY(1.05) skewX(-1.5deg); }
      82%  { transform: scaleX(1.03) scaleY(0.98) skewX(2.2deg); }
      100% { transform: scaleX(1)    scaleY(1)    skewX(0deg); }
    }

    @keyframes coreFlicker {
      0%   { transform: translateX(-50%) scale(0.96, 1.02); }
      50%  { transform: translateX(-48%) scale(1.04, 0.96); }
      100% { transform: translateX(-52%) scale(0.98, 1.04); }
    }

    @keyframes glowPulse {
      0%   { opacity: 0.82; transform: scale(0.95); }
      100% { opacity: 1;    transform: scale(1.07); }
    }

    @keyframes smokeRise {
      0%   { opacity: 0.65; transform: translate(0, 0) scale(0.8); }
      45%  { opacity: 0.4;  transform: translate(7px, -26px) scale(1.9); }
      100% { opacity: 0;    transform: translate(-5px, -62px) scale(3.1); }
    }

    @keyframes smokeRiseAlt {
      0%   { opacity: 0.5;  transform: translate(0, 0) scale(0.7); }
      50%  { opacity: 0.3;  transform: translate(-8px, -30px) scale(2.1); }
      100% { opacity: 0;    transform: translate(6px, -68px) scale(3.4); }
    }

    @media (max-width: 440px) {
      .candle-card {
        width: calc(50% - 10px);
        min-width: 145px;
      }
    }
  </style>
</head>
<body>
  <header>
    <div class="title-group">
      <h1>Adventskranz Steuerung</h1>
      <div class="subtitle">
        <span id="connDot" class="conn-dot"></span>
        <span id="statusText">Verbinde …</span>
      </div>
    </div>
    <div class="controls">
      <button type="button" class="ctrl-btn primary" onclick="setAll(1)">Alle an</button>
      <button type="button" class="ctrl-btn" onclick="setAll(0)">Alle aus</button>
    </div>
  </header>

  <main id="candleGrid" class="candle-grid"></main>

  <script>
    // Referenzen auf die wichtigsten DOM-Elemente
    var grid = document.getElementById('candleGrid');
    var connDot = document.getElementById('connDot');
    var statusText = document.getElementById('statusText');

    // Speichert die erzeugten HTML-Karten und den vorherigen Schaltzustand pro Kerze
    var candleElements = new Map();
    var candleStates = new Map();
    var isRequestPending = false;

    /**
     * Erzeugt das HTML-Button-Element für eine einzelne Kerze.
     */
    function createCandleCard(led) {
      var btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'candle-card';
      btn.dataset.id = led.id;

      // Leichte Zeitverschiebung pro Kerze, damit die Flammen asynchron flackern
      var delay = ((led.id * 0.37) % 1.4).toFixed(2);

      btn.innerHTML =
        '<div class="candle-stage">' +
          '<div class="ambient-glow" style="animation-delay: -' + delay + 's"></div>' +
          '<div class="smoke s1"></div>' +
          '<div class="smoke s2"></div>' +
          '<div class="flame-wrap">' +
            '<div class="flame-outer" style="animation-delay: -' + delay + 's"></div>' +
            '<div class="flame-inner" style="animation-delay: -' + delay + 's"></div>' +
          '</div>' +
          '<div class="wick"></div>' +
          '<div class="wax">' +
            '<div class="wax-drip"></div>' +
          '</div>' +
          '<div class="candle-base"></div>' +
        '</div>' +
        '<div class="candle-name"></div>' +
        '<div class="candle-status">Aus</div>';

      // Kerzenname sicher als Text einfügen (verhindert HTML-Injection)
      btn.querySelector('.candle-name').textContent = led.name;

      // Klick-Event zum Umschalten der jeweiligen Kerze registrieren
      btn.addEventListener('click', function() {
        toggleCandle(led.id);
      });

      return btn;
    }

    /**
     * Aktualisiert die Oberfläche anhand des vom ESP8266 empfangenen JSON-Arrays.
     */
    function renderLeds(leds) {
      // Falls sich die Anzahl der Kerzen geändert hat, Grid einmalig neu aufbauen
      if (candleElements.size !== leds.length) {
        grid.innerHTML = '';
        candleElements.clear();
        candleStates.clear();

        for (var i = 0; i < leds.length; i++) {
          var card = createCandleCard(leds[i]);
          grid.appendChild(card);
          candleElements.set(leds[i].id, card);
        }
      }

      var litCount = 0;

      for (var j = 0; j < leds.length; j++) {
        var led = leds[j];
        var cardElement = candleElements.get(led.id);
        if (!cardElement) {
          continue;
        }

        var isOn = (led.state === 1);
        var prevState = candleStates.get(led.id);

        if (isOn) {
          litCount++;
        }

        // Anzeigename aktualisieren, falls geändert
        var nameEl = cardElement.querySelector('.candle-name');
        if (nameEl.textContent !== led.name) {
          nameEl.textContent = led.name;
        }

        // Rauch-Animation nur starten, wenn die Kerze gerade von AN auf AUS geschaltet wurde
        if (prevState === true && !isOn) {
          triggerSmokeAnimation(cardElement);
        }

        // CSS-Klasse "is-on" setzen oder entfernen
        if (isOn) {
          cardElement.classList.add('is-on');
          cardElement.querySelector('.candle-status').textContent = 'Leuchtet';
        } else {
          cardElement.classList.remove('is-on');
          cardElement.querySelector('.candle-status').textContent = 'Aus';
        }

        cardElement.setAttribute('aria-pressed', String(isOn));
        candleStates.set(led.id, isOn);
      }

      connDot.classList.remove('offline');
      statusText.textContent = litCount + ' von ' + leds.length + ' an';
    }

    /**
     * Startet die CSS-Rauchfahne für 1,6 Sekunden nach dem Auspusten einer Kerze.
     */
    function triggerSmokeAnimation(cardElement) {
      cardElement.classList.remove('just-blown-out');
      void cardElement.offsetWidth; // Erzwingt Reflow zum Neustarten der CSS-Animation
      cardElement.classList.add('just-blown-out');

      setTimeout(function() {
        cardElement.classList.remove('just-blown-out');
      }, 1600);
    }

    /**
     * Fragt zyklisch per AJAX (Fetch-API) den aktuellen Status vom ESP8266 ab.
     */
    async function fetchLeds() {
      if (isRequestPending) {
        return;
      }

      try {
        var response = await fetch('/api/leds', { cache: 'no-store' });
        if (!response.ok) {
          throw new Error('HTTP-Fehler: ' + response.status);
        }
        var leds = await response.json();
        renderLeds(leds);
      } catch (error) {
        connDot.classList.add('offline');
        statusText.textContent = 'Keine Verbindung';
      }
    }

    /**
     * Sendet einen AJAX-Befehl zum Umschalten einer einzelnen Kerze.
     */
    async function toggleCandle(id) {
      isRequestPending = true;
      try {
        var url = '/api/led?id=' + encodeURIComponent(id) + '&state=toggle';
        var response = await fetch(url, { cache: 'no-store' });
        if (!response.ok) {
          throw new Error('HTTP-Fehler: ' + response.status);
        }
        var leds = await response.json();
        renderLeds(leds);
      } catch (error) {
        connDot.classList.add('offline');
        statusText.textContent = 'Fehler beim Schalten';
      } finally {
        isRequestPending = false;
      }
    }

    /**
     * Sendet einen AJAX-Befehl zum gleichzeitigen Ein- oder Ausschalten aller Kerzen.
     */
    async function setAll(state) {
      isRequestPending = true;
      try {
        var url = '/api/all?state=' + encodeURIComponent(state);
        var response = await fetch(url, { cache: 'no-store' });
        if (!response.ok) {
          throw new Error('HTTP-Fehler: ' + response.status);
        }
        var leds = await response.json();
        renderLeds(leds);
      } catch (error) {
        connDot.classList.add('offline');
        statusText.textContent = 'Fehler beim Schalten';
      } finally {
        isRequestPending = false;
      }
    }

    // Initiales Laden beim Öffnen der Seite + regelmäßige Synchronisation alle 1,5 Sekunden
    fetchLeds();
    setInterval(fetchLeds, 1500);
  </script>
</body>
</html>
)=====";