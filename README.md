# ESP Adventskranz

## Kurzbeschreibung

Ein kleines ESP-Projekt, um mithilfe einer interaktiven Web-Oberfläche einen Adventskranz, bestehend aus 4 LEDs, anzusteuern.
Dabei wird der virtuelle Adventskranz auf die Hardware-Seite gespiegelt. Das heißt, der auf der Web-Oberfläche angezeigte Status jeder LED entspricht deren physikalischem Zustand (EIN/AUS).

Das Setup unterstützt dabei sowohl **Station-** als auch **AP-Mode**.

## Hardware

- Steckboard
- 5 Kabel (male-to-male)
- ESP8266 (3,3 V)
- 4 rote LEDs (2 V)
- 4 Widerstände (330 Ohm)

## Web-Oberfläche

<img width="1645" height="851" alt="WebOberfläche" src="https://github.com/user-attachments/assets/eaf58b2c-78ee-4614-8103-ae648d83faf3" />

## Aufbau

<img width="2344" height="1760" alt="AufbauAus" src="https://github.com/user-attachments/assets/6e07cff9-d950-49e9-b482-d543a1a9fe54" />

## Schaltplan

```text
      ┌──────────────────────────┐
   ───┤ TX                   RST |
   ───┤ RX                    D8 |
   ───┤ D1                    D7 |
   ───┤ D2   Microcontroller  D5 |───[ R4 ]───▶|── LED4 ──┐
   ───┤ D3                    D6 ├───[ R3 ]───▶|── LED3 ──┤
   ───┤ D4                    D7 ├───[ R3 ]───▶|── LED3 ──┤
 ┌────┤ GND                   D8 ├───[ R3 ]───▶|── LED3 ──┤
 │ ───┤ 5V                   3V3 |                         │
 │    └──────────────────────────┘                         │
 └─────────────────────────────────────────────────────────┘
```

## Berechnungen

Berechnung der Ströme und der anfallenden Leistung. Da alle vier LED-Zweige identisch aufgebaut sind, gelten die Werte für jeden Zweig.

### Gegebene Werte

| Größe | Bedeutung | Wert |
|---|---|---|
| R | Vorwiderstand | 330 Ω |
| U_ges | Ausgangsspannung am ESP-Pin | 3,3 V |
| U_LED | Spannung an der roten LED | 2 V |

### Spannung am Vorwiderstand

**U_R** = U_ges − U_LED = 3,3 V − 2 V = **1,3 V**

### Stromstärke

**I** = U_R / R = 1,3 V / 330 Ω ≈ 0,00394 A ≈ **3,9 mA**

### Leistung

**P_LED** = U_LED · I = 2 V · 0,00394 A ≈ 0,0079 W = **7,9 mW**

**P_R** = U_R · I = 1,3 V · 0,00394 A ≈ 0,0051 W = **5,1 mW**



----
## Software Teil
Die Software teilt sich insgesamt auf 2 Hauptdateien auf; eine **.ino** Datei in welcher sich die Hauptlogik des Servers und der Steuerung der LEDs befindet
und eine **index_html.h-Header** Datei, in welcher das Design sowie die Verhaltens-Logik der Weboberfläche definiert sind.

**index_html.h** benötigt keine besonderen DEpendencies sondern bassiert auf HTML, CSS und JavaScript.
