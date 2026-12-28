# Plan: LONI 2

Stand 28.12.2026. Alle Entscheidungen sind getroffen. Fertig sind der Browser-Simulator, Pong, Space Invaders und die Firmware für Pico 2 und Pico 2 W. Die Firmware ist am PC gegen den Simulator geprüft, aber noch auf keinem Pico gelaufen. Offen ist deshalb alles, was unten eine Messung oder Probe auf dem Gerät verlangt: Bildrate (Schritte 0 und 3), Ausstecken und Firmware-Update (Schritt 2), L + O in der Hand (Schritt 2).

**Ziel:** LONI wird eine vollständige kleine Programmiersprache. Programme lassen sich auf dem Pico speichern und laden.
Das erste Spiel in LONI ist Pong. Space Invaders ist der Maßstab für das Sprachdesign.

**Was bleibt**

- Vier Tasten, drei Tasten pro Wort, Zahlen auf dem Stapel.
- Alle heutigen Programme laufen unverändert. Neue Befehle nutzen nur Kombinationen, die heute ein Fehler sind.

## 1. Entscheidungen, die wir durchgehen

| Nr. | Frage | Vorschlag |
|---|---|---|
| E1 | Variablen: Nummern oder Buchstaben? | 16 Nummern (0 bis 15). Lesen kostet nur 2 Wörter, mit Buchstaben wären es 3. Invaders braucht geschätzt 15 davon (Schiff, Schuss x/y, Block x/y/Richtung, Animation, Restgegner, Punkte, Leben, Level, Takt, drei Hilfswerte), Bomben liegen im Feld. Das ist knapp, aber machbar. **Entschieden 28.12.2026: ja.** |
| E2 | Wie erreicht man das Menü und beendet ein Spiel? | L und O zusammen eine Sekunde halten. In Spielen sind das Gegenrichtungen, die niemand gleichzeitig braucht. L + I scheidet aus, das wäre Laufen und Schießen. **Entschieden 28.12.2026: ja.** |
| E3 | Wie heißen gespeicherte Programme? | Kurzer Name aus Buchstaben, höchstens 12 Zeichen. **Entschieden 28.12.2026: ja.** |
| E4 | Bildkoordinaten | Echte Pixel, 320 × 240. Vorläufig, bis die Bildrate in Schritt 0 gemessen ist. **Entschieden 28.12.2026: ja.** |
| E5 | Lange Programme am PC schreiben und per USB schicken? | Ja, zusätzlich zum Tippen am Gerät. **Entschieden 28.12.2026: ja.** |
| E6 | Ton? | Befehl vorsehen, Piezo an GP15 später. **Entschieden 28.12.2026: ja.** |
| E7 | Welche Geräte? | **Entschieden 28.12.2026:** Pico 2 und Pico 2 W, jeweils mit eigener UF2. Kein Pico 1, er hat für Invaders wenig RAM-Reserve. |
| E8 | Diesen Ordner zum Hauptordner machen und ein Git-Repository anlegen? | Ja. `LONI-Pico` bleibt unverändert als altes Archiv liegen. **Entschieden 28.12.2026: ja.** |
| E9 | Sprache der Dokumentation | **Entschieden 28.12.2026: Deutsch**, als Ausnahme von der globalen Regel. |

## 2. Neue Sprachbefehle

Hinter `ONI` sind heute 28 Wörter frei. 16 davon lesen Variablen, 12 werden Befehle. Damit sind alle vergeben.
Eines der zwölf, `ONI ONI`, öffnet eine zweite Ebene mit viel Platz für später.

In den Tabellen steht links vom Pfeil, was vom Stapel genommen wird, rechts, was dazukommt.

### 2.1 Kern

| Befehl | Stapel | Wirkung |
|---|---|---|
| `ONI` + Zahl 0 bis 15 | → Wert | Variable lesen |
| `ONI ONL` + Zahl 0 bis 15 | Wert → | in Variable speichern |
| `ONI ONO` + drei Ziffern | → Zahl | Zahl 000 bis 999 direkt eingeben, 320 = `ONI ONO LLI LLN LLL` |
| `ONI OOL` | a b → 0/1 | gleich? |
| `ONI OOO` | a b → 0/1 | a kleiner als b? |
| `ONI OOI` | a b → Rest | Rest der Division |
| `ONI OON` | n → Zahl | Zufallszahl von 0 bis n - 1 |
| `ONI OIN` ... `OIO` | | Endlosschleife |
| `ONI OII` | Wert → | innerste Schleife verlassen, wenn der Wert nicht 0 ist |
| `ONI INN` + Buchstabe ... `OIO` | | Unterprogramm a bis z festlegen |
| `ONI INI` + Buchstabe | | Unterprogramm aufrufen |
| `ONI OIO` | | Unterprogramm vorzeitig verlassen |
| `ONI ONI` + Buchstabe | | zweite Ebene, siehe 2.2 |

Das reicht auch für den Rest, ohne weitere Befehle:

- **Größer als:** vorher `OLO` (tauschen).
- **Und / Oder:** Vergleiche liefern 0 oder 1. Und = `OON` (mal), Oder = `OOL` (plus).
- **Nicht:** `LLL ONI OOL` (gleich 0?).
- **Solange / Bis:** Endlosschleife mit `ONI OII` am Anfang oder Ende.

### 2.2 Zweite Ebene: Spiele

Der Buchstabe ist jeweils der Anfang des deutschen Wortes.

| Befehl | Stapel | Wirkung |
|---|---|---|
| `ONI ONI` t | n → 0/1 | **T**aste gehalten? 0 = L, 1 = O, 2 = N, 3 = I |
| `ONI ONI` e | n → 0/1 | Taste seit der letzten Abfrage **e**inmal neu gedrückt? |
| `ONI ONI` l | | Bild **l**öschen |
| `ONI ONI` f | n → | **F**arbe 0 bis 15 wählen |
| `ONI ONI` r | x y b h → | gefülltes **R**echteck |
| `ONI ONI` g | x y → | Textposition: **g**ehe zu |
| `ONI ONI` z | n → | **Z**oom 1 bis 4 für Text und Muster |
| `ONI ONI` b | | **B**ild zeigen und auf den nächsten Takt warten (Ziel 30 pro Sekunde) |
| `ONI ONI` m + Nummer + 16 Zahlen | | **M**uster 8 × 8 festlegen, zwei Zahlen pro Zeile |
| `ONI ONI` s | nr x y → | Muster zeichnen (**S**prite) |
| `ONI ONI` h | i → Wert | Wert aus Feld i **h**olen |
| `ONI ONI` a | Wert i → | Wert in Feld i **a**blegen |
| `ONI ONI` u | → ms | **U**hr in Millisekunden |
| `ONI ONI` n | hz zehntel → | **N**ote spielen (später) |
| `ONI ONI` q | | Programm sofort beenden |

- Das Feld hat 512 Plätze. Die letzten 16 bleiben pro Programm gespeichert, zum Beispiel für den Highscore.
- Sobald ein Programm zeichnet, gehen `ONL`, `ONO` und Buchstaben an die Textposition im Bild.
- `b` macht das Spiel überall gleich schnell, egal wie viel gerechnet wird.

### 2.3 Probe: So sähe Pong aus

„Wenn L gehalten wird, Schläger 4 Pixel nach oben“, Variable 1 ist die Schlägerhöhe:

```text
LLL           Taste 0 = L
ONI ONI ILI   gehalten?
OIN           wenn ja
ONI LLO         Variable 1 lesen
LOL             4
OOO             abziehen
ONI ONL LLO     in Variable 1 speichern
OIO           Ende
```

„Wenn der Ball oben anstößt, Richtung umdrehen“, Variable 3 ist die Ballhöhe, 5 die Richtung:

```text
ONI LLI       Ballhöhe lesen
LNN LLN OON   20
ONI OOO       kleiner als 20?
OIN           wenn ja
LLL             0
ONI LOO         Richtung lesen
OOO             0 - Richtung
ONI ONL LOO     Richtung speichern
OIO           Ende
```

### 2.4 Probe: Reicht das für Space Invaders?

| Bedarf | Lösung |
|---|---|
| 55 Gegner, lebendig oder nicht | 55 Plätze im Feld |
| Gegner, Schiff, Schüsse zeichnen | Muster 8 × 8 mit Zoom 2, etwa 8 verschiedene |
| Treffer | Zeile und Spalte aus der Schussposition berechnen (Teilen), dann im Feld nachsehen |
| Bewegen und gleichzeitig schießen | Tasten einzeln auf „gehalten“ prüfen |
| Bomben fallen zufällig | Zufallszahl |
| Übersichtlicher Code | Unterprogramme |
| Level, Leben, Punkte, Highscore | Variablen und die gespeicherten Feldplätze |

Eigene Befehle für Kollisionen sind damit nicht nötig.

## 3. Grenzen des Interpreters

| | Heute | Neu |
|---|---|---|
| Programmlänge | 512 Wörter | 2048 Wörter |
| Schrittlimit | 100.000 pro Programm | 100.000 zwischen zwei Bildern oder Pausen |
| Tempo | höchstens 96 Befehle pro Durchlauf | feste Zeitscheibe, etwa 2 ms |
| Stopp mit `IIO` | immer | nicht in Programmen, die Tasten abfragen, dort L + O halten |

- **Das Schrittlimit** fängt weiter Programme ab, die sich aufhängen, stört aber kein Spiel.
- **`IIO`** würde man beim Spielen versehentlich drücken. Deshalb gilt dort nur L + O.
- **Unterprogramme** dürfen einander und sich selbst aufrufen, höchstens 16 Ebenen tief. Danach kommt eine Fehlermeldung.
- **Schleifen verlassen:** `ONI OII` und `ONI OIO` müssen offene Schleifenzähler sauber abräumen. Das ist die fehleranfälligste Stelle im Kern und bekommt eigene Tests.

### Bildrate

Ein volles Bild braucht rechnerisch gut 30 ms, also höchstens etwa 32 Bilder pro Sekunde. Das gilt nur, wenn der Bus wirklich mit 40 MHz läuft und die Bibliothek in Blöcken sendet. Beides ist noch nicht gemessen.
Deshalb überträgt die Firmware je Zeile nur den geänderten Bereich. Dazu vergleicht sie jedes Bild mit dem zuletzt gesendeten. Sonst gälte nach „löschen, neu zeichnen“ immer alles als geändert. `:info` über USB zeigt Bilder pro Sekunde und die längste Übertragung.
Reserven, falls nötig: zweiter Bildpuffer oder Übertragung per DMA.

## 4. Speichern, Laden, Bearbeiten

### 4.1 Menü (L + O halten)

L und O blättern, I wählt, N geht zurück.

- **Speichern:** Name eingeben, vorhandene Namen fragen vor dem Überschreiben nach
- **Laden:** Liste der eigenen Programme
- **Beispiele:** die eingebauten, wie heute `IIL`
- **Bearbeiten:** mit Cursor durch das Programm, Wort einfügen oder löschen
- **Löschen:** mit Rückfrage

Das Bearbeiten ist wichtiger, als es klingt: Heute kann man nur am Ende anfügen oder löschen. Ein Fehler in Wort 20 von 250 hieße, 230 Wörter neu zu tippen.

### 4.2 Technik

- Dateien liegen im Flash (LittleFS), dafür reserviert die Firmware 1 MB. Sie überstehen Ausschalten.
- Ein normales Firmware-Update soll die Programme erhalten, solange die Aufteilung gleich bleibt. Das prüfen wir ausdrücklich.
- Der aktuelle Editorinhalt wird vor jedem Start automatisch gesichert.
- Programme werden nur geschrieben, wenn keines läuft. Einzige Ausnahme sind die bleibenden Feldplätze: Sie werden auch in Pausen gesichert, weil Invaders nie von selbst endet. Das Schreiben hält den Pico kurz an.
- Speichern läuft über eine zweite Datei und Umbenennen, damit ein Stromausfall nichts zerstört.

### 4.3 Übertragung per USB

Pong ist 706 Wörter lang, also 2.118 Tastendrücke. Die erste Schätzung von 200 bis 300 Wörtern war viel zu niedrig. Invaders hat 1.471 Wörter. Daher sind Quelltext am PC und Übertragung per USB nicht Beiwerk, sondern der Hauptweg. Die Grenze von 2.048 Wörtern reicht dafür, viel Luft bleibt aber nicht.

- Zeilen mit `:` am Anfang sind Befehle an den Pico: `:list`, `:put`, `:get`, `:run`, `:stop`, `:del`.
- Einzelne Buchstaben funktionieren über USB weiter wie heute.
- Am PC dürfen Programme Kommentare haben, der Simulator kann das schon (Beispiel: Spiele/Pong.loni). Ein jdBasic-Werkzeug entfernt sie und schickt nur den Code.
- jdBasic hat dafür fertige Befehle (`SERIAL.OPEN` und weitere). Mit dem Pico ausprobiert ist das noch nicht.

## 5. Umsetzung in Schritten

**Neue Reihenfolge seit 28.12.2026:** Der Simulator kommt zuerst, weil gerade kein Pico zur Hand ist. Sprachkern, Grafik und Pong sind dort fertig und dienen der Firmware als Vorlage. Die Schritte 0 bis 3 holen das auf dem Pico nach.

Jeder Schritt endet mit etwas, das du auf dem Gerät ausprobieren kannst.

### Schritt 0: Grundlage

- Dieser Ordner wird der Hauptordner. Simulator, Tests und `.loni`-Dateien aus `LONI-Pico` herüberkopieren.
- Git-Repository anlegen, die heutige UF2 als Version 1 aufheben.
- Entschieden 28.12.2026: gebaut wird mit dem pico-sdk 2.3.0 unter WSL, wie die jdBasic-Demos in cc/embedded/pico. SDK, Compiler und LittleFS sind schon da, die Boards `pico2` und `pico2_w` ebenfalls. Dafür brauchen wir einen eigenen kleinen Treiber für das ST7789-Display statt der Adafruit-Bibliotheken. Die Schrift bleibt die von Adafruit GFX (6 × 8), auch im Simulator. Die Tabelle übernehmen wir ohne die Bibliothek. Die Tests des Simulators laufen mit Node.
- Tests auf das neue Display umstellen und mit dem g++ unter WSL übersetzen.
- Auf dem Pico messen, wie lange ein volles Bild wirklich braucht. Davon hängen E4 und der Takt von `b` ab.

**Fertig, wenn** die unveränderte Firmware selbst gebaut auf dem Pico läuft und alle 15 Beispiele stimmen.

### Schritt 1: Sprachkern

- Alle Befehle aus 2.1, dazu das Feld (`h`, `a`) und die Uhr.
- Neue Grenzen aus Abschnitt 3.
- Dieselben Testfälle wie im Simulator bestehen: Tests/sprache.txt

**Fertig, wenn** ein Zahlenspiel in LONI läuft, zum Beispiel ein Würfel mit Zufall und Unterprogramm.

### Schritt 2: Speichern und Laden

- Menü, Dateien, automatische Sicherung, Bearbeiten mit Cursor, USB-Übertragung.

**Fertig, wenn** ein Programm Ausstecken und Firmware-Update übersteht und vom PC auf den Pico kommt.

### Schritt 3: Grafik und Tasten

- Alle Befehle aus 2.2 außer Ton.
- Messprogramm: Wie viele Bilder pro Sekunde schaffen 55 bewegte Muster?
- Prüfstand am PC: derselbe Kern zeichnet in eine Bilddatei, mit vorgegebenen Tastendrücken und Uhrzeit. So kann Claude Spiele selbst ansehen und testen, denn das Display am Pico sieht Claude nicht.

**Fertig, wenn** diese Messung mindestens 20, besser 30 Bilder pro Sekunde ergibt. Damit ist Invaders abgesichert, bevor wir es schreiben.

### Schritt 4: Pong in LONI (im Simulator fertig)

1. Schläger bewegen
2. Ball und Abprallen
3. Punkte und Spielende
4. Computergegner, dann zwei Spieler (L/O gegen N/I)

**Fertig, wenn** es Spaß macht und als Beispiel 16 mit Erklärung in Beispiele.md steht.

### Schritt 5: Simulator und Spickzettel (Simulator fertig)

- Der Browser-Simulator hat einen eigenen Interpreter in JavaScript und braucht alle neuen Befehle.
- Gemeinsame Testprogramme mit erwarteter Ausgabe laufen gegen beide Interpreter, damit sie nicht auseinanderlaufen.
- README, Beispiele.md und Spickzettel ergänzen.

### Schritt 6: Space Invaders in LONI (im Simulator fertig)

Ergebnis: Die Sprache reicht ohne weitere Befehle. Alle 16 Variablen sind belegt. Ein Bild braucht höchstens rund 4.100 Schritte, bei 30 Bildern pro Sekunde also etwa 125.000 Schritte pro Sekunde. Das ist die Vorgabe für die Firmware. Deckungen für das Schiff gibt es noch nicht.

1. Schiff und Schuss
2. Gegnerblock mit Bewegung
3. Treffer und Punkte
4. Bomben, Leben, Level, Highscore

### Später

Ton, Hangman (eine Wortliste bräuchte einen Befehl für Text im Programm), weitere Spiele.

## 6. Risiken

| Risiko | Vorsorge |
|---|---|
| Invaders wird zu langsam | Messung schon in Schritt 3, Reserven in Abschnitt 3 |
| Programme werden mit drei Tasten pro Wort sehr lang (Pong: 706, Invaders: 1.471 Wörter) | Quelltext am PC, Übertragung per USB, Unterprogramme, Cursor im Editor |
| Zwei Interpreter verhalten sich verschieden | gemeinsame Testprogramme |
| Neue Befehle ändern alte Programme | die 15 Beispiele laufen bei jedem Schritt als Test mit |
| L + O ist unbequem oder wird aus Versehen gehalten | in Schritt 2 am Gerät ausprobieren, vor dem Pong-Bau |
