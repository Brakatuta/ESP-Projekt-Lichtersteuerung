# ESP8266 Adventskranz – Projektdokumentation

## Inhaltsverzeichnis

1. [Kurzbeschreibung](#1-kurzbeschreibung)
2. [Hardware und Aufbau](#2-hardware-und-aufbau)
3. [Schaltplan](#3-schaltplan)
4. [Betriebsströme der LEDs](#4-betriebsströme-der-leds)
5. [Software](#5-software)
6. [Kommunikation zwischen ESP8266 und Browser](#6-kommunikation-zwischen-esp8266-und-browser)
7. [Visualisierung im Webinterface](#7-visualisierung-im-webinterface)
8. [Flackereffekt](#8-flackereffekt)
9. [Fazit](#9-fazit)
10. [Quellenangaben](#10-quellenangaben)
11. [Anhang](#11-anhang)

## 1. Kurzbeschreibung

Adventskranz mit einem ESP8266 und vier einzeln schaltbaren LEDs. Eine vom ESP8266 ausgelieferte Weboberfläche zeigt den Zustand jeder Kerze und schaltet einzelne oder alle Kerzen ohne Neuladen der Seite. Eingeschaltete LEDs flackern wie Kerzen. Der ESP8266 spannt wahlweise ein eigenes WLAN auf (Access-Point-Modus) oder verbindet sich mit einem vorhandenen (Station-Modus).

## 2. Hardware und Aufbau

| Anzahl | Bauteil |
|---|---|
| 1 | ESP8266-Entwicklungsboard (3,3-V-Logik) |
| 4 | rote LED, 5 mm (Referenztyp Kingbright L-53ID) |
| 4 | Vorwiderstand 330 Ω, 0,25 W |
| 1 | Steckbrett |
| 5 | Jumper-Kabel |

### Physischer Aufbau

<img width="2344" height="1760" alt="Physischer Aufbau mit ausgeschalteten LEDs" src="https://github.com/user-attachments/assets/6e07cff9-d950-49e9-b482-d543a1a9fe54" />

## 3. Schaltplan

![Schaltplan: vier LEDs mit je 330 Ohm Vorwiderstand an D5 bis D8 gegen GND](schaltplan.svg)

Jede LED liegt mit eigenem Vorwiderstand zwischen GPIO und GND (Anode zum Widerstand, Kathode an GND) und leuchtet bei HIGH. D8 (GPIO15) muss beim Booten auf LOW liegen; die gegen GND geschaltete LED zieht den Pin nicht auf HIGH.

## 4. Betriebsströme der LEDs

Alle vier LED-Zweige sind identisch aufgebaut, die Werte gelten daher für jeden Zweig.

### Gegebene Werte

| Größe | Bedeutung | Wert |
|---|---|---|
| R | Vorwiderstand | 330 Ω |
| U_ges | Ausgangsspannung am ESP-Pin | 3,3 V |
| U_LED | typische Durchlassspannung der roten LED | 2,0 V |

### Spannung am Vorwiderstand

**U_R** = U_ges − U_LED = 3,3 V − 2,0 V = **1,3 V**

### Stromstärke

**I** = U_R / R = 1,3 V / 330 Ω ≈ 0,00394 A ≈ **3,9 mA**

**I_ges** = 4 · 3,94 mA ≈ **15,8 mA**

### Leistung

**P_LED** = U_LED · I = 2,0 V · 0,00394 A ≈ 0,0079 W = **7,9 mW**

**P_R** = U_R · I = 1,3 V · 0,00394 A ≈ 0,0051 W = **5,1 mW**

### Begründung für den korrekten Betrieb

| Größe | Betriebswert | Grenzwert |
|---|---|---|
| LED-Dauerstrom | 3,9 mA | 30 mA (LED-Datenblatt) |
| LED-Verlustleistung | 7,9 mW | 105 mW (LED-Datenblatt) |
| Strom je GPIO | 3,9 mA | 12 mA (ESP8266EX-Datenblatt) |
| Verlustleistung je Widerstand | 5,1 mW | 250 mW |

- **Toleranzen:** Die Durchlassspannung sinkt bei kleinen Strömen. Selbst mit angenommenen 1,7 V und 5 % kleinerem Widerstand fließen nur etwa 5,1 mA.
- **Fehlerfall:** Bei kurzgeschlossener LED begrenzt der Widerstand den Strom auf höchstens 10,5 mA, also unter den GPIO-Grenzwert.
- **PWM:** Beim Flackern bleibt der Spitzenstrom gleich, der mittlere Strom sinkt proportional zum Tastverhältnis.

## 5. Software

| Datei | Inhalt |
|---|---|
| `advkranz.ino` | WLAN, Klasse `LED`, Webserver, JSON-Erzeugung |
| `index_html.h` | HTML, CSS und JavaScript als Raw-String im Flash (`PROGMEM`), um RAM zu sparen |

Die Klasse `LED` kapselt die Logik einer Kerze (Pin, Zustand, Flacker-Timing) an einer Stelle.

Es werden keine Drittanbieter-Bibliotheken, Frameworks oder externen Web-Ressourcen verwendet. Für WLAN und HTTP dienen `ESP8266WiFi` und `ESP8266WebServer` aus dem ESP8266 Arduino Core.

**Inbetriebnahme:**

1. ESP8266 Arduino Core ab Version 3.0 installieren (der Code nutzt den PWM-Bereich 0–255).
2. Zugangsdaten in `advkranz.ino` eintragen.
3. Modus wählen: `#define AP_MODE` aktiv = Access Point, auskommentiert = Station-Modus.
4. Hochladen und die im seriellen Monitor (115200 Baud) ausgegebene IP-Adresse im Browser öffnen.

## 6. Kommunikation zwischen ESP8266 und Browser

Der Browser sendet HTTP-GET-Anfragen mit der Fetch-API (AJAX). Der ESP8266 antwortet auf API-Aufrufe mit JSON; Befehle werden als URL-Parameter übergeben.

| Endpunkt | Funktion |
|---|---|
| `GET /` | liefert die Weboberfläche |
| `GET /api/leds` | liefert den Zustand aller Kerzen |
| `GET /api/led?id=0&state=toggle` | schaltet eine Kerze (`1`, `0` oder `toggle`; IDs 0–3) |
| `GET /api/all?state=1` | schaltet alle Kerzen ein (`1`) oder aus (`0`) |

Antwortbeispiel (gekürzt):

```json
[
  { "id": 0, "name": "Kerze 1", "state": 1 },
  { "id": 1, "name": "Kerze 2", "state": 0 }
]
```

**Begründung:**

- **AJAX mit HTTP:** Nach dem ersten Laden werden nur wenige Byte Nutzdaten übertragen. Der vorhandene Webserver genügt, und jeder Endpunkt lässt sich direkt im Browser testen.
- **JSON:** Der Browser kann es ohne Zusatzcode parsen. Die einfache Struktur lässt sich auf dem ESP8266 ohne Bibliothek erzeugen.
- **Vollständiger Zustand als Antwort:** Jede Schaltaktion aktualisiert die Anzeige ohne zweite Anfrage.
- **Polling alle 1,5 s statt WebSockets:** Mehrere Geräte bleiben synchron. WebSockets bietet `ESP8266WebServer` nicht; sie müssten selbst implementiert werden.
- **Nur GET:** hält Server und Client einfach. Für Zustandsänderungen wäre POST nach HTTP-Semantik sauberer.

## 7. Visualisierung im Webinterface

<img width="1645" height="851" alt="Weboberfläche mit vier Kerzen" src="https://github.com/user-attachments/assets/eaf58b2c-78ee-4614-8103-ae648d83faf3" />

| Umsetzung | Begründung |
|---|---|
| Je Kerze eine klickbare Kachel (`<button>`) | Anzeige und Bedienung in einem Element, per Maus, Touch und Tastatur nutzbar |
| Flamme, Lichtschein, Rauch und Text „Leuchtet“/„Aus“ | Zustand ist sofort und nicht nur an der Farbe erkennbar |
| Reine CSS-Formen und -Animationen | keine Bilddateien; die Animation läuft im Browser und belastet den ESP8266 nicht |
| Kacheln werden aus dem JSON erzeugt | Anzahl und Namen sind nur im C++-Code festgelegt |
| Flexbox-Layout | passt sich an Smartphone und Desktop an |
| Verbindungsanzeige | macht einen Verbindungsverlust sichtbar |

Es werden nur Systemschriften verwendet, da im Access-Point-Modus kein Internetzugang besteht. Die Flammenanimation ist dekorativ und läuft nicht synchron zum Flackern der Hardware-LED.

## 8. Flackereffekt

Jede eingeschaltete LED erhält in zufälligen Abständen per PWM (1 kHz) eine neue zufällige Helligkeit.

| Konstante | Wert | Bedeutung |
|---|---|---|
| `FLICKER_ENABLED` | `true` | Effekt ein/aus (beim Kompilieren) |
| `FLICKER_MIN_BRIGHTNESS` | 80 | untere Helligkeit (ca. 31 %) |
| `FLICKER_MAX_BRIGHTNESS` | 255 | obere Helligkeit (100 %) |
| `FLICKER_MIN_INTERVAL_MS` | 45 | kürzester Abstand |
| `FLICKER_MAX_INTERVAL_MS` | 140 | längster Abstand |

- **`millis()` statt `delay()`:** `loop()` blockiert nicht, der Webserver bleibt während des Flackerns erreichbar.
- **Eigener Timer je LED:** Die Kerzen flackern unabhängig voneinander.
- **Zufallswerte:** vermeiden ein sichtbar periodisches Muster.
- **PWM-Frequenz 1 kHz:** liegt weit oberhalb der wahrnehmbaren Flimmergrenze, sichtbar ist nur die gewollte Helligkeitsänderung.

## 9. Fazit

Alle funktionalen Anforderungen sind umgesetzt: vier einzeln gesteuerte LEDs, AJAX-Oberfläche mit JSON, Station- und AP-Modus sowie Flackereffekt. HTTP-Polling erwies sich für diesen Umfang als ausreichend, weil nur wenige Zustände übertragen werden. Die Kapselung in der Klasse `LED` hält Kerzenlogik und Webserver getrennt.

Grenzen der Lösung:

- Der WLAN-Modus lässt sich nur durch erneutes Kompilieren wechseln.
- Im Station-Modus wartet das Programm ohne Zeitlimit auf das WLAN.
- Änderungen von anderen Geräten erscheinen erst mit dem nächsten Polling.
- Die API hat keine Anmeldung; jeder im selben WLAN kann schalten.
- Nach einem Stromausfall sind alle Kerzen aus.

Sinnvolle nächste Schritte sind ein automatischer Wechsel in den AP-Modus bei fehlgeschlagener Verbindung und das Speichern des Zustands in LittleFS.

## 10. Quellenangaben

- Espressif Systems: [ESP8266EX Datasheet](https://espressif.com/sites/default/files/documentation/0a-esp8266ex_datasheet_en.pdf), Abschnitt „Electrical Specifications“
- Kingbright: [Datenblatt L-53ID](https://dtsheet.com/model/2200439), Spec. DSAA4204
- [ESP8266 Arduino Core Dokumentation](https://arduino-esp8266.readthedocs.io/)
- MDN Web Docs: [Fetch API](https://developer.mozilla.org/de/docs/Web/API/Fetch_API), [@keyframes](https://developer.mozilla.org/de/docs/Web/CSS/@keyframes)

## 11. Anhang

### A. Datenblattwerte

| Bauteil | Parameter | Wert |
|---|---|---|
| L-53ID | Durchlassspannung (typ., bei 20 mA) | 2,0 V |
| L-53ID | max. Dauerstrom | 30 mA |
| L-53ID | max. Verlustleistung | 105 mW |
| ESP8266EX | max. Strom je GPIO | 12 mA |

Die Datenblattauszüge liegen der PDF-Fassung bei.

### B. Quellcode `advkranz.ino`

```cpp
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "index_html.h"  // Enthält die Weboberfläche im Flash-Speicher (PROGMEM)

// ============================================================================
// WLAN-KONFIGURATION (Station-Mode & Access-Point-Mode)
// ============================================================================
const char* WIFI_SSID = "JoelsWIFI";     // WLAN-Name für den Station-Modus (Router-Verbindung)
const char* WIFI_PSK  = "secret1234";    // WLAN-Passwort für den Station-Modus

const char* AP_SSID   = "JoelsWIFI";     // WLAN-Name für den eigenen Access Point
const char* AP_PSK    = "secret1234";    // Passwort für Access Point (mindestens 8 Zeichen!)

// Wenn AP_MODE definiert ist, spannt der ESP8266 ein eigenes WLAN auf.
// Zeile auskommentieren (// #define AP_MODE), um den Station-Modus zu nutzen.
#define AP_MODE

// ============================================================================
// KONFIGURATION DES KERZEN-FLACKEREFFEKTS (Über Konstanten einstellbar)
// ============================================================================
const bool FLICKER_ENABLED = true;                 // true = Flackern aktiv, false = konstantes Leuchten

// PWM-Helligkeitsbereich des ESP8266 (Standardauflösung: 0 = 0% bis 255 = 100%)
const uint8_t FLICKER_MIN_BRIGHTNESS = 80;         // Minimale Helligkeit beim Flackern
const uint8_t FLICKER_MAX_BRIGHTNESS = 255;        // Maximale Helligkeit beim Flackern

// Zeitintervalle in Millisekunden (basierend auf der internen CPU-Uhr millis())
const unsigned long FLICKER_MIN_INTERVAL_MS = 45;  // Kürzeste Zeit bis zur nächsten Helligkeitsänderung
const unsigned long FLICKER_MAX_INTERVAL_MS = 140; // Längste Zeit bis zur nächsten Helligkeitsänderung

// ============================================================================
// KLASSE: LED (Kapselung von Pin-Steuerung, Zustand und Flacker-Timing)
// schien mir sinnvoll, da besser lesbar und modularisiert, bzw. LED-Funktionen gekapselt
// ============================================================================
class LED {
  public:
    // Aufzählungstyp (Enum) für eindeutige Schaltzustände statt "Magic Numbers"
    enum STATE {
      OFF = 0,
      ON  = 1
    };
  
  private:
    uint8_t pin;                    // Angeschlossener GPIO-Pin (z.B. D5)
    String name;                    // Anzeigename für die Weboberfläche
    bool activeLow;                 // true, falls LED bei LOW leuchtet (z.B. Onboard-LED)
    STATE currentState;             // Aktueller logischer Zustand (ON oder OFF)
    unsigned long lastFlickerTime;  // Zeitstempel der letzten Helligkeitsänderung (ms)
    unsigned long nextFlickerDelay; // Wartezeit bis zur nächsten Änderung (ms)

    /**
     * Schreibt den Helligkeitswert (0-255) per Pulsweitenmodulation (PWM) auf den Pin
     * Berücksichtigt dabei automatisch eine eventuelle activeLow-Beschaltung
     */
    void applyBrightness(uint8_t brightness) {
      uint8_t pwmValue = brightness;

      if (activeLow) {
        pwmValue = 255 - brightness;
      }

      if (pwmValue == 0) {
        digitalWrite(pin, LOW);
      } else if (pwmValue >= 255) {
        digitalWrite(pin, HIGH);
      } else {
        analogWrite(pin, pwmValue);
      }
    }

  public:
    // Konstruktor der LED-Klasse
    LED(uint8_t pinNumber, const String& candleName, bool isActiveLow = false) {
      pin = pinNumber;
      name = candleName;
      activeLow = isActiveLow;
      currentState = OFF;
      lastFlickerTime = 0;
      nextFlickerDelay = 0;
    }

    /**
     * Initialisiert den Hardware-Pin als Ausgang.
     * Wird erst in setup() aufgerufen, da vor setup() die Hardware noch nicht bereit ist
     */
    void begin() {
      pinMode(pin, OUTPUT);
      set_state(OFF);
    }

    // Schaltet die Kerze ein oder aus und gibt den neuen Zustand auf der Konsole aus
    void set_state(STATE newState) {
      currentState = newState;

      if (currentState == ON) {
        // Bei eingeschalteter Kerze sofort volle Helligkeit setzen und Timer starten
        applyBrightness(FLICKER_MAX_BRIGHTNESS);
        lastFlickerTime = millis();
        nextFlickerDelay = 0;
      } else {
        // Bei ausgeschalteter Kerze PWM-Wert auf 0 setzen
        applyBrightness(0);
      }

      // Lesbare Ausgabe für das Debugging über die serielle Schnittstelle
      String stateText = "OFF";
      if (currentState == ON) {
        stateText = "ON";
      }
      Serial.println("LED [" + name + "] -> " + stateText);
    }

    // Kehrt den aktuellen Schaltzustand um (ON -> OFF, OFF -> ON)
    void toggle() {
      if (currentState == ON) {
        set_state(OFF);
      } else {
        set_state(ON);
      }
    }

    /**
     * Nicht-blockierende Aktualisierungsmethode für den Flackereffekt.
     * Nutzt millis() (abgeleitet vom CPU-Takt), um ohne delay() zu arbeiten.
     * Dadurch bleibt der Webserver jederzeit ohne Verzögerung erreichbar.
     */
    void update() {
      // Nur flackern, wenn die Kerze eingeschaltet und der Effekt aktiviert ist
      if (currentState != ON || !FLICKER_ENABLED) {
        return;
      }

      unsigned long currentTime = millis();

      // Prüfen, ob das zufällig gewählte Zeitintervall bereits abgelaufen ist
      if (currentTime - lastFlickerTime >= nextFlickerDelay) {
        lastFlickerTime = currentTime;

        // Neuen Zufallswert für Helligkeit und nächstes Zeitintervall berechnen
        uint8_t randomBrightness = random(FLICKER_MIN_BRIGHTNESS, FLICKER_MAX_BRIGHTNESS + 1);
        nextFlickerDelay = random(FLICKER_MIN_INTERVAL_MS, FLICKER_MAX_INTERVAL_MS + 1);

        applyBrightness(randomBrightness);
      }
    }

    STATE get_state() const {
      return currentState;
    }

    String get_name() const {
      return name;
    }
};

// ============================================================================
// GLOBALE OBJEKTE & MODULARE KERZEN-KONFIGURATION
// ============================================================================
// Hier werden die 4 Kerzen des Adventskranzes instanziiert
// Durch Hinzufügen oder Entfernen eines Eintrags passt sich das Frontend automatisch an (auch auf Mobilgeräten)
LED leds[] = {
  LED(D5, "Kerze 1"),
  LED(D6, "Kerze 2"),
  LED(D7, "Kerze 3"),
  LED(D8, "Kerze 4")
};

// Berechnet die Anzahl der definierten LED-Objekte zur Kompilierzeit
// sizeof(...) gibt die Anzahl der Bits des Objekts zurück
const size_t NUM_LEDS = sizeof(leds) / sizeof(leds[0]);

// HTTP-Webserver auf Standard-Port 80 instanziieren
ESP8266WebServer server(80);

// ============================================================================
// HILFSFUNKTIONEN FÜR DIE JSON-KOMMUNIKATION
// ============================================================================

// Maskiert Sonderzeichen (" und \) in Strings, damit immer valides JSON entsteht
String escapeJson(const String& input) {
  String escaped = "";
  escaped.reserve(input.length());

  for (size_t i = 0; i < input.length(); i++) {
    char currentChar = input[i];
    if (currentChar == '"' || currentChar == '\\') {
      escaped += '\\';
    }
    escaped += currentChar;
  }
  return escaped;
}

/**
 * Serialisiert den aktuellen Zustand aller LED-Objekte in ein JSON-Array.
 * Beispielausgabe: [{"id":0,"name":"Kerze 1","state":1}, ...]
 */
String buildLedsJson() {
  String json = "[";

  for (size_t i = 0; i < NUM_LEDS; i++) {
    if (i > 0) {
      json += ",";
    }

    int numericState = 0;
    if (leds[i].get_state() == LED::ON) {
      numericState = 1;
    }

    json += "{";
    json += "\"id\":" + String(i) + ",";
    json += "\"name\":\"" + escapeJson(leds[i].get_name()) + "\",";
    json += "\"state\":" + String(numericState);
    json += "}";
  }

  json += "]";
  return json;
}

// Sendet das JSON-Array mit deaktiviertem Browser-Caching an den Client
void sendLedsJson() {
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.send(200, "application/json", buildLedsJson());
}

// ============================================================================
// HTTP-ROUTEN-HANDLER (REST-ähnliche Endpunkte)
// ============================================================================

/**
 * Route: GET /
 * Liefert die im Flash-Speicher (PROGMEM) abgelegte HTML-Seite aus
 */
void handleIndex() {
  Serial.println("HTTP GET / -> Sende Weboberflaeche");
  server.send_P(200, "text/html; charset=UTF-8", indexHTML);
}

/**
 * Route: GET /api/leds
 * Liefert den aktuellen Zustand aller Kerzen als JSON-Antwort
 */
void handleGetLeds() {
  sendLedsJson();
}

/**
 * Route: GET /api/led?id=<nummer>&state=<1|0|toggle>
 * Schaltet eine einzelne Kerze anhand ihrer Array-ID und gibt den neuen Gesamtzustand zurück
 */
void handleSetLed() {
  if (!server.hasArg("id")) {
    server.send(400, "application/json", "{\"error\":\"Parameter 'id' fehlt\"}");
    return;
  }

  int id = server.arg("id").toInt();
  if (id < 0 || id >= (int)NUM_LEDS) {
    server.send(404, "application/json", "{\"error\":\"Ungueltige Kerzen-ID\"}");
    return;
  }

  // "toggle" als Fallback
  String stateArg = "toggle";
  if (server.hasArg("state")) {
    stateArg = server.arg("state");
    stateArg.toLowerCase();
  }

  if (stateArg == "1" || stateArg == "on") {
    leds[id].set_state(LED::ON);
  } else if (stateArg == "0" || stateArg == "off") {
    leds[id].set_state(LED::OFF);
  } else {
    leds[id].toggle();
  }

  sendLedsJson();
}

/**
 * Route: GET /api/all?state=<1|0>
 * Schaltet alle Kerzen gleichzeitig ein oder aus.
 */
void handleSetAll() {
  if (!server.hasArg("state")) {
    server.send(400, "application/json", "{\"error\":\"Parameter 'state' fehlt\"}");
    return;
  }

  String stateArg = server.arg("state");
  stateArg.toLowerCase();

  LED::STATE targetState = LED::OFF;
  if (stateArg == "1" || stateArg == "on") {
    targetState = LED::ON;
  }

  for (size_t i = 0; i < NUM_LEDS; i++) {
    leds[i].set_state(targetState);
  }

  sendLedsJson();
}

/**
 * Route: Fallback für unbekannte URLs (HTTP 404).
 */
void handleNotFound() {
  server.send(404, "text/plain", "404: Seite nicht gefunden");
}

// ============================================================================
// SETUP & HAUPTSCHLEIFE (LOOP)
// ============================================================================

void setup() {
  Serial.begin(115200);
  Serial.println("\nStarte Adventskranz-Controller...");

  // Zufallsgenerator für das Flackern mit dem CPU-Taktzähler (ESP.getCycleCount()) initialisieren
  randomSeed(ESP.getCycleCount());

  // PWM-Frequenz auf 1000 Hz setzen -> Flackern wirkt dann "weicher"
  analogWriteFreq(1000);

  // Alle konfigurierten LED-Pins initialisieren
  for (size_t i = 0; i < NUM_LEDS; i++) {
    leds[i].begin();
  }

// WLAN-Betriebsmodus je nach Präprozessor-Schalter konfigurieren
#ifdef AP_MODE
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PSK);
  delay(500);
  Serial.print("Access-Point aktiv. IP-Adresse: ");
  Serial.println(WiFi.softAPIP());
#else
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PSK);
  Serial.print("Verbinde mit WLAN ");
  Serial.println(WIFI_SSID);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWLAN verbunden!");
  Serial.print("IP-Adresse: ");
  Serial.println(WiFi.localIP());
#endif

  // HTTP-Endpunkte mit den zugehörigen Handler-Funktionen verknüpfen
  server.on("/", HTTP_GET, handleIndex);
  server.on("/api/leds", HTTP_GET, handleGetLeds);
  server.on("/api/led", HTTP_GET, handleSetLed);
  server.on("/api/all", HTTP_GET, handleSetAll);
  server.onNotFound(handleNotFound);

  server.begin();
  Serial.println("HTTP-Webserver erfolgreich gestartet.");
}

void loop() {
  // Eingehende HTTP-Anfragen von Clients verarbeiten
  server.handleClient();

  // Flackereffekt für alle eingeschalteten Kerzen aktualisieren
  for (size_t i = 0; i < NUM_LEDS; i++) {
    leds[i].update();
  }
}
```

### C. Quellcode `index_html.h`

```html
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
```
