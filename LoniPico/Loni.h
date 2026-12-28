#pragma once
// LONI für kleine Rechner. Gleicher C++-Kern für Pico, Desktop und Tests.
// Feste Puffer, keine Rekursion, kein Heap, keine Exceptions im Interpreter.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "Beispiele.h"

namespace loni {
constexpr size_t MaxWords = 512;          // inklusive III
constexpr size_t MaxDepth = 32;
constexpr size_t MaxStack = 128;
constexpr size_t MaxText = 1024;
constexpr uint32_t MaxSteps = 100000;

inline char normalized(char c) {
    switch (c) {
        case 'L': case 'l': return 'L';
        case 'O': case 'o': return 'O';
        case 'N': case 'n': return 'N';
        case 'I': case 'i': return 'I';
        default: return 0;
    }
}
inline int decode(const char* p) {
    int op = 0;
    for (unsigned j = 0; j < 3; ++j) {
        const char c = normalized(p[j]);
        if (!c) return -1;
        op = op * 4 + (c == 'L' ? 0 : c == 'O' ? 1 : c == 'N' ? 2 : 3);
    }
    return op;
}

// Ein vorangestelltes ONI hat bei Buchstaben weiter seine alte Bedeutung.
// Sechs bisher ungültige Kombinationen sind jetzt Ein-/Ausgabebefehle.
enum Op : uint8_t {
    Dup=16, Swap, Over, Drop, Add, Sub, Mul, Div, Number, Ascii, Newline, Capital,
    Repeat, End, If, Else, FirstLetter, Space=58, Bang, Demo, Clear, Undo, Run,
    Led=64+Dup, Input=64+Swap, Output=64+Over, Irq=64+Drop,
    Cls=64+Newline, Wait=64+Repeat
};
enum class State : uint8_t { Idle, Running, Paused, Done, Failed };

struct Machine {
    State state = State::Idle;
    char text[MaxText+1]{};
    const char* error = nullptr;
    size_t pc = 0, length = 0, sp = 0, depth = 0;
    uint32_t steps = 0, since = 0, duration = 0;
    bool lastNumber = false;
    uint8_t ops[MaxWords]{};
    uint16_t jump[MaxWords]{};
    int32_t stack[MaxStack]{}, remaining[MaxDepth]{};

    bool busy() const { return state==State::Running || state==State::Paused; }
    void reset() {
        state=State::Idle; error=nullptr;
        pc=length=sp=depth=0; steps=duration=0;
        text[0]=0; lastNumber=false;
    }
    bool fail(const char* reason) {
        error=reason; state=State::Failed;
        return false;
    }
    bool push(int32_t value) {
        if (sp==MaxStack) return fail("Stapel voll");
        stack[sp++]=value;
        return true;
    }
    bool put(char ch) {
        if (length==MaxText) return fail("Ausgabe voll");
        text[length++]=ch; text[length]=0; lastNumber=false;
        return true;
    }

    // Erst vollständig prüfen und die Sprungziele auflösen, dann ausführen.
    bool start(const char* code, size_t size) {
        reset();
        if (size>MaxWords*3) return fail("Code zu lang");
        if (size%3) { pc=size/3; return fail("Gruppe unfertig"); }
        uint16_t open[MaxDepth];
        size_t count=0;
        for (pc=0; pc<size/3; ++pc) {
            int op=decode(code+pc*3);
            if (op<0) return fail("Nur L O N I");
            if (pc && ops[pc-1]==Capital && !(op>=FirstLetter && op<Space)) {
                if (op==Dup || op==Swap || op==Over || op==Drop || op==Newline || op==Repeat) op+=64;
                else { --pc; return fail("Nach ONI?"); }
            }
            if (op>=Demo && op<Run) return fail("Editorbefehl");
            if (op==Run && pc+1!=size/3) return fail("Code nach III");
            ops[pc]=static_cast<uint8_t>(op);
            if (op==Repeat || op==If) {
                if (count==MaxDepth) return fail("Zu tief");
                open[count++]=static_cast<uint16_t>(pc);
            } else if (op==Else) {
                if (!count || ops[open[count-1]]!=If) return fail("OII ohne OIN");
                jump[open[count-1]]=static_cast<uint16_t>(pc);
                open[count-1]=static_cast<uint16_t>(pc);
            } else if (op==End) {
                if (!count) return fail("OIO ohne Block");
                const uint16_t first=open[--count];
                jump[first]=static_cast<uint16_t>(pc);
                jump[pc]=first;
            }
        }
        if (count) { pc=open[count-1]; return fail("OIO fehlt"); }
        if (!pc || ops[pc-1]!=Run) return fail("III fehlt");
        pc=0; state=State::Running;
        return true;
    }

    // Kurze Zeitscheiben lassen die Tasten auch in langen Schleifen bedienbar.
    // Eine Pause wartet auf millis(), ohne den Prozessor zu blockieren.
    template<class IO> void poll(uint32_t now, IO& io) {
        if (state==State::Paused) {
            if (uint32_t(now-since)<duration) return;
            state=State::Running;
        }
        for (unsigned slice=0; slice<96 && state==State::Running; ++slice) {
            if (++steps>MaxSteps) { fail("Schrittlimit"); return; }
            const uint8_t op=ops[pc];
            const bool two=op==Swap || op==Over || (op>=Add && op<=Div);
            const bool one=op==Dup || op==Drop || op==Number || op==Ascii ||
                op==Repeat || op==If || op==Led || op==Output || op==Wait;
            if ((two && sp<2) || (one && !sp)) { fail("Zahl fehlt"); return; }
            if (op<Dup) push(op);
            else if (op>=FirstLetter && op<Space) {
                const bool upper=pc && ops[pc-1]==Capital;
                put(char((upper?'A':'a')+op-FirstLetter));
            } else switch (op) {
                case Dup: push(stack[sp-1]); break;
                case Swap: {
                    const int32_t tmp=stack[sp-1];
                    stack[sp-1]=stack[sp-2]; stack[sp-2]=tmp; break;
                }
                case Over: push(stack[sp-2]); break;
                case Drop: --sp; break;
                case Add: case Sub: case Mul: case Div: {
                    const int64_t b=stack[--sp], a=stack[sp-1];
                    if (op==Div && b==0) { fail("Division durch 0"); return; }
                    const int64_t r=op==Add ? a+b : op==Sub ? a-b : op==Mul ? a*b : a/b;
                    if (r<INT32_MIN || r>INT32_MAX) { fail("Zahl zu gross"); return; }
                    stack[sp-1]=int32_t(r); break;
                }
                case Number: {
                    char buf[16];
                    snprintf(buf,sizeof(buf),"%ld",static_cast<long>(stack[sp-1]));
                    if (lastNumber && !put(' ')) return;
                    for (const char* p=buf; *p; ++p) if (!put(*p)) return;
                    lastNumber=true; break;
                }
                case Ascii:
                    if (stack[sp-1]<32 || stack[sp-1]>126) { fail("ASCII 32..126"); return; }
                    put(char(stack[sp-1])); break;
                case Newline: put('\n'); break;
                case Capital: break;
                case Space: put(' '); break;
                case Bang: put('!'); break;
                case Repeat: case If: {
                    const int32_t n=stack[--sp];
                    if (op==Repeat && n<0) { fail("Negative Anzahl"); return; }
                    if (!n) pc=jump[pc];
                    else if (op==Repeat) remaining[depth++]=n;
                    break;
                }
                case Else: pc=jump[pc]; break;
                case End:
                    if (ops[jump[pc]]==Repeat) {
                        if (--remaining[depth-1]>0) pc=jump[pc]; else --depth;
                    }
                    break;
                case Cls: length=0; text[0]=0; lastNumber=false; break;
                case Led: case Output: {
                    const int32_t value=stack[--sp];
                    if (value!=0 && value!=1) { fail("Nur 0 oder 1"); return; }
                    if (op==Led) io.led(value!=0); else io.output(value!=0);
                    break;
                }
                case Input: push(io.pressed()?1:0); break;
                case Irq: push(io.takeEdges()); break;
                case Wait: {
                    const int32_t ticks=stack[--sp];
                    if (ticks<0 || ticks>600) { fail("Zeit 0..600"); return; }
                    if (ticks) { duration=uint32_t(ticks)*100u; since=now; state=State::Paused; }
                    break;
                }
                case Run: state=State::Done; return;
                default: fail("Befehl?"); return;
            }
            if (state==State::Failed) return;
            ++pc;
        }
    }
};

// Quelle im Editor ohne Schluss-III. Das letzte Wort bleibt zum Starten frei.
struct Computer {
    Machine vm;
    char source[MaxWords*3+1]{};
    char partial[4]{};
    size_t size=0;
    uint8_t typed=0;
    int selected=-1;
    const char* note=nullptr;

    void clear() {
        vm.reset(); size=typed=0; selected=-1; note=nullptr;
        source[0]=partial[0]=0;
    }
    void example() {
        int next=0;
        if (selected>=0) next=(selected+1)%int(exampleCount);
        else if (size) {
            const int n=size==3 ? decode(source) : -1;
            if (n<1 || n>int(exampleCount)) { note="IIO zum Leeren"; return; }
            next=n-1;
        }
        const char* code=examples[next].source;
        const size_t n=strlen(code);
        if (n<3 || n>MaxWords*3) { note="Vorlage zu lang"; return; }
        selected=next; size=n-3; memcpy(source,code,size); source[size]=0;
    }

    template<class IO> void key(char raw, IO& io) {
        const char c=normalized(raw);
        if (!c) return;
        if (vm.busy()) {
            // Laufende Programme lassen sich jederzeit mit IIO anhalten.
            if (c=='O' && typed==2) { io.off(); clear(); note="Gestoppt"; return; }
            typed = c=='I' ? (typed<2 ? typed+1 : 2) : 0;
            return;
        }
        if (vm.state==State::Done) clear();
        if (vm.state==State::Failed) vm.reset();
        note=nullptr;
        partial[typed++]=c; partial[typed]=0;
        if (typed<3) return;
        typed=0;
        const int cmd=decode(partial);
        if (cmd==Run) {
            io.off(); io.takeEdges();
            memcpy(source+size,"III",4);
            vm.start(source,size+3);
            source[size]=0;
        } else if (cmd==Demo) example();
        else if (cmd==Clear) { io.off(); clear(); }
        else if (cmd==Undo) {
            if (size) size-=3;
            selected=-1; source[size]=0;
        } else if (size>=3*(MaxWords-1)) note="Programm voll";
        else {
            memcpy(source+size,partial,3); size+=3;
            source[size]=0; selected=-1;
        }
        partial[0]=0;
    }
    template<class IO> void poll(uint32_t now, IO& io) {
        if (!vm.busy()) return;
        vm.poll(now,io);
        if (!vm.busy()) {
            typed=0; partial[0]=0;
            if (vm.state==State::Failed) io.off();
        }
    }
};

struct Button {
    bool sample=false, stable=false;
    uint32_t changed=0;
    bool press(bool down, uint32_t now) {
        if (down!=sample) { sample=down; changed=now; }
        if (sample!=stable && uint32_t(now-changed)>=18u) {
            stable=sample;
            return stable;
        }
        return false;
    }
};
} // namespace loni
