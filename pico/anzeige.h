#pragma once
// Tasten entprellen und Bildänderungen finden. Ohne Hardware, damit es am PC prüfbar ist.
#include <stdint.h>
#include <string.h>

// Alle 1 ms mit dem Zustand der vier Tasten aufrufen (Bit gesetzt = gedrückt).
// Eine Änderung gilt, wenn sie 18 ms ohne Unterbrechung anliegt.
struct Entpreller {
    static constexpr int Size=32;
    struct Event { uint8_t key; bool down; uint32_t ms; };
    uint8_t stable=0, count[4]{};
    Event queue[Size]; volatile uint8_t head=0, tail=0;      // Interrupt schreibt head, Hauptschleife tail

    void sample(uint8_t raw, uint32_t ms) {
        for (uint8_t k=0; k<4; ++k) {
            if (!((raw^stable)>>k&1)) { count[k]=0; continue; }
            if (++count[k]<18) continue;
            const uint8_t next=uint8_t((head+1)%Size);
            if (next==tail) { --count[k]; continue; }        // Schlange voll: später noch einmal
            count[k]=0; stable^=uint8_t(1<<k);
            queue[head]={k,bool(stable>>k&1),ms};
            __asm__ volatile("":::"memory");                 // erst der Eintrag, dann der Zeiger
            head=next;
        }
    }
    bool next(Event& e) {
        if (tail==head) return false;
        __asm__ volatile("":::"memory");
        e=queue[tail]; tail=uint8_t((tail+1)%Size); return true;
    }
};

// Vergleicht mit dem zuletzt gesendeten Bild und schickt je Zeile nur den geänderten Bereich.
struct Aenderungen {
    static constexpr int W=320, H=240;
    uint8_t shown[W*H];
    Aenderungen() { memset(shown,0xff,sizeof shown); }       // Farbe 255 gibt es nicht: Das erste Bild geht ganz raus.
    template<class Send> void update(const uint8_t* px, Send send) {
        for (int y=0; y<H; ++y) {
            const uint8_t* now=px+y*W; uint8_t* old=shown+y*W;
            if (!memcmp(now,old,W)) continue;
            int a=0, b=W;
            while (now[a]==old[a]) ++a;
            while (now[b-1]==old[b-1]) --b;
            memcpy(old+a,now+a,size_t(b-a));
            send(a,y,b-a,now+a);
        }
    }
};
