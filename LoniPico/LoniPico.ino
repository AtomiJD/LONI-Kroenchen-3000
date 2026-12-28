// LONI Krönchen 3000 | Raspberry Pi Pico 2 W oder Pico 2 (RP2350), Arduino-Pico von Earle F. Philhower
// Beim Pico 2 W hängt die Bord-LED am Funkchip. LED_BUILTIN passt sich an, wenn in der
// Arduino IDE das Board "Raspberry Pi Pico 2W" gewählt ist.
// Display: Waveshare 2inch LCD Module, ST7789, 240 x 320, SPI, quer eingebaut.
// Bibliotheken: Adafruit ST7735 and ST7789 Library, Adafruit GFX Library, Adafruit BusIO.
// Den gesamten Ordner LoniPico in der Arduino IDE öffnen.
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "Loni.h"

constexpr uint8_t keys[] = {6,7,8,9};   // L O N I, jeweils Taster gegen GND
constexpr uint8_t inputPin=14, outputPin=15;
constexpr uint8_t heartPin=13;          // Leuchtherz vorn, 330 Ohm und LED nach GND
// Display an SPI0. VCC an 3V3(OUT), GND an GND.
constexpr uint8_t csPin=17, clkPin=18, dinPin=19, dcPin=20, rstPin=21, blPin=22;
constexpr uint8_t rotation=1;           // Steht das Bild auf dem Kopf: 3
constexpr int16_t W=320, H=240;
constexpr int16_t bodyTop=20;           // Unter der Kopfzeile
constexpr int16_t stripe=16;            // Bildzeilen pro SPI-Paket

// Farben im Format RGB565
constexpr uint16_t night=0x2043, pink=0xfab3, rose=0xfdfa, gold=0xfe66,
                   white=0xffff, coral=0xfc0c, mint=0x8f16, sky=0x965f;

loni::Computer computer;
loni::Button buttons[4];
Adafruit_ST7789 screen(&SPI,csPin,dcPin,rstPin);
GFXcanvas16 canvas(W,H);                // 153600 Byte RAM, dafür flackert nichts
bool dirty=true, lit=false;
uint32_t drawnAt=0;
int16_t sendY=H;                        // H bedeutet: Bild vollständig übertragen

// Nur GP14 benutzt einen IRQ. Keine Ausgabe, SPI-Aufrufe oder Wartezeiten hier.
// 25 ms Sperrzeit eignen sich für Taster, nicht als Hochfrequenzzähler.
volatile uint32_t previousEdge=0;
volatile int32_t edgeCount=0;
void captureEdge() {
    const uint32_t t=micros();
    if (uint32_t(t-previousEdge)<25000u) return;
    previousEdge=t;
    if (edgeCount<INT32_MAX) edgeCount=edgeCount+1;
}

struct Board {
    void led(bool on) {                  // Bord-LED und Leuchtherz gemeinsam
        digitalWrite(LED_BUILTIN,on?HIGH:LOW);
        digitalWrite(heartPin,on?HIGH:LOW);
    }
    void output(bool on) { digitalWrite(outputPin,on?HIGH:LOW); }
    void off() { led(false); output(false); }
    bool pressed() const { return digitalRead(inputPin)==LOW; }
    int32_t takeEdges() {
        // Nur von loop() auf Core 0 aufrufen. Lesen und Löschen bilden eine Einheit.
        noInterrupts();
        const int32_t result=edgeCount;
        edgeCount=0;
        interrupts();
        return result;
    }
} board;

void textAt(int16_t x, int16_t y, uint8_t size, uint16_t color, const char* text) {
    canvas.setTextSize(size);
    canvas.setTextColor(color);
    canvas.setCursor(x,y);
    canvas.print(text);
}
void centered(int16_t y, uint8_t size, uint16_t color, const char* text) {
    textAt(int16_t((W-int16_t(strlen(text))*6*size+size)/2),y,size,color,text);
}
void header(const char* text, uint16_t color) {
    textAt(4,0,2,color,text);
    canvas.drawFastHLine(0,17,W,color);
}

// Größte Schrift, bei der die Ausgabe ohne Umbruch passt. Sonst Größe 2 mit
// Umbruch, und es bleiben die letzten 13 Zeilen stehen.
void showText(const char* text) {
    constexpr unsigned maxRows=13, maxColumns=26;
    unsigned lines=1, col=0, widest=0;
    for (const char* p=text; *p; ++p) {
        if (*p=='\n') { if (!p[1]) break; ++lines; col=0; }
        else if (++col>widest) widest=col;
    }
    uint8_t size=2;
    for (uint8_t s=4; s>2; --s) {
        if (widest*6*s<=unsigned(W) && lines*8*s-s<=unsigned(H-bodyTop)) { size=s; break; }
    }
    char rows[maxRows][maxColumns+1]={};
    unsigned r=0; col=0;
    for (const char* p=text; *p; ++p) {
        if (*p=='\n' && !p[1]) break;
        if (*p=='\n' || col==maxColumns) {
            ++r; col=0; rows[r%maxRows][0]=0;
            if (*p=='\n') continue;
        }
        rows[r%maxRows][col++]=*p;
        rows[r%maxRows][col]=0;
    }
    const unsigned start=r>=maxRows ? r-maxRows+1 : 0;
    if (start) header("LONI | Ende des Texts",pink); // steht statt der Statuszeile
    // Mehrzeilige Bilder wie das Herz stehen als Block in der Mitte.
    const int16_t left=size>2 ? int16_t((W-int16_t(widest*6*size)+size)/2) : 4;
    canvas.setTextSize(size);
    for (unsigned j=start; j<=r; ++j) {
        canvas.setCursor(left,int16_t(bodyTop+(j-start)*8*size));
        for (const char* p=rows[j%maxRows]; *p; ++p) {
            canvas.setTextColor(*p=='#' ? pink : white);
            canvas.write(uint8_t(*p));
        }
    }
}

void drawCrown(int16_t x, int16_t y) {   // Mitte oben, 84 x 52 Pixel
    canvas.fillRect(x-30,y+38,60,12,gold);
    canvas.fillTriangle(x-30,y+40,x-38,y+10,x-4,y+40,gold);
    canvas.fillTriangle(x-20,y+40,x,y+4,x+20,y+40,gold);
    canvas.fillTriangle(x+30,y+40,x+38,y+10,x+4,y+40,gold);
    canvas.fillCircle(x-38,y+9,4,gold);
    canvas.fillCircle(x,y+4,4,gold);
    canvas.fillCircle(x+38,y+9,4,gold);
    canvas.fillCircle(x-4,y+30,4,pink);
    canvas.fillCircle(x+4,y+30,4,pink);
    canvas.fillTriangle(x-8,y+32,x+8,y+32,x,y+42,pink);
}

// Umlaute liegen in der Adafruit-Schrift nach Codepage 437, ü ist 81 hex.
// Ein großes Ö mit klaren Punkten fehlt dort, daher zwei kleine Rechtecke.
void drawWelcome() {
    drawCrown(W/2,6);
    centered(66,5,pink,"LONI");
    centered(114,3,rose,"KRONCHEN 3000");
    canvas.fillRect(83,107,4,4,rose);    // Die Punkte auf dem Ö
    canvas.fillRect(91,107,4,4,rose);
    canvas.drawFastHLine(40,144,W-80,pink);
    if (computer.note) centered(154,2,gold,computer.note);
    else centered(154,2,white,"LIOIILIII  Herz");
    textAt(16,184,2,sky,"IIL"); textAt(58,184,2,white,"Beispiel");
    textAt(188,184,2,sky,"III"); textAt(230,184,2,white,"Start");
    textAt(16,210,2,sky,"IIN"); textAt(58,210,2,white,"Zur\x81""ck");
    textAt(188,210,2,sky,"IIO"); textAt(230,210,2,white,"Leeren");
}

uint16_t wordColor(char first) {         // Gleiche Farben wie im Browser-Simulator
    return first=='L' ? gold : first=='O' ? coral : first=='N' ? mint : sky;
}
void drawEditor() {
    char text[27];
    if (computer.selected>=0 && computer.selected<int(loni::exampleCount)) {
        snprintf(text,sizeof(text),"%02d %.22s",computer.selected+1,
                 loni::examples[computer.selected].name);
    } else snprintf(text,sizeof(text),"LONI | %u Worte",unsigned(computer.size/3));
    header(text,pink);
    // Sechs Worte pro Zeile, neun Zeilen. Die Eingabeposition bleibt sichtbar.
    constexpr size_t perRow=6, visible=perRow*9;
    const size_t count=computer.size/3;
    const size_t start=count>=visible ? (count-visible+perRow)/perRow*perRow : 0;
    canvas.setTextSize(2);
    for (size_t j=start; j<=count; ++j) {
        canvas.setCursor(int16_t(16+((j-start)%perRow)*49),int16_t(26+((j-start)/perRow)*19));
        if (j==count) {
            canvas.setTextColor(white);
            canvas.print(computer.partial); canvas.print('_');
        } else {
            canvas.setTextColor(wordColor(computer.source[3*j]));
            for (size_t k=0;k<3;++k) canvas.write(uint8_t(computer.source[3*j+k]));
        }
    }
    textAt(4,204,2,computer.note?gold:rose,computer.note ? computer.note : "IIN weg     IIO leeren");
    textAt(4,223,2,rose,"IIL weiter  III Start");
}

void report() {                          // Optionaler serieller Monitor
    using loni::State;
    const auto& vm=computer.vm;
    if (!Serial || vm.busy()) return;
    if (vm.state==State::Done) Serial.println(vm.text);
    else if (vm.error) { Serial.print("Fehler: "); Serial.println(vm.error); }
    else { Serial.print("> "); Serial.print(computer.source); Serial.println(computer.partial); }
}

void drawScreen() {
    using loni::State;
    const auto& vm=computer.vm;
    report();
    if (!canvas.getBuffer()) return;
    canvas.fillScreen(night);
    if (vm.busy() || vm.state==State::Done) {
        // Bei langen Texten ersetzt showText() die Kopfzeile.
        size_t lines=0;
        unsigned col=0;
        for (const char* p=vm.text; *p; ++p) {
            if (*p=='\n' && !p[1]) break;
            if (*p=='\n') { ++lines; col=0; }
            else if (++col>26) { ++lines; col=1; }
        }
        if (lines<13) header(vm.busy()?"LONI | IIO stoppt":"LONI | Ausgabe",pink);
        showText(vm.text);
    } else if (vm.error) {
        char text[27];
        snprintf(text,sizeof(text),"Fehler in Wort %u",unsigned(vm.pc+1));
        header(text,coral);
        centered(84,3,white,vm.error);
        textAt(16,184,2,sky,"IIN"); textAt(58,184,2,white,"Wort entfernen");
        textAt(16,210,2,sky,"IIO"); textAt(58,210,2,white,"Leeren");
    } else if (!computer.size && !computer.typed) drawWelcome();
    else drawEditor();
    sendY=0;
}

// Das Bild geht streifenweise ans Display, damit die Tasten zwischendurch drankommen.
void sendStripe() {
    if (sendY>=H) return;
    screen.drawRGBBitmap(0,sendY,canvas.getBuffer()+int32_t(sendY)*W,W,stripe);
    sendY+=stripe;
    if (sendY>=H && !lit) { digitalWrite(blPin,HIGH); lit=true; } // erst Bild, dann Licht
}

void setup() {
    Serial.begin(115200); // Kein Warten auf USB. Betrieb am USB-Netzteil möglich.
    pinMode(LED_BUILTIN,OUTPUT);
    pinMode(heartPin,OUTPUT);
    pinMode(outputPin,OUTPUT);
    pinMode(blPin,OUTPUT);
    digitalWrite(blPin,LOW);
    board.off();
    for (uint8_t k:keys) pinMode(k,INPUT_PULLUP);
    pinMode(inputPin,INPUT_PULLUP);
    previousEdge=micros()-25000u;
    attachInterrupt(digitalPinToInterrupt(inputPin),captureEdge,FALLING);
    SPI.setSCK(clkPin);
    SPI.setTX(dinPin);
    screen.init(240,320);
    screen.setSPISpeed(40000000);        // Bei langen Kabeln und Bildfehlern: 20000000
    screen.setRotation(rotation);
    canvas.setTextWrap(false);
    drawScreen(); dirty=false; drawnAt=millis();
}

void loop() {
    const uint32_t now=millis();
    for (uint8_t j=0;j<4;++j) {
        if (buttons[j].press(digitalRead(keys[j])==LOW,now)) {
            computer.key("LONI"[j],board);
            dirty=true;
        }
    }
    // Optionaler USB-Seriell-Test auch ohne Tasten. Nur Buchstaben kommen in den Editor.
    if (!computer.vm.busy() && Serial.available()>0) {
        const char ch=char(Serial.read());
        if (loni::normalized(ch)) { computer.key(ch,board); dirty=true; }
    }
    const auto before=computer.vm.state;
    const uint32_t since=computer.vm.since;
    computer.poll(now,board);
    if (before!=computer.vm.state || since!=computer.vm.since) dirty=true;
    if (dirty && sendY>=H && uint32_t(now-drawnAt)>=35u) {
        drawScreen(); drawnAt=now; dirty=false;
    }
    sendStripe();
    delay(1);
}
