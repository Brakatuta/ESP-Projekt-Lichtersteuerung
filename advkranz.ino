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