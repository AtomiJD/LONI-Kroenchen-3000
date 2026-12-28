# Lizenzen

LONI Krönchen 3000 steht unter der MIT-Lizenz, siehe [LICENSE](../LICENSE). Darin stecken fremde Teile mit eigenen Lizenzen:

| Teil | Wo | Lizenz |
|---|---|---|
| Schrift aus Adafruit GFX | Simulator, alle Firmware-Dateien | [BSD](Adafruit-GFX.txt) |
| LittleFS | pico/littlefs, Loni2-Firmware | [BSD-3](../pico/littlefs/LICENSE.md) |
| pico-sdk | Loni2-Firmware | [BSD-3](pico-sdk.txt) |
| TinyUSB | Loni2-Firmware | [MIT](TinyUSB.txt) |
| cyw43-driver mit Funkchip-Firmware | Loni2-Pico2W.uf2 | [nur mit Raspberry-Pi-Chips](cyw43-driver.txt) |
| Arduino-Pico und Adafruit-Bibliotheken | Firmware von Version 1 | [LGPL 2.1](https://github.com/earlephilhower/arduino-pico/blob/master/LICENSE), [BSD](Adafruit-GFX.txt), [MIT](https://github.com/adafruit/Adafruit-ST7735-Library) |

Der Quelltext von Version 1 liegt in LoniPico. Damit lässt sich die Firmware mit geänderten Bibliotheken neu bauen.
