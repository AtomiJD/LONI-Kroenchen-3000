#pragma once
// LONI 2, der Sprachkern der Firmware. Verhält sich wie der Kern in LONI-Pico.html.
// Beide laufen gegen Tests/sprache.txt, Zufallsprogramme und Bildvergleiche (Tests/pruefen.sh).
// Feste Puffer, keine Rekursion, kein Heap.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "schrift.h"

namespace loni2 {
constexpr int MaxWords=2048, MaxStack=128, MaxDepth=32, MaxLoops=64, MaxCalls=16, MaxText=1024,
              FieldSize=512, Keep=16, W=320, H=240;
constexpr uint32_t MaxSteps=100000, FrameMicros=33333;

inline int digit(char c) {
    switch (c) { case 'L': case 'l': return 0; case 'O': case 'o': return 1;
                 case 'N': case 'n': return 2; case 'I': case 'i': return 3; }
    return -1;
}
inline int decode(const char* p) {
    const int a=digit(p[0]), b=a<0?-1:digit(p[1]), c=b<0?-1:digit(p[2]);
    return c<0 ? -1 : a*16+b*4+c;
}

// Zeichnet mit eigener Farbe, Größe und Textposition in den gemeinsamen Bildspeicher.
struct Pen {
    uint8_t* px;
    uint8_t color=1;
    int zoom=2;
    int64_t x=0, x0=0, y=0;
    explicit Pen(uint8_t* buffer) : px(buffer) {}
    void reset() { color=1; zoom=2; x=x0=y=0; }
    void at(int64_t nx, int64_t ny) { x=x0=nx; y=ny; }
    void rect(int64_t rx, int64_t ry, int64_t w, int64_t h) {
        const int64_t x1=rx<0?0:rx, y1=ry<0?0:ry, x2=rx+w>W?W:rx+w, y2=ry+h>H?H:ry+h;
        if (x2<=x1) return;
        for (int64_t r=y1; r<y2; ++r) memset(px+r*W+x1,color,size_t(x2-x1));
    }
    void bits(const uint8_t* rows, int64_t sx, int64_t sy) {
        for (int r=0; r<8; ++r) for (int k=0; k<8; ++k)
            if (rows[r]>>(7-k)&1) rect(sx+k*zoom,sy+r*zoom,zoom,zoom);
    }
    void put(uint8_t ch) {
        if (ch=='\n') { x=x0; y+=8*zoom; return; }
        for (int k=0; k<5; ++k) for (int r=0; r<8; ++r)
            if (schrift[ch*5+k]>>r&1) rect(x+k*zoom,y+r*zoom,zoom,zoom);
        x+=6*zoom;
    }
};

// Alles, was ein Programm von der Hardware braucht
struct Io {
    virtual void led(bool)=0;
    virtual void output(bool)=0;
    virtual bool pressed()=0;
    virtual int32_t takeEdges()=0;
    virtual bool held(int)=0;
    virtual bool tapped(int)=0;
    virtual uint32_t millis()=0;
    virtual uint32_t random()=0;
    virtual void note(int hz, int tenths)=0;
};

enum Op : uint8_t {
    Dup=16, Swap, Over, Drop, Add, Sub, Mul, Div, Number, Ascii, Newline, Oni, Repeat, End, If, Else,
    FirstLetter=32, Space=58, Bang, Demo, Clear, Undo, Run,
    Led=64+Dup, Input=64+Swap, Output=64+Over, Irq=64+Drop, Cls=64+Newline, Wait=64+Repeat,
    Upper=100, Load, Store, Literal, Equal, Less, Random, Rest, Loop, Exit, Define, Call, Return, Next, Again, Nop,
    Ext=128                              // zweite Ebene, Ext + Buchstabe 0 bis 25
};
enum class State : uint8_t { Idle, Running, Paused, Frame, Done, Failed };

struct Machine {
    State state=State::Idle;
    const char* error=nullptr;
    int errorWord=-1;                    // -1: Fehler ohne bestimmtes Wort
    char text[MaxText+1]{};
    int length=0;
    bool graphics=false, usesKeys=false;
    uint32_t frameSteps=0;               // Schritte des letzten Bildes, zum Messen
    uint32_t halts=0;                    // zählt Bilder und Pausen, auch wenn ein poll von Bild zu Bild kommt
    int32_t field[FieldSize]{};
    Pen pen;

    explicit Machine(uint8_t* buffer) : pen(buffer) {}
    bool busy() const { return state==State::Running || state==State::Paused || state==State::Frame; }
    void reset() {
        state=State::Idle; error=nullptr; errorWord=-1; text[0]=0; length=0;
        graphics=usesKeys=lastNumber=false; pen.reset();
        count=pc=sp=loops=calls=0; steps=frameSteps=0;
        memset(vars,0,sizeof vars); memset(shapeKnown,0,sizeof shapeKnown);
    }

    bool start(const char* code, int size, uint32_t micros) {
        reset();
        if (!compile(code,size)) return false;
        until=micros; state=State::Running;
        return true;
    }

    // Führt höchstens budget Schritte aus. Pausen und der Bildtakt warten, ohne zu blockieren.
    void poll(uint32_t micros, Io& io, int budget=2000) {
        if (state==State::Paused || state==State::Frame) {
            if (int32_t(micros-until)<0) return;
            state=State::Running;
        }
        while (budget-->0 && state==State::Running) step(micros,io);
    }

private:
    uint8_t op[MaxWords]; int16_t arg[MaxWords]; uint16_t to[MaxWords], word[MaxWords];
    int count=0, pc=0, sp=0, loops=0, calls=0;
    uint32_t steps=0, until=0;
    bool lastNumber=false;
    int32_t stack[MaxStack], remaining[MaxLoops], vars[16];
    struct { uint16_t back, loops; } frames[MaxCalls];
    uint8_t shape[16][8]; bool shapeKnown[16];
    uint8_t inlineData[MaxWords];        // Wörter als Zahlen, für die Muster

    bool fail(const char* why, int at) { error=why; errorWord=at; state=State::Failed; return false; }
    bool fail(const char* why) { return fail(why,pc<count?word[pc]:-1); }

    static int needs(int o) {
        if (o>=Ext) switch (o-Ext+'a') {
            case 'r': return 4; case 's': return 3; case 'g': case 'a': case 'n': return 2;
            case 't': case 'e': case 'f': case 'z': case 'h': return 1; default: return 0;
        }
        switch (o) {
            case Swap: case Over: case Add: case Sub: case Mul: case Div: case Equal: case Less: case Rest: return 2;
            case Dup: case Drop: case Number: case Ascii: case Repeat: case If: case Led: case Output: case Wait:
            case Store: case Random: case Exit: return 1;
        }
        return 0;
    }
    static bool known(int letter) { return letter>=0 && letter<26 && strchr("telfrgzbmshaunq",'a'+letter); }

    // Zerlegen, prüfen und alle Sprungziele auflösen, bevor etwas läuft
    bool compile(const char* code, int size) {
        if (size>MaxWords*3) return fail("Programm zu lang",-1);
        for (int j=0; j<size; ++j) if (digit(code[j])<0) return fail("Nur L O N I",-1);
        if (size%3) return fail("Gruppe unfertig",-1);
        const int n=size/3;
        for (int j=0; j<n; ++j) inlineData[j]=uint8_t(decode(code+3*j));
        const uint8_t* w=inlineData;
        int open[MaxDepth], depth=0, subs[26]; bool inSub=false;
        for (int& s:subs) s=-1;
        for (int i=0; i<n;) {
            const int p=count++, at=i; int o=w[i++];
            int a=0;
            if (o==Oni) {
                if (i>=n) return fail("Befehl unfertig",at);
                const int m=w[i++];
                if (m<16) { o=Load; a=m; }
                else if (m>=FirstLetter && m<Space) { o=Upper; a=m-FirstLetter; }
                else switch (m) {
                    case Dup: case Swap: case Over: case Drop: case Newline: case Repeat: o=m+64; break;
                    case Add: o=Equal; break;   case Sub: o=Less; break;
                    case Mul: o=Random; break;  case Div: o=Rest; break;
                    case End: o=Return; break;  case If: o=Loop; break;  case Else: o=Exit; break;
                    case Number:
                        if (i>=n) return fail("Befehl unfertig",at);
                        if (w[i]>15) return fail("Zahl 0..15 fehlt",at);
                        o=Store; a=w[i++]; break;
                    case Ascii:
                        o=Literal;
                        for (int k=0; k<3; ++k) {
                            if (i>=n) return fail("Befehl unfertig",at);
                            if (w[i]>9) return fail("Ziffer 0..9 fehlt",at);
                            a=a*10+w[i++];
                        }
                        break;
                    case Space: case Bang: case Oni: {
                        if (i>=n) return fail("Befehl unfertig",at);
                        a=w[i++]-FirstLetter;
                        if (a<0 || a>25) return fail("Buchstabe fehlt",at);
                        if (m==Space) o=Define; else if (m==Bang) o=Call;
                        else {
                            if (!known(a)) return fail("Befehl unbekannt",at);
                            o=Ext+a;
                            if (a=='m'-'a') {
                                a=i;
                                for (int k=0; k<17; ++k) {
                                    if (i>=n) return fail("Befehl unfertig",at);
                                    if (w[i++]>15) return fail("Zahl 0..15 fehlt",at);
                                }
                            }
                        }
                        break;
                    }
                    default: return fail("Nach ONI?",at);
                }
            }
            switch (o) {
                case Demo: case Clear: case Undo: return fail("Editorbefehl",at);
                case Run: if (i!=n) return fail("Code nach III",at); break;
                case Ext+'t'-'a': case Ext+'e'-'a': usesKeys=true; break;
                case Repeat: case If: case Loop:
                    if (depth==MaxDepth) return fail("Zu tief",at);
                    open[depth++]=p; break;
                case Define:
                    if (depth) return fail("Unterpr. im Block",at);
                    if (subs[a]>=0) return fail("Unterpr. doppelt",at);
                    subs[a]=p; inSub=true; open[depth++]=p; break;
                case Else:
                    if (!depth || op[open[depth-1]]!=If) return fail("OII ohne OIN",at);
                    to[open[depth-1]]=uint16_t(p); open[depth-1]=p; break;
                case End: {
                    if (!depth) return fail("OIO ohne Block",at);
                    const int first=open[--depth], f=op[first];
                    to[first]=uint16_t(p); to[p]=uint16_t(first);
                    o=f==Define?Return:f==Repeat?Next:f==Loop?Again:Nop;
                    if (f==Define) inSub=false;
                    break;
                }
                case Return: if (!inSub) return fail("Nur im Unterprogramm",at); break;
                case Exit: {
                    int k=depth-1;
                    while (k>=0 && op[open[k]]!=Repeat && op[open[k]]!=Loop) --k;
                    if (k<0) return fail("Keine Schleife",at);
                    to[p]=uint16_t(open[k]); break;
                }
            }
            op[p]=uint8_t(o); arg[p]=int16_t(a); word[p]=uint16_t(at);
        }
        if (depth) return fail("OIO fehlt",word[open[depth-1]]);
        if (!count || op[count-1]!=Run) return fail("III fehlt",n);
        for (int p=0; p<count; ++p) if (op[p]==Call) {
            if (subs[arg[p]]<0) return fail("Unterpr. fehlt",word[p]);
            to[p]=uint16_t(subs[arg[p]]);
        }
        return true;
    }

    void draw() { if (!graphics) { memset(pen.px,0,W*H); graphics=true; } }
    bool push(int64_t v) {
        if (v<INT32_MIN || v>INT32_MAX) return fail("Zahl zu gross");
        if (sp==MaxStack) return fail("Stapel voll");
        stack[sp++]=int32_t(v); return true;
    }
    bool emit(char c) {
        if (graphics) { pen.put(uint8_t(c)); return true; }
        if (length==MaxText) return fail("Ausgabe voll");
        text[length++]=c; text[length]=0; return true;
    }
    void put(char c) { emit(c); lastNumber=false; }
    bool range(int32_t v, int32_t hi, const char* why) { return v>=0 && v<=hi ? true : fail(why); }

    void step(uint32_t micros, Io& io) {
        const int o=op[pc];
        if (++steps>MaxSteps) { fail("Schrittlimit"); return; }
        if (sp<needs(o)) { fail("Zahl fehlt"); return; }
        if (o<Dup) push(o);
        else if (o>=FirstLetter && o<Space) put(char('a'+o-FirstLetter));
        else if (o>=Ext) { if (!extended(o-Ext+'a',micros,io)) return; }
        else switch (o) {
            case Upper: put(char('A'+arg[pc])); break;
            case Dup: push(stack[sp-1]); break;
            case Swap: { const int32_t t=stack[sp-1]; stack[sp-1]=stack[sp-2]; stack[sp-2]=t; break; }
            case Over: push(stack[sp-2]); break;
            case Drop: --sp; break;
            case Add: case Sub: case Mul: case Div: case Rest: case Equal: case Less: {
                const int64_t b=stack[--sp], a=stack[--sp];
                if ((o==Div || o==Rest) && !b) { fail("Division durch 0"); return; }
                push(o==Add?a+b:o==Sub?a-b:o==Mul?a*b:o==Div?a/b:o==Rest?a%b:o==Equal?a==b:a<b);
                break;
            }
            case Number: {
                char buf[16];
                snprintf(buf,sizeof buf,"%s%ld",lastNumber?" ":"",long(stack[sp-1]));
                for (const char* p=buf; *p; ++p) if (!emit(*p)) return;
                lastNumber=true; break;
            }
            case Ascii:
                if (stack[sp-1]<32 || stack[sp-1]>126) { fail("ASCII 32..126"); return; }
                put(char(stack[sp-1])); break;
            case Newline: put('\n'); break;
            case Space: put(' '); break;
            case Bang: put('!'); break;
            case Load: push(vars[arg[pc]]); break;
            case Store: vars[arg[pc]]=stack[--sp]; break;
            case Literal: push(arg[pc]); break;
            case Random: {
                const int32_t n=stack[--sp];
                if (n<1) { fail("Zufall ab 1"); return; }
                push(io.random()%uint32_t(n)); break;
            }
            case Repeat: {
                const int32_t n=stack[--sp];
                if (n<0) { fail("Negative Anzahl"); return; }
                if (!n) pc=to[pc];
                else { if (loops==MaxLoops) { fail("Zu viele Schleifen"); return; } remaining[loops++]=n; }
                break;
            }
            case Next: if (--remaining[loops-1]>0) pc=to[pc]; else --loops; break;
            case Again: case Else: case Define: pc=to[pc]; break;
            case If: if (!stack[--sp]) pc=to[pc]; break;
            case Loop: case Nop: break;
            case Exit: if (stack[--sp]) { const int first=to[pc]; if (op[first]==Repeat) --loops; pc=to[first]; } break;
            case Call:
                if (calls==MaxCalls) { fail("Zu viele Aufrufe"); return; }
                frames[calls].back=uint16_t(pc); frames[calls++].loops=uint16_t(loops); pc=to[pc]; break;
            case Return: --calls; loops=frames[calls].loops; pc=frames[calls].back; break;
            case Led: case Output: {
                const int32_t v=stack[sp-1];
                if (v!=0 && v!=1) { fail("Nur 0 oder 1"); return; }
                --sp; if (o==Led) io.led(v); else io.output(v); break;
            }
            case Input: push(io.pressed()); break;
            case Irq: push(io.takeEdges()); break;
            case Cls: length=0; text[0]=0; lastNumber=false; graphics=false; pen.reset(); break;
            case Wait: {
                const int32_t t=stack[--sp];
                if (!range(t,600,"Zeit 0..600")) return;
                if (t) { steps=0; until=micros+uint32_t(t)*100000u; state=State::Paused; ++halts; }
                break;
            }
            case Run: state=State::Done; return;
            default: fail("Befehl?"); return;
        }
        if (state!=State::Failed) ++pc;
    }

    bool extended(char c, uint32_t micros, Io& io) {
        switch (c) {
            case 't': case 'e': {
                const int32_t k=stack[--sp];
                if (!range(k,3,"Taste 0..3")) return false;
                push(c=='t'?io.held(k):io.tapped(k)); break;
            }
            case 'l': draw(); memset(pen.px,0,W*H); pen.at(0,0); lastNumber=false; break;
            case 'f': { const int32_t f=stack[--sp]; if (!range(f,15,"Farbe 0..15")) return false; pen.color=uint8_t(f); break; }
            case 'r': sp-=4; draw(); pen.rect(stack[sp],stack[sp+1],stack[sp+2],stack[sp+3]); break;
            case 'g': sp-=2; draw(); pen.at(stack[sp],stack[sp+1]); lastNumber=false; break;
            case 'z': { const int32_t z=stack[--sp]; if (z<1 || z>4) return fail("Zoom 1..4"); pen.zoom=z; break; }
            case 'b':
                draw(); frameSteps=steps; steps=0; until+=FrameMicros;
                if (int32_t(micros-until)>0) until=micros;
                state=State::Frame; ++halts; break;
            case 'm': {
                const uint8_t* d=inlineData+arg[pc];
                for (int r=0; r<8; ++r) shape[d[0]][r]=uint8_t(d[1+2*r]<<4|d[2+2*r]);
                shapeKnown[d[0]]=true; break;
            }
            case 's': {
                sp-=3; const int32_t nr=stack[sp];
                if (nr<0 || nr>15 || !shapeKnown[nr]) return fail("Muster fehlt");
                draw(); pen.bits(shape[nr],stack[sp+1],stack[sp+2]); break;
            }
            case 'h': { const int32_t i=stack[--sp]; if (!range(i,FieldSize-1,"Feld 0..511")) return false; push(field[i]); break; }
            case 'a': { const int32_t i=stack[--sp]; if (!range(i,FieldSize-1,"Feld 0..511")) return false; field[i]=stack[--sp]; break; }
            case 'u': push(int32_t(io.millis())); break;
            case 'n': {
                sp-=2;
                if (!range(stack[sp+1],600,"Zeit 0..600") || !range(stack[sp],10000,"Ton 0..10000")) return false;
                io.note(stack[sp],stack[sp+1]); break;
            }
            case 'q': state=State::Done; return false;
        }
        return state!=State::Failed;
    }
};
} // namespace loni2
