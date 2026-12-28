# LONI Krönchen 3000 auf dem Raspberry Pi Pico 2 W

Ein kleiner Rechner für vier Tasten, mit eigenem Display und 15 Programmen. Der Simulator hat zusätzlich Pong und Space Invaders.
Zum Ausprobieren am PC einfach **LONI-Pico.html** im Browser öffnen.
Der Simulator arbeitet lokal. Er verändert keine Pins eines angeschlossenen Boards.

**Stand der Tests** · Der Sketch für das 2-Zoll-Farbdisplay wurde mit Arduino-Pico 6.5.0 für den Pico 2 W und den Pico 2 übersetzt.
Die Bildschirme und die Tasteneingabe liefen am PC mit simulierten Anschlüssen. Am 27.12.2026 lief die Vorversion ohne Leuchtherz (**firmware/LoniKroenchen3000.uf2**) erstmals auf echter Hardware, einem Pico 2 mit Display und vier Tasten, noch ohne Gehäuse. Display, Tasten und die Beispiele 01 (Hello World!) und 13 (Herz) funktionierten. Die übrigen Beispiele, GP14 (IRQ), GP15, das Leuchtherz und der Pico 2 W wurden dort noch nicht getestet.
Fertige Dateien liegen im Ordner **firmware**: **LoniKroenchen3000-Pico2W.uf2** für den Pico 2 W und **LoniKroenchen3000-Pico2.uf2** für den Pico 2 ohne Funk. Alternativ übersetzt die Arduino IDE den Sketch beim Hochladen.


## LONI 2 im Simulator

**LONI-Pico.html** kann schon mehr als die Firmware: Variablen, Vergleiche, Zufall, Unterprogramme, Grafik und Spiele. Der Plan dazu steht in **PLAN.md**, alle Befehle stehen im Simulator unter „Befehle“. Auf dem Pico laufen die neuen Befehle noch nicht.

- **Space Invaders** ist Beispiel 17. L und O fahren, I schießt und startet. Der Rekord bleibt gespeichert. Quelltext: **Spiele/Invaders.loni**.
- **Pong** ist Beispiel 16. L und O bewegen den linken Schläger, zu zweit N und I den rechten. L und O zusammen eine Sekunde halten oder Esc beendet das Spiel. Der kommentierte Quelltext liegt unter **Spiele/Pong.loni**.
- **Quelltext** schreibt ihr im Feld unter den Beispielen, einen oder mehrere Befehle pro Zeile. Nach zwei Leerzeichen oder einem Strichpunkt folgt die Erklärung.
- **Speichern** legt Programme im Browser ab. Wer die Browserdaten löscht, löscht auch sie. „Als Datei sichern“ ist die sichere Kopie.
- **Cursor:** ein Klick ins Programm oder die Pfeiltasten. Getippte Wörter landen dort, IIN löscht davor.
- **IIO** stoppt im Simulator, ohne das Programm zu leeren. Erst ein zweites IIO leert. Die heutige Firmware leert sofort.

Geprüft wird der Sprachkern mit `node Tests/simulator.mjs`, die Bedienung mit `node Tests/oberflaeche.mjs` (braucht Chrome). Die Testfälle in **Tests/sprache.txt** gelten später auch für die Firmware.

## 1. Teile und Verdrahtung

- Ein Raspberry Pi **Pico 2 W** (oder Pico 2) mit RP2350, am einfachsten mit verlöteten Stiftleisten. Die Pinbelegung ist gleich. Beim Pico 2 W hängt die Bord-LED am Funkchip (WL_GPIO0) statt an GP25. Deshalb braucht er seine eigene UF2-Datei.
- Vier einzelne Taster, im Ruhezustand offen. Die Schalter müssen von einer eventuell vorhandenen Tastaturplatine elektrisch getrennt sein.
- Ein **Waveshare 2inch LCD Module** ohne Touch, ST7789, 240 × 320 Pixel, SPI, mit dem beiliegenden achtpoligen PH2.0-Kabel.
- Drahtbrücken, bei Bedarf Steckbrett oder Lötverbindungen. Ein Micro-USB-Datenkabel für das erste Hochladen.
- Für das Leuchtherz eine rote 5-mm-LED und ein 330-Ω-Widerstand.

USB abziehen, bevor ihr umsteckt. Von oben auf die Bauteile geschaut liegt USB oben. Die linke Reihe zählt von 1 bis 20 nach unten, die rechte von 40 bis 21. **GP6 ist Pin 9.** Die Nummern im Sketch sind GPIO-Nummern. Die physischen Nummern gelten für den Raspberry Pi Pico 2. Andere RP2350-Platinen können anders belegt sein.

| Bauteil | Pico 2 | Physischer Pin |
|---|---|---|
| Display VCC | 3V3(OUT) | 36 |
| Display GND | GND | 38 |
| Display DIN | GP19 | 25 |
| Display CLK | GP18 | 24 |
| Display CS | GP17 | 22 |
| Display DC | GP20 | 26 |
| Display RST | GP21 | 27 |
| Display BL | GP22 | 29 |
| L | GP6 | 9 |
| O | GP7 | 10 |
| N | GP8 | 11 |
| I | GP9 | 12 |
| Zweite Seite aller vier Tasten | GND | 13 |
| Leuchtherz, über 330 Ω an die Anode der LED | GP13 | 17 |
| Leuchtherz, Kathode der LED | GND | 18 |
| Eingang für den IRQ-Test, optional | GP14 | 19 |
| Ausgang, optional | GP15 | 20 |

Verbindet **jeden Schalter** mit seinem eigenen GPIO und mit dem gemeinsamen GND. An die Schalter kommt keine Versorgungsspannung. Interne Pull-ups halten offene Kontakte auf HIGH. Beim Drücken geht der jeweilige Eingang auf LOW. Die Firmware wartet auf 18 ms stabilen Zustand und erzeugt pro Druck einen Tastencode.

Am Display zählt die Beschriftung der Anschlüsse, nicht die Kabelfarbe. VCC kommt an **3V3(OUT)**, Pin 36, damit Versorgung und Signale dieselbe Spannung haben. 3V3_EN und VBUS sind für dieses Display nicht vorgesehen.

## 2. Firmware aufspielen

1. [Arduino IDE 2](https://www.arduino.cc/en/software/) installieren. Unter Einstellungen bei „Zusätzliche Boardverwalter-URLs“ diese Zeile ergänzen.

   ```text
   https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
   ```

2. Im Boardverwalter das RP2040/RP2350-Paket von **Earle F. Philhower** installieren. Als Board **Raspberry Pi Pico 2W** (für den Pico 2 ohne Funk: Raspberry Pi Pico 2) und als Prozessor ARM Cortex-M33 wählen. Die USB-Einstellungen auf dem Standard belassen.
3. Im Bibliotheksverwalter **Adafruit ST7735 and ST7789 Library**, **Adafruit GFX Library** und **Adafruit BusIO** installieren. Alle Abhängigkeiten zulassen.
4. Den kompletten Ordner **LoniPico** beibehalten. Darin **LoniPico.ino** öffnen. **Loni.h** und **Beispiele.h** gehören zum Sketch. Unter Windows ist ein einfacher Pfad ohne Umlaute hilfreich.
5. „Überprüfen“ anklicken. Zum ersten Upload BOOTSEL gedrückt halten, das Board mit einem USB-Datenkabel verbinden, Taste loslassen. Im Menü Werkzeuge unter Port **UF2 Board** auswählen und hochladen. Der Upload ersetzt die bislang installierte Firmware. Sichert gegebenenfalls eure bisherige Arbeit auf dem Board.
6. Das Display sollte nach dem Neustart die Krone und „LONI KRÖNCHEN 3000“ zeigen. Mit **IILIII** testen. Nach dem Aufspielen reicht Strom über USB. Es muss kein Terminal offen sein.

### Alternative für Arduino CLI

Wenn die Arduino CLI bereits installiert ist, im entpackten Hauptordner ausführen. Die ersten drei Befehle installieren das Board-Paket und die Bibliotheken, der letzte erzeugt die Firmware im Unterordner `firmware`.

```sh
arduino-cli core update-index --additional-urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli core install rp2040:rp2040 --additional-urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli lib install "Adafruit GFX Library" "Adafruit ST7735 and ST7789 Library" "Adafruit BusIO"
arduino-cli compile --fqbn rp2040:rp2040:rpipico2w --output-dir firmware LoniPico
```

Zum manuellen Aufspielen die mitgelieferte oder selbst erzeugte UF2-Datei auf das BOOTSEL-Laufwerk des Pico kopieren. Der Pico startet danach selbst.

## 3. Mit den vier Tasten programmieren

Es gelten die Befehle auf dem ursprünglichen Spickzettel. **IIL** lädt die erste Vorlage, jedes weitere **IIL** die nächste.
Eine einzelne Zahl von 1 bis 15 vor **IIL** wählt stattdessen die Vorlagennummer. **III** startet.
Beispielsweise lädt **LIOIIL** das Herz. Erst **III** führt es aus. Die Kurzstarts in der Tabelle sind Tastaturaktionen. In .loni-Dateien steht der vollständige Quellcode einschließlich III.

- **IIN** nimmt eine Dreiergruppe zurück. Eine angefangene Gruppe zuerst vervollständigen.
- **IIO** leert den Editor und schaltet die Ausgänge aus. Während eines Programms dient die Folge als Stopp. Im leeren PC-Terminal beendet sie den Simulator.
- Kurze Ausgaben erscheinen in großer Schrift, das Zeichen # in Pink. Lange Ausgaben zeigen die letzten 13 Zeilen zu je 26 Zeichen. Gegenüber dem Desktop ist der Platz für eigene Programme kleiner. Die nächste Taste nach erfolgreichem Lauf beginnt eine neue Eingabe. Start oder IIO setzen die Ausgänge zurück.
- Die Vorlagen bleiben im Flash erhalten. Eigene Eingaben liegen im RAM und gehen beim Abschalten verloren. Über die Browser-Demo könnt ihr vollständige Programme kopieren und als reine Textdatei ohne BOM und ohne abschließenden Zeilenumbruch sichern.

| Nr. | Beispiel | Direktstart | Ergebnis |
|---|---|---|---|
| 01 | [Hello World!](Beispiele/01-Hello.loni) | `LLOIILIII` | Hello World! |
| 02 | [Fibonacci](Beispiele/02-Fibonacci.loni) | `LLNIILIII` | 0 1 1 2 3 5 8 13 21 34 |
| 03 | [2 + 3](Beispiele/03-Addition.loni) | `LLIIILIII` | 5 |
| 04 | [Countdown](Beispiele/04-Countdown.loni) | `LOLIILIII` | 5 4 3 2 1 0 / Los! |
| 05 | [Zweierpotenzen](Beispiele/05-Verdoppeln.loni) | `LOOIILIII` | 1 2 4 8 16 32 64 128 |
| 06 | [Quadratzahlen](Beispiele/06-Quadrate.loni) | `LONIILIII` | 1 4 9 16 25 36 |
| 07 | [Summe 1 bis 10](Beispiele/07-Summe.loni) | `LOIIILIII` | 55 |
| 08 | [Fakultät von 6](Beispiele/08-Fakultaet.loni) | `LNLIILIII` | 720 |
| 09 | [Gerade oder ungerade](Beispiele/09-Paritaet.loni) | `LNOIILIII` | 13 ungerade |
| 10 | [Alphabet](Beispiele/10-Alphabet.loni) | `LNNIILIII` | ABCDEFGHIJKLMNOPQRSTUVWXYZ |
| 11 | [Treppe](Beispiele/11-Treppe.loni) | `LNIIILIII` | ! / !! / !!! / !!!! / !!!!! |
| 12 | [SOS in Morse](Beispiele/12-SOS.loni) | `LILIILIII` | ... --- ... |
| 13 | [Ein Herz für Loni](Beispiele/13-Herz.loni) | `LIOIILIII` | Herz mit Loni in der Mitte |
| 14 | [Blinklicht](Beispiele/14-Blink.loni) | `LINIILIII` | 3 Blinksignale |
| 15 | [IRQ-Zähler](Beispiele/15-IRQ.loni) | `LIIIILIII` | Zählerstand und Eingangszustand |

Die Beispiele 04 bis 13 verwenden nur den ursprünglichen Befehlssatz. 14 und 15 benötigen die Pico-Erweiterungen. Erklärungen und die vollständigen Programme stehen in **Beispiele.md**.

## 4. CLS, GPIO und IRQ

Die ursprünglichen 64 Dreiergruppen sind belegt. ONI plus Buchstabe bleibt die Großschreibung. ONI vor bestimmten O-Befehlen war bisher ungültig. Genau diese freien Kombinationen bilden jetzt die sechs Erweiterungen.

| LONI | Wirkung |
|---|---|
| `ONIONN` | CLS löscht die Textausgabe. Stapel, Programm und Pins bleiben erhalten. |
| `ONIOLL` | Oberste Zahl entnehmen und die Bord-LED und das Leuchtherz ausschalten (0) oder einschalten (1). |
| `ONIOLN` | Wie die LED, für GP15. 0 bedeutet LOW, 1 bedeutet HIGH. |
| `ONIOLO` | GP14 abfragen. Legt 1 bei Verbindung nach Masse und 0 bei offenem Kontakt auf den Stapel. |
| `ONIOLI` | Anzahl der erfassten fallenden Flanken von GP14 ablegen und den Zähler zurücksetzen. |
| `ONIOIL` | Oberste Zahl entnehmen und je Einheit 100 ms warten. Erlaubt sind 0 bis 600. Die Anzeige wird während der Pause aktualisiert. |

**CLS testen.** `NLLONIONNNLOIII` schreibt a, löscht die Ausgabe und schreibt b. Das sichtbare Ergebnis ist b. Für sichtbare Zwischenbilder braucht ihr eine Pause. Der Code `NLLLNNONIOILONIONNNLOIII` zeigt a eine Sekunde lang, dann b.

**LED testen.** `LLOONIOLLIII` schaltet die Bord-LED und das Leuchtherz ein. `IIO` schaltet sie wieder aus.
GP15 ist im Gehäuse nicht nach außen geführt. Wer ihn innen nutzt, schließt bei abgezogenem USB-Kabel eine kleine LED mit 1 kΩ Vorwiderstand gegen GND an. Keinen Motor, kein Netzteil und keine fremde Spannung anschließen.

**IRQ testen.** USB abziehen und für das Experiment GP6 (Pin 9) mit GP14 (Pin 19) verbinden. Beide sind in diesem Sketch Eingänge. So teilt sich der Zähler den vorhandenen L-Schalter, ohne einen fünften Schalter zu brauchen. Die Brücke nur mit dieser Pin-Konfiguration verwenden. Vor einem Firmwarewechsel entfernen. Alternativ einen separaten Schließer zwischen GP14 und GND anschließen.

Startet **LIIIILIII** und drückt während „5s tippen!“ dreimal kurz L. Erwartet werden **Klicks 3** und bei losgelassener Taste **Aktiv 0**. Haltet den letzten Druck über das Messende, um **Aktiv 1** zu sehen. Im Browser ist die Brücke während der Pause simuliert. Schaut auf den Zähler über den Tasten. Er fällt beim Auslesen auf null, das gelesene Ergebnis bleibt im Display.

Die vier Tastatureingänge werden abgefragt. Für GP14 registriert der Sketch eine Interrupt-Routine. Sie merkt sich die Zeit und zählt fallende Flanken mit 25 ms Sperrzeit. Das ist für mechanische Taster gedacht. Beim Auslesen sperrt der einzige benutzte CPU-Kern die Interrupts nur für das Kopieren und Nullsetzen des Zählers. CLS, Displayübertragung und die eigentliche Programmausführung laufen außerhalb der Routine. Auf beliebige Pin-Nummern greift LONI absichtlich nicht zu, damit die Tasten und das Display ihre Funktion behalten.

## 5. PC-Test und Grenzen

```sh
g++ -std=c++17 -O2 loni.cpp -o loni
./loni Beispiele/08-Fakultaet.loni
./loni
```

Der PC-Interpreter nutzt denselben Kern wie der Sketch. Auf der Kommandozeile überspringt er Wartezeiten und behandelt GP14 als offen. Für die zeitliche Simulation die Browser-Datei öffnen. Die Ordnerstruktur muss für die C++-Übersetzung erhalten bleiben. Die Optionen `--code` und `--text` sind weiterhin verfügbar.

Die bisherigen Tests mit nachgebildeten Hardwarefunktionen gehören zum alten Sketch mit SSD1306. Für das neue Display brauchen die Dateien in Tests/stubs einen Ersatz für Adafruit_ST7789 und SPI. Der Aufruf bleibt gleich. Der Ordner Tests gehört nicht in den Arduino-Sketch.

```sh
g++ -std=c++17 -O2 -ITests/stubs Tests/test.cpp -o check
./check
```

Der Pico-Kern arbeitet mit festen Puffern für 512 Befehle einschließlich III, 128 Stapelwerte, 32 Blockebenen und 1.024 Zeichen Ausgabe. Er verwendet vorzeichenbehaftete 32-Bit-Zahlen und stoppt nach 100.000 Schritten. Der Speicherbedarf von Editor und Interpreter lag im 64-Bit-Hosttest bei 4.832 Byte. Der Bildpuffer für das Farbdisplay braucht zusätzlich 153.600 Byte. Dies ist keine Messung des Gesamtspeichers der Firmware.

## 6. Falls etwas hakt

- **Display bleibt dunkel.** Strom trennen. VCC, GND und BL nach Beschriftung prüfen. Das Licht geht erst an, wenn das erste Bild übertragen ist.
- **Licht an, aber kein oder ein gestörtes Bild.** DIN, CLK, CS, DC und RST prüfen. Bei langen Kabeln im Sketch die SPI-Geschwindigkeit von 40000000 auf 20000000 senken.
- **Bild steht auf dem Kopf.** Im Sketch `rotation` von 1 auf 3 ändern.
- **Das Herz leuchtet nicht.** LED umdrehen: langes Bein über 330 Ω an GP13, kurzes Bein an GND. Leuchtet das Herz, aber die Bord-LED nicht, ist die UF2-Datei für das falsche Board aufgespielt.
- **Ohne Display prüfen.** Seriellen Monitor über USB öffnen, 115200 Baud und „kein Zeilenende“ einstellen. `IILIII` senden. Das Ergebnis sollte dort erscheinen. Der Monitor ist optional.
- **Eine Taste reagiert nicht.** Prüft bei abgezogenem USB-Kabel mit Durchgangsprüfer, welche zwei Kontakte beim Drücken schließen. Verwechselt die GP-Nummern nicht mit den physischen Pin-Nummern.
- **Der Zähler bleibt auf 0.** Der L-Schalter sitzt auf GP6. Nur mit der beschriebenen Brücke sieht auch GP14 diesen Druck. Erst nach Start des Messfensters tippen.

## Technische Quellen

- [Pico 2 und RP2350](https://www.raspberrypi.com/products/raspberry-pi-pico-2/) und [offizieller Anschlussplan](https://pip-assets.raspberrypi.com/categories/1005-raspberry-pi-pico-2/documents/RP-008301-DS-1-Pico-2-Pinout.pdf)
- [Arduino-Pico installieren und erstmals hochladen](https://arduino-pico.readthedocs.io/en/stable/install.html), [GPIO](https://arduino-pico.readthedocs.io/en/latest/digital.html)
- [Arduino Interrupts](https://docs.arduino.cc/language-reference/funktionen/external-interrupts/attachInterrupt/) und [Taster mit internem Pull-up](https://docs.arduino.cc/tutorials/generic/digital-input-pullup)
- [Waveshare 2inch LCD Module](https://www.waveshare.com/2inch-lcd-module.htm)
