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
