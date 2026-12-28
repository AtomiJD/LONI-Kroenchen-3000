#pragma once
// Nur für den Hosttest. Keine Bibliothek für den Pico.
#include <cstdint>
#include <cassert>
#include <string>
#include <vector>
enum {LOW=0,HIGH=1,INPUT_PULLUP=2,OUTPUT=3,FALLING=4,LED_BUILTIN=25};
static bool level[32]{}, masked=false;
static int modes[32]{};
static uint32_t clockMs=0;
static void (*irq)()=nullptr;
static std::vector<std::pair<int,bool>> changes;
static void pinMode(int pin,int mode) {modes[pin]=mode;level[pin]=(mode==INPUT_PULLUP);}
static void digitalWrite(int pin,int val) {
    assert(modes[pin]==OUTPUT);
    if(level[pin]!=bool(val)) changes.emplace_back(pin,val);
    level[pin]=bool(val);
}
static int digitalRead(int pin){return level[pin];}
static uint32_t millis(){return clockMs;}
static uint32_t micros(){return clockMs*1000u;}
static void delay(uint32_t d){clockMs+=d;}
static int digitalPinToInterrupt(int pin){return pin;}
static void attachInterrupt(int pin,void (*fn)(),int mode){assert(pin==14&&mode==FALLING);irq=fn;}
static void noInterrupts(){assert(!masked);masked=true;}
static void interrupts(){assert(masked);masked=false;}
struct FakeSerial {
    void begin(int baud){assert(baud==115200);}
    operator bool() const {return false;}
    int available(){return 0;}
    int read(){return -1;}
    void print(const char*){}
    void println(const char*){}
} Serial;
