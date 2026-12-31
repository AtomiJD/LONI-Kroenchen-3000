# LONI Krönchen 3000 auf dem Raspberry Pi Pico 2 W

> **In English:** LONI is a stack language written with only four keys: L, O, N and I. The Krönchen 3000 ("little crown") is the small Raspberry Pi Pico 2 computer for it, with a 2 inch display and games like Pong and Space Invaders, both written in LONI. Read [the story on my blog](https://www.atomijd.onl/blog-post-26.html) or [try it in your browser](https://www.atomijd.onl/loni2.html). The documentation is in German. Note: the LONI 2 firmware runs on a real Pico 2 W; the build for the Pico 2 without W is tested on a PC only.

Ein kleiner Rechner für vier Tasten, mit eigenem Display und 17 Programmen, darunter Pong und Space Invaders.
Zum Ausprobieren am PC einfach **LONI-Pico.html** im Browser öffnen.
Der Simulator arbeitet lokal. Er verändert keine Pins eines angeschlossenen Boards.

**Stand 31.12.2026** · Die Firmware **LONI 2** läuft auf einem echten **Pico 2 W**: Display, Menü, Pong und Space Invaders funktionieren, USB antwortet, und der Programmspeicher wird beim ersten Start angelegt. Die Fassung für den Pico 2 ohne W ist bisher nur am PC geprüft. Noch nicht auf dem Gerät geprüft sind das Leuchtherz, die Bord-LED, das Behalten gespeicherter Programme nach Ausstecken oder Firmware-Update und die Bildrate der Spiele.
Version 1 (**firmware/LoniKroenchen3000.uf2**) lief auf einem Pico 2 mit Display und vier Tasten, Beispiele 01 und 13. Sie bleibt als Rückweg im Ordner.

| Datei in firmware | Für |
|---|---|
| **Loni2-Pico2.uf2** | LONI 2, Pico 2, nur am PC geprüft |
| **Loni2-Pico2W.uf2** | LONI 2, Pico 2 W, auf Hardware getestet |
| LoniKroenchen3000.uf2 | Version 1, Pico 2, auf Hardware getestet |
| LoniKroenchen3000-Pico2.uf2, LoniKroenchen3000-Pico2W.uf2 | Version 1 mit Leuchtherz, ungetestet |

## LONI 2

Firmware und Simulator können dasselbe: Variablen, Vergleiche, Zufall, Unterprogramme, Grafik und Spiele. Alle Befehle stehen im Simulator unter „Befehle“, die Überlegungen dazu in **PLAN.md**. Die Spickzettel-PDFs zeigen noch Version 1.

- **Space Invaders** ist Beispiel 17. L und O fahren, I schießt und startet. Der Rekord bleibt gespeichert. Quelltext: **Spiele/Invaders.loni**.
- **Pong** ist Beispiel 16. L und O bewegen den linken Schläger, zu zweit N und I den rechten. Quelltext mit Erklärung: **Spiele/Pong.loni**.
- **L und O zusammen eine Sekunde halten** beendet jedes Programm. Im Editor öffnet es das Menü.
- **IIO** stoppt ein laufendes Programm, ohne es zu leeren. Erst ein zweites IIO leert. In Programmen, die selbst Tasten abfragen, gilt nur L + O.

Nur im Simulator:

- **Quelltext** schreibt ihr im Feld unter den Beispielen, einen oder mehrere Befehle pro Zeile. Nach zwei Leerzeichen oder einem Strichpunkt folgt die Erklärung.
- **Speichern** legt Programme im Browser ab. Wer die Browserdaten löscht, löscht auch sie. „Als Datei sichern“ ist die sichere Kopie.
- **Cursor:** ein Klick ins Programm oder die Pfeiltasten. Getippte Wörter landen dort, IIN löscht davor.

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

1. BOOTSEL gedrückt halten, das Board mit einem USB-Datenkabel verbinden, Taste loslassen. Am PC erscheint ein Laufwerk **RP2350**. Heißt es RPI-RP2, ist es ein Pico 1. Dafür gibt es keine Firmware.
2. **Loni2-Pico2.uf2** oder **Loni2-Pico2W.uf2** auf das Laufwerk kopieren. Das ersetzt die bisherige Firmware. Der Pico startet danach selbst.
3. Das Display sollte die Krone und „LONI KRÖNCHEN 3000“ zeigen. Mit **IILIII** testen. Danach reicht Strom über USB.

**Achtung:** Beim ersten Start legt LONI 2 im Flash einen Bereich von 1 MB für Programme an und überschreibt, was dort lag. Lief auf dem Pico vorher etwas mit eigenen Dateien im Flash, zum Beispiel jdBasic, sind diese Dateien danach verloren. Spätere LONI-Versionen mit derselben Aufteilung sollen die Programme behalten. Geprüft ist das auf dem Pico noch nicht.

### Selbst bauen

Unter WSL oder Linux mit pico-sdk 2.x, Arm GNU, CMake und Ninja:

```sh
sh pico/bauen.sh
```

Das Skript sucht das SDK in `~/pico2350/pico-sdk` und den Compiler in `~/pico2350/toolchain`. Andere Orte gebt ihr mit `PICO_SDK_PATH` und `PICO_TOOLCHAIN_PATH` an.
Nach Änderungen an Beispiele.md oder im Ordner Spiele zuerst `jdBasic Werkzeug/loni.jdb beispiele` aufrufen. Das erzeugt die eingebauten Beispiele neu.

| Datei in pico | Inhalt |
|---|---|
| loni2.h | Sprachkern |
| geraet.h | Editor, Menü, Bildschirme, USB-Befehle |
| speicher.h, littlefs | Dateien im Flash |
| anzeige.h | Entprellen, Bildvergleich |
| main.cpp | Pins, Display, Tasten, Flash, USB |

Der Arduino-Sketch von Version 1 liegt weiter in **LoniPico**. Er braucht die Adafruit-Bibliotheken GFX, ST7735/ST7789 und BusIO sowie das Board-Paket von Earle F. Philhower.

## 3. Mit den vier Tasten programmieren

Es gelten die Befehle auf dem ursprünglichen Spickzettel. **IIL** lädt die erste Vorlage, jedes weitere **IIL** die nächste.
Eine einzelne Zahl von 1 bis 15 allein im Editor, gefolgt von **IIL**, wählt stattdessen die Vorlagennummer. **III** startet.
Beispielsweise lädt **LIOIIL** das Herz. Erst **III** führt es aus. Die Kurzstarts in der Tabelle sind Tastaturaktionen. In .loni-Dateien steht der vollständige Quellcode einschließlich III.

- **IIN** nimmt das Wort vor dem Cursor zurück, normalerweise das letzte. Eine angefangene Gruppe zuerst vervollständigen.
- **IIO** leert den Editor und schaltet die Ausgänge aus. Während eines Programms stoppt es nur.
- Kurze Ausgaben erscheinen in großer Schrift, das Zeichen # in Pink. Lange Ausgaben zeigen die letzten 13 Zeilen zu je 26 Zeichen. Nach einem Lauf startet III erneut, IIN bearbeitet weiter, jedes andere Wort beginnt ein neues Programm.
- Eigene Programme bleiben erhalten, wenn ihr sie im Menü speichert.

### Menü und Speichern

L + O eine Sekunde halten öffnet das Menü. L und O blättern, I wählt, N geht zurück.

- **Speichern** fragt nach einem Namen aus höchstens 12 Buchstaben: L und O drehen das Buchstabenrad, I nimmt den Buchstaben, N löscht den letzten. Das Sternchen im Rad ist „fertig“, ein L vor dem a.
- **Laden** und **Löschen** zeigen die eigenen Programme.
- **Beispiele** zeigt alle 17 eingebauten.
- **Bearbeiten** bewegt den Cursor mit L und O durch das Programm. N löscht das Wort davor, I beendet das Bearbeiten. Getippte Wörter landen danach am Cursor.
- **Letzter Start** holt das eigene Programm zurück, das zuletzt gestartet wurde, auch nach dem Ausschalten.

### Programme vom PC schicken

Lange Programme schreibt ihr am PC als Text und schickt sie über USB. Welcher COM-Port es ist, zeigt der Geräte-Manager. Dieser Weg ist mit einem echten Pico noch nicht ausprobiert.

```sh
jdBasic Werkzeug/loni.jdb pruefen Spiele/Pong.loni
jdBasic Werkzeug/loni.jdb senden COM20 Spiele/Pong.loni MeinPong
jdBasic Werkzeug/loni.jdb liste COM20
jdBasic Werkzeug/loni.jdb holen COM20 MeinPong Kopie.loni
```

`senden` überschreibt nur mit dem Zusatz `ersetzen` am Ende. Im seriellen Monitor (115200 Baud) wirken die Buchstaben L, O, N, I wie Tasten. Zeilen mit `:` sind Befehle: `:list`, `:put NAME CODE`, `:put! NAME CODE`, `:get [NAME]`, `:load NAME`, `:run [NAME]`, `:stop`, `:del NAME`, `:menu`, `:info` (Bilder pro Sekunde und Übertragungszeit), `:shot` (Bildschirminhalt).

### Beispiele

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

## 5. Tests und Grenzen

| Grenze | Wert |
|---|---|
| Programmlänge | 2.048 Wörter einschließlich III |
| Stapel | 128 Zahlen, 32 Bit mit Vorzeichen |
| Blöcke ineinander | 32 |
| Unterprogramme ineinander | 16 |
| Textausgabe | 1.024 Zeichen |
| Schritte zwischen zwei Bildern oder Pausen | 100.000 |
| Feld | 512 Plätze, 496 bis 511 bleiben pro Programm gespeichert |
| Eigene Programme | die Listen zeigen höchstens 64 |

Bleibende Feldplätze schreibt der Pico am Programmende, beim Stopp und in Pausen. In Pausen höchstens fünfmal kurz hintereinander, danach alle 30 Sekunden. Das schont den Flash.

Der Simulator ist die Vorlage für die Firmware. Geprüft wird beides ohne Pico:

```sh
node Tests/simulator.mjs
node Tests/oberflaeche.mjs
node Tests/spur.mjs zufall > ORDNER/zufall.txt
node Tests/spur.mjs bilder > ORDNER/bilder.txt
sh Tests/pruefen.sh ORDNER
```

- **simulator.mjs** prüft den Sprachkern im Browser, **oberflaeche.mjs** die Bedienung (braucht Chrome).
- **pruefen.sh** läuft unter WSL oder Linux. Es vergleicht den Kern der Firmware mit dem Simulator: die Testfälle aus Tests/sprache.txt, 6.000 Zufallsprogramme und die Bilder von Pong und Invaders. Dazu bedient es Editor, Menü, Speicher und USB-Befehle und simuliert Stromausfälle beim Speichern.

**loni.cpp** und **Tests/test.cpp** gehören zu Version 1.

## 6. Falls etwas hakt

- **Display bleibt dunkel.** Strom trennen. VCC, GND und BL nach Beschriftung prüfen. Das Licht geht erst an, wenn das erste Bild übertragen ist.
- **Licht an, aber kein oder ein gestörtes Bild.** DIN, CLK, CS, DC und RST prüfen. Bei langen Kabeln in pico/main.cpp `spiSpeed` von 40000000 auf 20000000 senken und neu bauen.
- **Bild steht auf dem Kopf.** In pico/main.cpp `rotation` von 0xa0 auf 0x60 ändern und neu bauen.
- **Das Herz leuchtet nicht.** LED umdrehen: langes Bein über 330 Ω an GP13, kurzes Bein an GND. Leuchtet das Herz, aber die Bord-LED nicht, ist die UF2-Datei für das falsche Board aufgespielt.
- **Ohne Display prüfen.** Seriellen Monitor über USB öffnen, 115200 Baud und „kein Zeilenende“ einstellen. `IILIII` senden. Das Ergebnis sollte dort erscheinen. Der Monitor ist optional.
- **Eine Taste reagiert nicht.** Prüft bei abgezogenem USB-Kabel mit Durchgangsprüfer, welche zwei Kontakte beim Drücken schließen. Verwechselt die GP-Nummern nicht mit den physischen Pin-Nummern.
- **Der Zähler bleibt auf 0.** Der L-Schalter sitzt auf GP6. Nur mit der beschriebenen Brücke sieht auch GP14 diesen Druck. Erst nach Start des Messfensters tippen.

## Technische Quellen

- [Pico 2 und RP2350](https://www.raspberrypi.com/products/raspberry-pi-pico-2/) und [offizieller Anschlussplan](https://pip-assets.raspberrypi.com/categories/1005-raspberry-pi-pico-2/documents/RP-008301-DS-1-Pico-2-Pinout.pdf)
- [Arduino-Pico installieren und erstmals hochladen](https://arduino-pico.readthedocs.io/en/stable/install.html), [GPIO](https://arduino-pico.readthedocs.io/en/latest/digital.html)
- [Arduino Interrupts](https://docs.arduino.cc/language-reference/funktionen/external-interrupts/attachInterrupt/) und [Taster mit internem Pull-up](https://docs.arduino.cc/tutorials/generic/digital-input-pullup)
- [Waveshare 2inch LCD Module](https://www.waveshare.com/2inch-lcd-module.htm)

## Lizenz

MIT, siehe [LICENSE](LICENSE). Die Lizenzen der fremden Teile stehen in [Lizenzen](Lizenzen/README.md).
