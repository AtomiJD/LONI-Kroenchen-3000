# Die 15 LONI-Beispiele, Befehl für Befehl

Jedes Beispiel steht hier mit einem Befehl pro Zeile. Dahinter steht, was der Befehl macht.
In eckigen Klammern steht der **Stapel nach dem Befehl**, die oberste Zahl ganz rechts. `[]` heißt leer.
In Schleifen zeigt er den ersten Durchlauf. Ändert sich nichts am Stapel, fehlt die Klammer.

Die Beispiele sind fest in der Firmware gespeichert. Der **Kurzstart** gilt im leeren Editor (`IIO` leert ihn).

## So funktioniert LONI

- Ein Befehl besteht immer aus drei Tasten.
- Zahlen kommen auf einen Stapel. Befehle nehmen ihre Zahlen oben weg und legen das Ergebnis wieder oben ab.
- `ONL` und `ONO` zeigen die oberste Zahl nur an. Sie bleibt auf dem Stapel liegen.
- `OIL` und `OIN` öffnen einen Block, `OIO` schließt ihn.

## Alle Befehle

### Zahlen 0 bis 15

| | | | |
|---|---|---|---|
| `LLL` 0 | `LLO` 1 | `LLN` 2 | `LLI` 3 |
| `LOL` 4 | `LOO` 5 | `LON` 6 | `LOI` 7 |
| `LNL` 8 | `LNO` 9 | `LNN` 10 | `LNI` 11 |
| `LIL` 12 | `LIO` 13 | `LIN` 14 | `LII` 15 |

Größere Zahlen werden ausgerechnet, zum Beispiel 50 = 10 × 5 = `LNN LOO OON`.

### Stapel, Rechnen, Ausgabe, Ablauf

| Befehl | Wirkung | Kommt vor in |
|---|---|---|
| `OLL` | oberste Zahl kopieren | 04 bis 09, 11 |
| `OLO` | die beiden obersten Zahlen tauschen | 02, 07, 08 |
| `OLN` | zweitoberste Zahl nach oben kopieren | 02, 07, 08 |
| `OLI` | oberste Zahl wegwerfen | 06, 07, 08 |
| `OOL` | addieren | 02, 03, 05, 06, 07, 10, 11, 12 |
| `OOO` | subtrahieren: untere minus obere | 04, 07, 08, 09, 12 |
| `OON` | multiplizieren | 06, 08, 09, 10, 12, 13, 15 |
| `OOI` | ganzzahlig teilen: untere durch obere | 09 |
| `ONL` | oberste Zahl als Zahl anzeigen | 02 bis 09, 15 |
| `ONO` | oberste Zahl als ASCII-Zeichen anzeigen (32 bis 126) | 10, 12, 13 |
| `ONN` | neue Zeile | 04, 11, 13, 15 |
| `ONI` | nächsten Buchstaben groß schreiben | 01, 04, 13, 14, 15 |
| `OIL` | Zahl wegnehmen und den Block so oft wiederholen | 02, 04 bis 08, 10 bis 14 |
| `OIN` | Zahl wegnehmen, Block nur ausführen, wenn sie nicht 0 ist | 09 |
| `OII` | sonst (gehört zu `OIN`) | 09 |
| `OIO` | Ende des Blocks | 02, 04 bis 14 |
| `III` | Programmende und Start | alle |

`ONL` setzt zwischen zwei direkt aufeinanderfolgende Zahlen von selbst ein Leerzeichen.

### Buchstaben und Zeichen

| | | | |
|---|---|---|---|
| `NLL` a | `NLO` b | `NLN` c | `NLI` d |
| `NOL` e | `NOO` f | `NON` g | `NOI` h |
| `NNL` i | `NNO` j | `NNN` k | `NNI` l |
| `NIL` m | `NIO` n | `NIN` o | `NII` p |
| `ILL` q | `ILO` r | `ILN` s | `ILI` t |
| `IOL` u | `IOO` v | `ION` w | `IOI` x |
| `INL` y | `INO` z | `INN` Leerzeichen | `INI` ! |

### Pico-Erweiterungen

Diese Befehle bestehen aus zwei Gruppen.

| Befehl | Wirkung | Kommt vor in |
|---|---|---|
| `ONI ONN` | Ausgabe löschen (CLS) | 14, 15 |
| `ONI OLL` | Bord-LED und Leuchtherz: 1 an, 0 aus | 14 |
| `ONI OLN` | Ausgang GP15: 1 an, 0 aus | 14 |
| `ONI OLO` | GP14 lesen: 1 bei Verbindung nach GND, sonst 0 | 15 |
| `ONI OLI` | Zähler der Klicks an GP14 holen und auf 0 setzen | 15 |
| `ONI OIL` | Zahl wegnehmen und so viele Zehntelsekunden warten (0 bis 600) | 14, 15 |

### Editorbefehle

Sie bedienen den Editor und dürfen nicht im Programm stehen.

| Befehl | Wirkung |
|---|---|
| `IIL` | nächstes Beispiel laden, mit Zahl davor ein bestimmtes |
| `IIN` | letzte Dreiergruppe entfernen |
| `IIO` | Editor leeren, laufendes Programm stoppen |

## 01 - Hello World!

Kurzstart `LLOIILIII`

```text
ONI   nächster Buchstabe groß
NOI   H
NOL   e
NNI   l
NNI   l
NIN   o
INN   Leerzeichen
ONI   nächster Buchstabe groß
ION   W
NIN   o
ILO   r
NNI   l
NLI   d
INI   !
III   Ende
```

Ausgabe

```text
Hello World!
```

## 02 - Fibonacci

Kurzstart `LLNIILIII`

Aus dem Zahlenpaar a, b wird in jeder Runde b, a + b.

```text
LLL   0, die erste Zahl a                    [0]
LLO   1, die zweite Zahl b                   [0 1]
LNN   10, so viele Zahlen kommen             [0 1 10]
OIL   10-mal wiederholen                     [0 1]
OLO     a und b tauschen                     [1 0]
ONL     a anzeigen
OLN     b nach oben kopieren                 [1 0 1]
OOL     a + b, das neue b                    [1 1]
OIO   Ende der Schleife
III   Ende
```

Ausgabe

```text
0 1 1 2 3 5 8 13 21 34
```

## 03 - 2 + 3

Kurzstart `LLIIILIII`

```text
LLN   2                                      [2]
LLI   3                                      [2 3]
OOL   addieren                               [5]
ONL   Ergebnis anzeigen
III   Ende
```

Ausgabe

```text
5
```

## 04 - Countdown

Kurzstart `LOLIILIII`

```text
LOO   5, die Startzahl                       [5]
OLL   kopieren, für die Anzahl der Runden    [5 5]
OIL   5-mal wiederholen                      [5]
ONL     Zahl anzeigen
LLO     1                                    [5 1]
OOO     abziehen                             [4]
OIO   Ende der Schleife, danach              [0]
ONL   die 0 anzeigen
ONN   neue Zeile
ONI   nächster Buchstabe groß
NNI   L
NIN   o
ILN   s
INI   !
III   Ende
```

Ausgabe

```text
5 4 3 2 1 0
Los!
```

## 05 - Zweierpotenzen

Kurzstart `LOOIILIII`

```text
LLO   1, die erste Zahl                      [1]
LNL   8, so viele Zahlen kommen              [1 8]
OIL   8-mal wiederholen                      [1]
ONL     Zahl anzeigen
OLL     kopieren                             [1 1]
OOL     beide addieren, also verdoppeln      [2]
OIO   Ende der Schleife
III   Ende
```

Ausgabe

```text
1 2 4 8 16 32 64 128
```

## 06 - Quadratzahlen

Kurzstart `LONIILIII`

```text
LLO   1, die erste Zahl n                    [1]
LON   6, so viele Quadrate kommen            [1 6]
OIL   6-mal wiederholen                      [1]
OLL     n kopieren                           [1 1]
OLL     n noch einmal kopieren               [1 1 1]
OON     n × n                                [1 1]
ONL     Quadrat anzeigen
OLI     Quadrat wegwerfen, n bleibt          [1]
LLO     1                                    [1 1]
OOL     n um 1 erhöhen                       [2]
OIO   Ende der Schleife
III   Ende
```

Ausgabe

```text
1 4 9 16 25 36
```

## 07 - Summe 1 bis 10

Kurzstart `LOIIILIII`

Unten liegt die Summe, darüber der Zähler. Addiert wird 10 + 9 + 8 und so weiter bis 1.

```text
LLL   0, die Summe                           [0]
LNN   10, der Zähler                         [0 10]
OLL   kopieren, für die Anzahl der Runden    [0 10 10]
OIL   10-mal wiederholen                     [0 10]
OLO     Summe nach oben tauschen             [10 0]
OLN     Zähler nach oben kopieren            [10 0 10]
OOL     zur Summe addieren                   [10 10]
OLO     Zähler wieder nach oben tauschen     [10 10]
LLO     1                                    [10 10 1]
OOO     Zähler um 1 verringern               [10 9]
OIO   Ende der Schleife, danach              [55 0]
OLI   Zähler wegwerfen                       [55]
ONL   Summe anzeigen
III   Ende
```

Ausgabe

```text
55
```

## 08 - Fakultät von 6

Kurzstart `LNLIILIII`

Der Aufbau ist wie bei 07, nur wird multipliziert und mit 1 begonnen: 6 × 5 × 4 × 3 × 2 × 1.

```text
LLO   1, das Produkt                         [1]
LON   6, der Zähler                          [1 6]
OLL   kopieren, für die Anzahl der Runden    [1 6 6]
OIL   6-mal wiederholen                      [1 6]
OLO     Produkt nach oben tauschen           [6 1]
OLN     Zähler nach oben kopieren            [6 1 6]
OON     mit dem Produkt multiplizieren       [6 6]
OLO     Zähler wieder nach oben tauschen     [6 6]
LLO     1                                    [6 6 1]
OOO     Zähler um 1 verringern               [6 5]
OIO   Ende der Schleife, danach              [720 0]
OLI   Zähler wegwerfen                       [720]
ONL   Produkt anzeigen
III   Ende
```

Ausgabe

```text
720
```

## 09 - Gerade oder ungerade

Kurzstart `LNOIILIII`

Die Zahl wird ganzzahlig halbiert und wieder verdoppelt. Fehlt danach 1, war sie ungerade.
Mit `LIL` (12) statt `LIO` am Anfang kommt „12 gerade“.

```text
LIO   13, die geprüfte Zahl                  [13]
ONL   Zahl anzeigen
INN   Leerzeichen
OLL   kopieren                               [13 13]
LLN   2                                      [13 13 2]
OOI   ganzzahlig teilen                      [13 6]
LLN   2                                      [13 6 2]
OON   multiplizieren                         [13 12]
OOO   abziehen, übrig bleibt der Rest        [1]
OIN   wenn der Rest nicht 0 ist              []
IOL     u
NIO     n
NON     g
NOL     e
ILO     r
NLL     a
NLI     d
NOL     e
OII   sonst
NON     g
NOL     e
ILO     r
NLL     a
NLI     d
NOL     e
OIO   Ende der Verzweigung
III   Ende
```

Ausgabe

```text
13 ungerade
```

## 10 - Alphabet

Kurzstart `LNNIILIII`

Das große A hat den ASCII-Wert 65, die anderen Buchstaben folgen der Reihe nach.

```text
LON   6                                      [6]
LNN   10                                     [6 10]
OON   multiplizieren                         [60]
LOO   5                                      [60 5]
OOL   addieren, ergibt 65 = A                [65]
LIO   13                                     [65 13]
LLN   2                                      [65 13 2]
OON   multiplizieren, 26 Buchstaben          [65 26]
OIL   26-mal wiederholen                     [65]
ONO     als Zeichen anzeigen
LLO     1                                    [65 1]
OOL     nächster Buchstabe                   [66]
OIO   Ende der Schleife
III   Ende
```

Ausgabe

```text
ABCDEFGHIJKLMNOPQRSTUVWXYZ
```

## 11 - Treppe

Kurzstart `LNIIILIII`

Eine Schleife in der Schleife: außen die Zeilen, innen die Ausrufezeichen.

```text
LLO   1, die Länge der ersten Zeile          [1]
LOO   5, so viele Zeilen kommen              [1 5]
OIL   5-mal wiederholen                      [1]
OLL     Länge kopieren                       [1 1]
OIL     so oft wie die Länge wiederholen     [1]
INI       !
OIO     Ende der inneren Schleife
ONN     neue Zeile
LLO     1                                    [1 1]
OOL     nächste Zeile um 1 länger            [2]
OIO   Ende der äußeren Schleife
III   Ende
```

Ausgabe

```text
!
!!
!!!
!!!!
!!!!!
```

## 12 - SOS in Morse

Kurzstart `LILIILIII`

Der Punkt hat den ASCII-Wert 46, der Strich 45. Deshalb genügt minus 1 und plus 1 zum Wechseln.

```text
LOL   4                                      [4]
LNN   10                                     [4 10]
OON   multiplizieren                         [40]
LON   6                                      [40 6]
OOL   addieren, ergibt 46 = Punkt            [46]
LLI   3                                      [46 3]
OIL   3-mal wiederholen                      [46]
ONO     Punkt anzeigen
OIO   Ende der Schleife, S ist fertig
INN   Leerzeichen
LLO   1                                      [46 1]
OOO   abziehen, ergibt 45 = Strich           [45]
LLI   3                                      [45 3]
OIL   3-mal wiederholen                      [45]
ONO     Strich anzeigen
OIO   Ende der Schleife, O ist fertig
INN   Leerzeichen
LLO   1                                      [45 1]
OOL   addieren, wieder 46 = Punkt            [46]
LLI   3                                      [46 3]
OIL   3-mal wiederholen                      [46]
ONO     Punkt anzeigen
OIO   Ende der Schleife, S ist fertig
III   Ende
```

Ausgabe

```text
... --- ...
```

## 13 - Ein Herz für Loni

Kurzstart `LIOIILIII`

Das Zeichen # hat den ASCII-Wert 35. Die 35 bleibt das ganze Programm über auf dem Stapel liegen.
Auf dem Display erscheint # in Pink.

```text
LOO   5                                      [5]
LOI   7                                      [5 7]
OON   multiplizieren, ergibt 35 = #          [35]
INN   Zeile 1: Leerzeichen
ONO   #
ONO   #
INN   Leerzeichen
INN   Leerzeichen
ONO   #
ONO   #
ONN   neue Zeile
LNL   Zeile 2: 8                             [35 8]
OIL   8-mal wiederholen                      [35]
ONO     #
OIO   Ende der Schleife
ONN   neue Zeile
ONO   Zeile 3: #
ONO   #
ONI   nächster Buchstabe groß
NNI   L
NIN   o
NIO   n
NNL   i
ONO   #
ONO   #
ONN   neue Zeile
INN   Zeile 4: Leerzeichen
LON   6                                      [35 6]
OIL   6-mal wiederholen                      [35]
ONO     #
OIO   Ende der Schleife
ONN   neue Zeile
INN   Zeile 5: Leerzeichen
INN   Leerzeichen
LOL   4                                      [35 4]
OIL   4-mal wiederholen                      [35]
ONO     #
OIO   Ende der Schleife
ONN   neue Zeile
INN   Zeile 6: Leerzeichen
INN   Leerzeichen
INN   Leerzeichen
ONO   #
ONO   #
III   Ende
```

Ausgabe

```text
 ##  ##
########
##Loni##
 ######
  ####
   ##
```

## 14 - Blinklicht

Kurzstart `LINIILIII`

Die Bord-LED, das Leuchtherz und GP15 gehen dreimal gemeinsam an und aus, jeweils für 0,4 Sekunden.
Das Display zeigt dazu „An“ und „Aus“.

```text
LLI       3                                  [3]
OIL       3-mal wiederholen                  []
ONI ONN     Ausgabe löschen
ONI         nächster Buchstabe groß
NLL         A
NIO         n
LLO         1 = an                           [1]
ONI OLL     Bord-LED einschalten             []
LLO         1 = an                           [1]
ONI OLN     GP15 einschalten                 []
LOL         4                                [4]
ONI OIL     0,4 Sekunden warten              []
ONI ONN     Ausgabe löschen
ONI         nächster Buchstabe groß
NLL         A
IOL         u
ILN         s
LLL         0 = aus                          [0]
ONI OLL     Bord-LED ausschalten             []
LLL         0 = aus                          [0]
ONI OLN     GP15 ausschalten                 []
LOL         4                                [4]
ONI OIL     0,4 Sekunden warten              []
OIO       Ende der Schleife
III       Ende
```

Am Ende steht auf dem Display

```text
Aus
```

## 15 - IRQ-Zähler

Kurzstart `LIIIILIII`

Zählt fünf Sekunden lang, wie oft GP14 mit GND verbunden wird.
Ohne die Drahtbrücke aus der README (GP6 zu GP14) oder einen Taster an GP14 bleibt der Zähler auf 0.

```text
LOO       5                                  [5]
ONL       5 anzeigen
ILN       s
INN       Leerzeichen
ILI       t
NNL       i
NII       p
NII       p
NOL       e
NIO       n
INI       !
LNN       10                                 [5 10]
LOO       5                                  [5 10 5]
OON       multiplizieren                     [5 50]
ONI OIL   50 Zehntel = 5 Sekunden warten     [5]
ONI ONN   Ausgabe löschen
ONI       nächster Buchstabe groß
NNN       K
NNI       l
NNL       i
NLN       c
NNN       k
ILN       s
INN       Leerzeichen
ONI OLI   Klicks holen, Zähler auf 0         [5 Klicks]
ONL       Klicks anzeigen
ONN       neue Zeile
ONI       nächster Buchstabe groß
NLL       A
NNN       k
ILI       t
NNL       i
IOO       v
INN       Leerzeichen
ONI OLO   GP14 lesen, 1 = gedrückt           [5 Klicks 0]
ONL       Zustand anzeigen
III       Ende
```

Ausgabe nach drei Klicks bei losgelassener Taste

```text
Klicks 3
Aktiv 0
```

## Was die Beispiele nicht zeigen

Alle Funktionen der Sprache kommen in mindestens einem Beispiel vor. Es fehlen nur einzelne Werte:

- die Zahlen 9, 11, 12, 14 und 15 (`LNO`, `LNI`, `LIL`, `LIN`, `LII`)
- die Buchstaben b, f, j, m, q, x, y und z

Sie funktionieren genauso wie die anderen Zahlen und Buchstaben.

Nicht eigens gezeigt werden außerdem `OIN` ohne `OII`, negative Zahlen (zum Beispiel 2 - 3) und `OIL` mit 0, das den Block überspringt.

## Was LONI auf dem Pico noch nicht kann

Vieles davon gibt es schon als LONI 2 im Simulator, siehe README.md. Diese Liste beschreibt die heutige Firmware.

- Größer- und Kleiner-Vergleiche. `OIN` prüft nur, ob eine Zahl nicht 0 ist.
- Schleifen mit Abbruchbedingung oder ohne Ende. `OIL` braucht vorher eine feste Anzahl.
- Tasten im laufenden Programm abfragen. Nur GP14 ist lesbar.
- Variablen mit Namen, Unterprogramme und Zufallszahlen.
- Eigene Programme dauerhaft auf dem Pico speichern.

Alle 64 Dreiergruppen sind belegt. Für neue Befehle sind noch Kombinationen mit vorangestelltem `ONI` frei,
zum Beispiel `ONI OOL` oder `ONI OIN`. Bisher melden sie den Fehler „Nach ONI?“.
