# Smart Notice Board (ESP32, P10 LED, Firebase)

A Wi-Fi LED notice board. An authorised user types a notice on a web page, and the board picks it up and scrolls it across a P10 LED display.

![P10 LED panel showing red text](images/panel-front.jpg)

*One P10 panel in an early test with an Arduino Uno. The full board uses an ESP32 and three panels.*

## How it works

1. The user signs in to the web dashboard (Firebase Authentication) and saves a notice.
2. The notice is stored in Firebase Realtime Database.
3. The ESP32 checks the database about every 30 seconds.
4. When the text has changed, the board starts scrolling the new notice.

If Wi-Fi drops, the board retries every 10 seconds. If it cannot connect, it shows a default message, so the display is never blank.

<img src="images/dashboard.png" alt="Web dashboard with the current notice and an update box" width="360">

## Hardware

- ESP32 development board
- 3 P10 LED panels, 32 x 16 each, in a row (96 x 16 pixels)
- 5 V, 10 A power supply
- 16-pin ribbon cables, general purpose PCB, aluminium frame

![Back of the P10 panels during assembly](images/panel-back.jpg)

## Wiring

These are the pins the DMD32 library uses. They are set in `DMD32.h` inside the library, not in the sketch.

| P10 signal | ESP32 pin |
|---|---|
| OE | 22 |
| A | 19 |
| B | 21 |
| CLK | 18 |
| LAT (SCLK) | 2 |
| Data (R) | 23 |
| GND | GND |

![Wiring between the ESP32, P10 panel and power supply](images/wiring.svg)

## Software

- Arduino IDE with the ESP32 board package
- [DMD32](https://github.com/Qudor-Engineer/DMD32) library for the P10 panels
- Firebase Realtime Database and Authentication
- HTML, CSS and JavaScript dashboard on GitHub Pages

## Files

```
index.html                                Web dashboard
esp32/smart_notice_board/
  smart_notice_board.ino                  ESP32 code
  secrets.example.h                       Template for Wi-Fi and database settings
images/                                   Photo, dashboard and wiring
```

## Set it up

1. Create a Firebase project with a Realtime Database and Email/Password sign-in.
2. Set the database rules so that anyone can read `notice` but only signed-in users can change it:

   ```json
   {
     "rules": {
       "notice": {
         ".read": true,
         ".write": "auth != null"
       }
     }
   }
   ```

3. Put your own Firebase web settings in `index.html`.
4. Copy `secrets.example.h` to `secrets.h` and add your Wi-Fi name, password and database URL.
5. Install the DMD32 library, open `smart_notice_board.ino` and upload it to the ESP32.

## Known limits

- It shows one notice at a time, with no scheduling.
- It needs Wi-Fi to receive new notices, and does not save the last notice after a restart.
- The ESP32 code does not verify the server's certificate.

## Next steps

- Save the last notice in flash memory
- Schedule notices by date and time
- Control several boards from one dashboard

## Team

B.Tech minor project, Electronics & Communication Engineering, GJUS&T Hisar.
Built by Vinit Sharma with two classmates, under faculty guidance.
