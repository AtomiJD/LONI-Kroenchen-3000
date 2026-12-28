#pragma once
// Das Gerät ohne Hardware: Editor, Menü, Programme speichern, Befehle über USB, alle Bildschirme.
// Läuft unverändert auf dem Pico und in Tests/geraet.cpp am PC.
#include "loni2.h"
#include "speicher.h"
#include "spiele.h"

namespace loni2 {
// Farben im Format RGB565. 0 bis 15 wie im Simulator, danach die Farben der Oberfläche.
constexpr uint16_t rgb(int r, int g, int b) { return uint16_t((r&0xf8)<<8|(g&0xfc)<<3|b>>3); }
constexpr uint16_t palette[]={
    rgb(0,0,0),rgb(255,255,255),rgb(255,87,156),rgb(255,204,51),rgb(240,62,62),rgb(137,213,182),rgb(148,200,251),rgb(138,138,148),
    rgb(39,64,124),rgb(47,174,78),rgb(255,145,111),rgb(160,110,224),rgb(141,90,53),rgb(201,201,210),rgb(255,242,122),rgb(32,8,26),
    0x2043,0xfab3,0xfdfa,0xfe66,0xffff,0xfc0c,0x8f16,0x965f};
enum Ui : uint8_t { Night=16, Pink, Rose, Gold, White, Coral, Mint, Sky };

struct Geraet {
    enum class Mode : uint8_t { Edit, Menu, Examples, Load, Delete, SureDelete, Name, SureSave, Cursor };
    static constexpr int MaxChars=3*MaxWords, NameLength=12;
    using Say=void(*)(const char*);

    uint8_t* px;
    Machine vm;
    Pen pen;
    Io& io;
    Speicher& store;
    Say say;                             // Antworten über USB
    Mode mode=Mode::Edit;
    char source[MaxChars+4]{}, partial[4]{};
    int size=0, typed=0, cur=0;          // cur zählt Wörter
    char title[Speicher::NameSize]{};
    const char* note=nullptr;
    bool dirty=true;                     // Oberfläche neu zeichnen
    bool isHeld[4]{}, isTapped[4]{};

    Geraet(uint8_t* buffer, Io& hardware, Speicher& files, Say out)
        : px(buffer), vm(buffer), pen(buffer), io(hardware), store(files), say(out) {}

    uint32_t sendMicros=0, rate=0;       // längste Übertragung zum Display seit :info, Bilder in der letzten Sekunde
    void sent(uint32_t micros) { if (micros>sendMicros) sendMicros=micros; }
    bool finished() const { return vm.state==State::Done; }
    int words() const { return size/3; }

    // ---- Tasten. down und up kommen entprellt.
    void key(int k, bool down, uint32_t ms) {
        if (down) {
            if (k<2 && !isHeld[1-k]) { oldValid=false; remember(); }
            if (!isHeld[k]) isTapped[k]=true;
            isHeld[k]=true; heldSince[k]=ms; repeated[k]=ms;
            if (isHeld[0] && isHeld[1] && !chord) { chord=true; chordSince=ms; }
            press("LONI"[k],ms);
        } else {
            isHeld[k]=false;
            if (k<2) chord=chordDone=false;
        }
    }
    bool tapped(int k) { const bool t=isTapped[k]; isTapped[k]=false; return t; }

    // Regelmäßig aufrufen, möglichst jede Millisekunde
    void poll(uint32_t micros, uint32_t ms) {
        if (chord && !chordDone && ms-chordSince>=1000) { chordDone=true; bothHeld(); }
        if (!vm.busy() && !chord && (mode==Mode::Cursor || mode==Mode::Name || listMode()))
            for (int k=0; k<2; ++k)              // L und O wiederholen sich beim Halten
                if (isHeld[k] && ms-heldSince[k]>=450 && ms-repeated[k]>=(mode==Mode::Cursor?45u:110u)) { repeated[k]=ms; press("LONI"[k],ms); }
        now=micros;
        if (!vm.busy()) return;
        const uint32_t before=vm.halts;
        vm.poll(micros,io);
        if (vm.halts==before && vm.busy()) return;
        if (vm.state==State::Paused) { if (vm.graphics) picture=true; else dirty=true; keepFieldInPause(); }
        if (vm.state==State::Frame) {
            picture=true; ++frames;
            if (micros-second>=1000000) { rate=micros-second<1100000?frames:0; frames=0; second=micros; }
        }
        if (!vm.busy()) ended();
    }
    // true: Der Bildspeicher hat neuen Inhalt für das Display
    bool render() {
        bool changed=picture; picture=false;
        if (dirty) { dirty=false; if (screen()) changed=true; }
        return changed;
    }

    // ---- USB. Zeilen mit : sind Befehle, einzelne Buchstaben L O N I wirken wie Tasten.
    void receive(char c, uint32_t ms) {
        if (lineLength<0) {
            if (c==':') { lineLength=0; return; }
            const int k=digit(c);
            if (k>=0) { isTapped[k]=true; press("LONI"[k],ms); }
            return;
        }
        if (c=='\r') return;
        if (c!='\n') { if (lineLength<int(sizeof line)-1) line[lineLength++]=c; else lineTooLong=true; return; }
        line[lineLength]=0; lineLength=-1;
        if (lineTooLong) { lineTooLong=false; say("fehler zu lang\n"); return; }
        command();
    }

private:
    bool chord=false, chordDone=false, oldValid=false, picture=false, fresh=false, noted=false;
    uint32_t frames=0, second=0, refilled=0; int allowed=5;
    uint32_t heldSince[4]{}, repeated[4]{}, chordSince=0, now=0;
    int stopped=0, example=-1, lineLength=-1, choice=0, count=0;
    bool lineTooLong=false;
    char line[MaxChars+64];
    char names[Speicher::MaxNames][Speicher::NameSize];
    char typing[NameLength+1]{}; int typingLength=0, wheel=0;
    char runName[Speicher::NameSize]{};
    int32_t kept[Keep]{};
    uint32_t savedHash=0;
    struct { char source[MaxChars+1], partial[4], title[Speicher::NameSize]; int size, typed, cur, example; bool fresh; } old{};

    bool listMode() const { return mode==Mode::Menu||mode==Mode::Examples||mode==Mode::Load||mode==Mode::Delete; }

    // L oder O kann der Anfang von L + O sein. Dann gelten die beiden Tastendrücke nicht.
    void remember() {
        if (vm.busy() || mode!=Mode::Edit) return;
        memcpy(old.source,source,size_t(size)); memcpy(old.partial,partial,4); memcpy(old.title,title,sizeof title);
        oldValid=true; old.size=size; old.typed=typed; old.cur=cur; old.example=example; old.fresh=fresh;
    }
    void bothHeld() {
        if (vm.busy()) { stop(); return; }
        if (mode==Mode::Edit) {
            if (oldValid) {
                memcpy(source,old.source,size_t(old.size)); size=old.size; source[size]=0;
                memcpy(title,old.title,sizeof title); cur=old.cur; example=old.example; fresh=old.fresh;
            }
            typed=0; partial[0]=0; note=nullptr; choice=0;
            mode=Mode::Menu;
        } else mode=Mode::Edit;
        vm.state=State::Idle; dirty=true;
    }

    void setTitle(const char* t) { snprintf(title,sizeof title,"%s",t); }
    void setSource(const char* code, int n, const char* name) {   // ohne III am Ende
        if (n>=3 && decode(code+n-3)==Run) n-=3;
        for (int j=0; j<n; ++j) source[j]="LONI"[digit(code[j])];
        size=n; source[n]=0; cur=n/3; typed=0; partial[0]=0; fresh=false; example=-1; note=nullptr;
        setTitle(name); vm.reset(); mode=Mode::Edit; dirty=true;
    }
    void clear() { size=typed=cur=0; source[0]=partial[0]=title[0]=0; example=-1; fresh=false; note=nullptr; vm.reset(); }
    static uint32_t hash(const char* s, int n) { uint32_t h=2166136261u; while (n--) h=(h^uint8_t(*s++))*16777619u; return h; }

    void run() {
        note=nullptr; fresh=false;
        if (example<0 && size) {                 // eigene Programme vor jedem Start sichern
            const uint32_t h=hash(source,size);
            if (h!=savedHash && store.write("letztes",source,size)) savedHash=h;
        }
        io.led(false); io.output(false); io.takeEdges();
        memset(isTapped,0,sizeof isTapped); memset(vm.field,0,sizeof vm.field);
        snprintf(runName,sizeof runName,"%s",title[0]?title:"aktuell");
        char path[32]; snprintf(path,sizeof path,"f/%s",runName);
        if (store.read(path,vm.field+FieldSize-Keep,sizeof kept)!=int(sizeof kept)) memset(vm.field+FieldSize-Keep,0,sizeof kept);
        memcpy(kept,vm.field+FieldSize-Keep,sizeof kept);
        stopped=0; mode=Mode::Edit; dirty=true;
        memcpy(source+size,"III",4);
        const bool good=vm.start(source,size+3,now);
        source[size]=0;
        if (!good) ended();
    }
    // In Pausen höchstens fünfmal kurz hintereinander und danach alle 30 s, das schont den Flash.
    void keepFieldInPause() {
        while (allowed<5 && now-refilled>=30000000u) { ++allowed; refilled+=30000000u; }
        if (allowed==5) refilled=now;
        if (allowed && memcmp(kept,vm.field+FieldSize-Keep,sizeof kept)) { --allowed; keepField(); }
    }
    void keepField() {
        if (!memcmp(kept,vm.field+FieldSize-Keep,sizeof kept)) return;
        char path[32]; snprintf(path,sizeof path,"f/%s",runName);
        if (store.write(path,vm.field+FieldSize-Keep,sizeof kept)) memcpy(kept,vm.field+FieldSize-Keep,sizeof kept);
    }
    void ended() {
        keepField();
        if (vm.state==State::Failed) {
            io.led(false); io.output(false);
            if (vm.errorWord>=0) cur=vm.errorWord+1<words()?vm.errorWord+1:words();
            char b[80]; snprintf(b,sizeof b,"Fehler in Wort %d: %s\n",vm.errorWord+1,vm.error); say(b);
        } else if (vm.graphics) picture=true;
        else { say(vm.text); say("\n"); }
        if (!vm.graphics || vm.state==State::Failed) dirty=true;
    }
    void stop() {
        keepField(); io.led(false); io.output(false);
        vm.reset(); note="Gestoppt"; typed=0; partial[0]=0; dirty=true;
    }

    void press(char c, uint32_t) {
        if (vm.busy()) {                         // IIO stoppt, außer das Programm nutzt die Tasten selbst
            if (vm.usesKeys) return;
            if (c=='O' && stopped==2) { stop(); return; }
            stopped=c=='I'?(stopped<2?stopped+1:2):0;
            return;
        }
        dirty=true;
        switch (mode) {
            case Mode::Edit: edit(c); break;
            case Mode::Cursor:
                if (c=='L' && cur) --cur;
                if (c=='O' && cur<words()) ++cur;
                if (c=='N') removeWord();
                if (c=='I') mode=Mode::Edit;
                break;
            case Mode::Name: name(c); break;
            case Mode::SureSave: if (c=='I') save(); else if (c=='N') mode=Mode::Name; break;
            case Mode::SureDelete:
                if (c=='I') {
                    note=store.removeProgram(names[choice])?"Gelöscht":"Fehler beim Löschen"; mode=Mode::Edit;
                } else if (c=='N') mode=Mode::Delete;
                break;
            default: choose(c);
        }
    }
    void removeWord() {
        if (!cur) return;
        memmove(source+3*cur-3,source+3*cur,size_t(size-3*cur+1)); size-=3; --cur; example=-1;
    }
    void edit(char c) {
        // Nach einem Lauf ersetzt das erste neue Wort das alte Programm. III, IIN und IIO wirken noch darauf.
        if (vm.state==State::Done) fresh=true;
        vm.reset(); note=nullptr;
        partial[typed++]=c; partial[typed]=0;
        if (typed<3) return;
        const int cmd=decode(partial);
        const bool replace=fresh;
        char w[3]; memcpy(w,partial,3);
        typed=0; partial[0]=0; fresh=false;
        if (cmd==Run) run();
        else if (cmd==Clear) { io.led(false); io.output(false); clear(); }
        else if (cmd==Undo) removeWord();
        else if (cmd==Demo) {
            if (replace) { const int last=example; clear(); example=last; }   // nach einem Lauf weiter zum nächsten
            nextExample();
        } else {
            if (replace) clear();
            if (size>=3*(MaxWords-1)) { note="Programm voll"; return; }
            memmove(source+3*cur+3,source+3*cur,size_t(size-3*cur+1));
            memcpy(source+3*cur,w,3); size+=3; ++cur; example=-1;
        }
    }
    void loadExample(int n) { setSource(beispiele[n].code,int(strlen(beispiele[n].code)),beispiele[n].name); example=n; }
    void nextExample() {
        int next=0;
        if (example>=0) next=(example+1)%beispielZahl;
        else if (size) {
            const int n=size==3?decode(source):-1;
            if (n<1 || n>beispielZahl) { note="IIO zum Leeren"; return; }
            next=n-1;
        }
        loadExample(next);
    }

    // ---- Menü und Listen
    static constexpr const char* menu[]={"Speichern","Laden","Beispiele","Bearbeiten","Letzter Start","Löschen"};
    int listCount() const { return mode==Mode::Menu?int(sizeof menu/sizeof *menu):mode==Mode::Examples?beispielZahl:count; }
    void choose(char c) {
        const int n=listCount();
        if (c=='L' && n) choice=(choice+n-1)%n;
        if (c=='O' && n) choice=(choice+1)%n;
        if (c=='N') { if (mode==Mode::Menu) mode=Mode::Edit; else { mode=Mode::Menu; choice=0; } }
        if (c!='I' || !n) return;
        if (mode==Mode::Examples) { loadExample(choice); return; }
        if (mode==Mode::Load) { load(names[choice]); return; }
        if (mode==Mode::Delete) { mode=Mode::SureDelete; return; }
        const int item=choice; choice=0;
        switch (item) {
            case 0:
                if (!size) { note="Kein Programm da"; mode=Mode::Edit; break; }
                typingLength=0;                  // aus dem Titel nur die erlaubten Buchstaben
                for (const char* p=title; *p && typingLength<NameLength; ++p) if (letter(*p)) typing[typingLength++]=*p;
                typing[typingLength]=0; wheel=typingLength?52:0; mode=Mode::Name; break;
            case 1: case 5: count=store.list(names); mode=item==1?Mode::Load:Mode::Delete; break;
            case 2: mode=Mode::Examples; break;
            case 3: mode=Mode::Cursor; break;
            case 4: {
                const int got=store.read("letztes",line,MaxChars);
                if (got>0 && valid(line,got)) setSource(line,got,""); else { note="Noch nichts da"; mode=Mode::Edit; }
                break;
            }
        }
    }
    static bool letter(char c) { return (c>='a'&&c<='z')||(c>='A'&&c<='Z'); }
    static bool goodName(const char* s) {
        int n=0; for (; *s; ++s,++n) if (!letter(*s)) return false;
        return n>0 && n<=NameLength;
    }
    static bool valid(const char* s, int n) {
        if (n<3 || n%3 || n>MaxChars) return false;
        for (int j=0; j<n; ++j) if (digit(s[j])<0) return false;
        for (int j=0; j+3<n; j+=3) if (decode(s+j)>=Demo) return false;
        return decode(s+n-3)<Demo ? n<MaxChars : decode(s+n-3)==Run;
    }
    bool load(const char* n) {
        char path[32]; snprintf(path,sizeof path,"p/%s",n);
        const int got=store.read(path,line,MaxChars);
        if (got<0 || !valid(line,got)) { note="Nicht lesbar"; mode=Mode::Edit; return false; }
        char copy[Speicher::NameSize]; snprintf(copy,sizeof copy,"%s",n);
        setSource(line,got,copy); return true;
    }
    static char wheelLetter(int w) { return char(w<26?'a'+w:'A'+w-26); }
    void name(char c) {                          // Rad: a bis z, A bis Z, fertig
        if (c=='L') wheel=(wheel+52)%53;
        if (c=='O') wheel=(wheel+1)%53;
        if (c=='N') { if (typingLength) typing[--typingLength]=0; else mode=Mode::Edit; }
        if (c!='I') return;
        if (wheel<52) {
            if (typingLength<NameLength) { typing[typingLength++]=wheelLetter(wheel); typing[typingLength]=0; }
            if (typingLength==NameLength) wheel=52;
        } else if (typingLength) {
            char path[32]; snprintf(path,sizeof path,"p/%s",typing);
            if (store.exists(path)) mode=Mode::SureSave; else save();
        }
    }
    void save() {
        char path[32]; snprintf(path,sizeof path,"p/%s",typing);
        memcpy(line,source,size_t(size)); memcpy(line+size,"III",3);
        const bool good=store.write(path,line,size+3);
        note=good?"Gespeichert":"Speichern ging nicht";
        if (good) { setTitle(typing); example=-1; }
        mode=Mode::Edit;
    }

    // ---- Befehle über USB, die Zeile steht ohne : in line
    void command() {
        char* rest=strchr(line,' ');
        if (rest) *rest++=0; else rest=line+strlen(line);
        const auto is=[&](const char* s){ return !strcmp(line,s); };
        char path[32], b[160];
        const bool put=is("put"), force=is("put!");
        if (is("list")) {
            const int n=store.list(names);
            for (int j=0; j<n; ++j) { say(names[j]); say("\n"); }
            say("ok\n");
        } else if (is("stop")) { if (vm.busy()) stop(); say("ok\n"); }
        else if (is("info")) {
            snprintf(b,sizeof b,"LONI 2, %s, Speicher %s, %d Woerter, %lu Schritte pro Bild, %lu Bilder/s, Display %lu us\nok\n",vm.busy()?"laeuft":"bereit",
                     store.ready?"da":"fehlt",words(),static_cast<unsigned long>(vm.frameSteps),static_cast<unsigned long>(rate),static_cast<unsigned long>(sendMicros));
            sendMicros=0;
            say(b);
        } else if (is("shot")) shot();
        else if (vm.busy()) say("fehler Programm laeuft, erst :stop\n");
        else if (is("menu")) { mode=Mode::Menu; choice=0; dirty=true; say("ok\n"); }
        else if (put || force) {
            char* code=strchr(rest,' ');
            if (code) *code++=0;
            const int n=code?int(strlen(code)):0;
            snprintf(path,sizeof path,"p/%.20s",rest);
            if (!goodName(rest)) say("fehler Name: 1 bis 12 Buchstaben\n");
            else if (!valid(code?code:"",n)) say("fehler Programm ungueltig\n");
            else if (put && store.exists(path)) say("fehler gibt es schon, :put! ueberschreibt\n");
            else if (!store.write(path,code,n)) say("fehler Speichern\n");
            else { snprintf(b,sizeof b,"ok %d Woerter\n",n/3); say(b); }
        } else if (is("get")) {
            if (*rest) {
                snprintf(path,sizeof path,"p/%.20s",rest);
                const int n=store.read(path,line,MaxChars);
                if (n<0) { say("fehler gibt es nicht\n"); return; }
                line[n]=0; say(line);
            } else { say(source); say("III"); }
            say("\nok\n");
        } else if (is("load") || is("run")) {
            const bool go=is("run");             // load() benutzt line für den Code
            if (*rest) {
                char n[Speicher::NameSize]; snprintf(n,sizeof n,"%.20s",rest);
                if (!load(n)) { dirty=true; say("fehler gibt es nicht\n"); return; }
            }
            say("ok\n");
            if (go) { typed=0; partial[0]=0; run(); }
        } else if (is("del")) {
            snprintf(path,sizeof path,"p/%.20s",rest);
            say(goodName(rest)&&store.removeProgram(rest)?"ok\n":"fehler gibt es nicht\n");
        } else say("fehler Befehle: list put put! get load run stop del menu info shot\n");
    }
    // Bildschirmfoto: je Zeile Paare aus Farbnummer und Länge, beides hexadezimal
    void shot() {
        say("bild 320 240\n");
        for (int y=0; y<H; ++y) {
            char b[16];
            for (int x=0; x<W;) {
                int n=1; const uint8_t c=px[y*W+x];
                while (x+n<W && n<255 && px[y*W+x+n]==c) ++n;
                snprintf(b,sizeof b,"%02x%02x",c,n); say(b); x+=n;
            }
            say("\n");
        }
        say("ok\n");
    }

    // ---- Bildschirme
    // UTF-8 nach Codepage 437, damit Umlaute in der Schrift gefunden werden
    void text(int x, int y, int zoom, uint8_t color, const char* s) {
        pen.zoom=zoom; pen.color=color; pen.at(x,y);
        for (; *s; ++s) {
            uint8_t c=uint8_t(*s);
            if (c==0xc3 && s[1]) switch (uint8_t(*++s)) {
                case 0xa4: c=0x84; break; case 0xb6: c=0x94; break; case 0xbc: c=0x81; break;
                case 0x84: c=0x8e; break; case 0x96: c=0x99; break; case 0x9c: c=0x9a; break; case 0x9f: c=0xe1; break;
            }
            pen.put(c);
        }
    }
    static int glyphs(const char* s) { int n=0; for (; *s; ++s) if ((*s&0xc0)!=0x80) ++n; return n; }
    void centered(int y, int zoom, uint8_t color, const char* s) { text((W-glyphs(s)*6*zoom+zoom)/2,y,zoom,color,s); }
    void rect(int x, int y, int w, int h, uint8_t color) { pen.color=color; pen.rect(x,y,w,h); }
    void header(const char* s, uint8_t color) { text(4,0,2,color,s); rect(0,17,W,1,color); }
    void triangle(int x1, int y1, int x2, int y2, int x3, int y3, uint8_t color) {
        const auto side=[](int ax,int ay,int bx,int by,int x,int y){ return (bx-ax)*(y-ay)-(by-ay)*(x-ax); };
        pen.color=color;
        for (int y=0; y<60; ++y) for (int x=100; x<220; ++x) {
            const int a=side(x1,y1,x2,y2,x,y), b=side(x2,y2,x3,y3,x,y), c=side(x3,y3,x1,y1,x,y);
            if ((a>=0&&b>=0&&c>=0)||(a<=0&&b<=0&&c<=0)) pen.rect(x,y,1,1);
        }
    }
    void circle(int cx, int cy, int r, uint8_t color) {
        pen.color=color;
        for (int y=-r; y<=r; ++y) for (int x=-r; x<=r; ++x) if (x*x+y*y<=r*r+r) pen.rect(cx+x,cy+y,1,1);
    }
    void crown(int x, int y) {
        rect(x-30,y+38,60,12,Gold);
        triangle(x-30,y+40,x-38,y+10,x-4,y+40,Gold);
        triangle(x-20,y+40,x,y+4,x+20,y+40,Gold);
        triangle(x+30,y+40,x+38,y+10,x+4,y+40,Gold);
        circle(x-38,y+9,4,Gold); circle(x,y+4,4,Gold); circle(x+38,y+9,4,Gold);
        circle(x-4,y+30,4,Pink); circle(x+4,y+30,4,Pink);
        triangle(x-8,y+32,x+8,y+32,x,y+42,Pink);
    }
    void welcome() {
        crown(W/2,6);
        centered(66,5,Pink,"LONI");
        centered(114,3,Rose,"KRONCHEN 3000");
        rect(83,107,4,4,Rose); rect(91,107,4,4,Rose);   // Die Punkte auf dem Ö
        rect(40,144,W-80,1,Pink);
        centered(154,2,note?Gold:White,note?note:"L + O halten: Menü");
        text(16,184,2,Sky,"IIL"); text(58,184,2,White,"Beispiel");
        text(188,184,2,Sky,"III"); text(230,184,2,White,"Start");
        text(16,210,2,Sky,"IIN"); text(58,210,2,White,"Zurück");
        text(188,210,2,Sky,"IIO"); text(230,210,2,White,"Leeren");
    }
    static uint8_t wordColor(char c) { return c=='L'?Gold:c=='O'?Coral:c=='N'?Mint:Sky; }
    void editor() {
        const bool moving=mode==Mode::Cursor;
        char b[40];
        if (example>=0) snprintf(b,sizeof b,"%02d %s",example+1,title);
        else snprintf(b,sizeof b,"%.12s | %d Worte",title[0]?title:"LONI",words());
        header(b,Pink);
        // Sechs Wörter pro Zeile, neun Zeilen. Der Cursor bleibt sichtbar. An seiner Stelle steht die Eingabe.
        constexpr int perRow=6, rows=9;
        const int cells=words()+1, line=cur/perRow, lines=(cells+perRow-1)/perRow;
        int first=line-rows/2;
        if (first>lines-rows) first=lines-rows;
        if (first<0) first=0;
        for (int j=first*perRow; j<cells && j<(first+rows)*perRow; ++j) {
            const int x=16+j%perRow*49, y=26+(j/perRow-first)*19;
            if (j==cur) { char p[5]; snprintf(p,sizeof p,"%s_",partial); text(x,y,2,White,p); if (moving) rect(x,y+17,34,2,White); continue; }
            const char* w=source+3*(j<cur?j:j-1);
            const char s[4]={w[0],w[1],w[2],0};
            text(x,y,2,wordColor(w[0]),s);
        }
        if (moving) { text(4,204,2,Rose,"L links     O rechts"); text(4,223,2,Rose,"N löschen   I fertig"); }
        else { text(4,204,2,note?Gold:Rose,note?note:"IIN weg     IIO leeren"); text(4,223,2,Rose,"IIL weiter  III Start"); }
    }
    void list() {
        header(mode==Mode::Menu?"Menü":mode==Mode::Examples?"Beispiele":mode==Mode::Load?"Laden":"Löschen",Pink);
        const int n=listCount(); constexpr int rows=9;
        int first=choice-rows/2;
        if (first>n-rows) first=n-rows;
        if (first<0) first=0;
        if (!n) centered(100,2,White,"Noch nichts gespeichert");
        for (int j=first; j<n && j<first+rows; ++j) {
            const int y=26+(j-first)*20; char b[40];
            if (mode==Mode::Examples) snprintf(b,sizeof b,"%02d %s",j+1,beispiele[j].name);
            else snprintf(b,sizeof b,"%s",mode==Mode::Menu?menu[j]:names[j]);
            if (j==choice) rect(8,y-2,W-16,19,Pink);
            text(16,y,2,j==choice?Night:White,b);
        }
        text(4,223,2,Rose,"L O blättern  I ok  N weg");
    }
    void naming() {
        header("Name",Pink);
        char b[32];
        snprintf(b,sizeof b,"%s_",typing); centered(50,3,White,b);
        for (int k=-3; k<=3; ++k) {
            const int w=(wheel+k+53)%53; const char s[2]={w<52?wheelLetter(w):'*',0};
            if (!k && w==52) centered(110,3,Gold,"fertig");
            else if (k && wheel==52 && (k==1||k==-1)) continue;      // Platz für das Wort
            else text(W/2+k*40-(k?6:12),k?116:108,k?2:4,k?Sky:Gold,s);
        }
        text(4,204,2,Rose,"L O Buchstabe wählen"); text(4,223,2,Rose,"I nehmen    N zurück");
    }
    void sure(const char* question, const char* what) {
        header(question,Coral); centered(80,3,White,what);
        text(16,184,2,Sky,"I"); text(40,184,2,White,"ja");
        text(16,210,2,Sky,"N"); text(40,210,2,White,"nein");
    }
    // Größte Schrift, bei der die Ausgabe ohne Umbruch passt. Sonst Größe 2 mit Umbruch und den letzten 13 Zeilen.
    void output() {
        constexpr int maxRows=13, maxColumns=26, top=20;
        int lines=1, col=0, widest=0;
        for (const char* p=vm.text; *p; ++p) {
            if (*p=='\n') { if (!p[1]) break; ++lines; col=0; } else if (++col>widest) widest=col;
        }
        int zoom=2;
        for (int s=4; s>2; --s) if (widest*6*s<=W && lines*8*s-s<=H-top) { zoom=s; break; }
        static char rows[maxRows][maxColumns+1];
        memset(rows,0,sizeof rows);
        int r=0; col=0;
        for (const char* p=vm.text; *p; ++p) {
            if (*p=='\n' && !p[1]) break;
            if (*p=='\n' || col==maxColumns) { ++r; col=0; rows[r%maxRows][0]=0; if (*p=='\n') continue; }
            rows[r%maxRows][col++]=*p; rows[r%maxRows][col]=0;
        }
        const int start=r>=maxRows?r-maxRows+1:0;
        header(start?"LONI | Ende des Texts":vm.busy()?"LONI | IIO stoppt":"LONI | Ausgabe",Pink);
        const int left=zoom>2?(W-widest*6*zoom+zoom)/2:4;
        pen.zoom=zoom;
        for (int j=start; j<=r; ++j) {
            pen.at(left,top+(j-start)*8*zoom);
            for (const char* p=rows[j%maxRows]; *p; ++p) { pen.color=*p=='#'?Pink:White; pen.put(uint8_t(*p)); }
        }
    }
    bool screen() {
        if ((vm.busy() || finished()) && vm.graphics) return false;    // Das Bild gehört dem Programm
        memset(px,Night,W*H);
        if (vm.busy() || (finished() && mode==Mode::Edit)) output();
        else if (vm.state==State::Failed && mode==Mode::Edit) {
            char b[40]; snprintf(b,sizeof b,"Fehler in Wort %d",vm.errorWord+1);
            header(vm.errorWord<0?"Fehler":b,Coral);
            centered(84,glyphs(vm.error)>17?2:3,White,vm.error);
            text(16,184,2,Sky,"IIN"); text(58,184,2,White,"Wort entfernen");
            text(16,210,2,Sky,"IIO"); text(58,210,2,White,"Leeren");
        } else switch (mode) {
            case Mode::Name: naming(); break;
            case Mode::SureSave: sure("Überschreiben?",typing); break;
            case Mode::SureDelete: sure("Wirklich löschen?",names[choice]); break;
            case Mode::Edit: if (!size && !typed) { welcome(); break; } [[fallthrough]];
            case Mode::Cursor: editor(); break;
            default: list();
        }
        return true;
    }
};
} // namespace loni2
