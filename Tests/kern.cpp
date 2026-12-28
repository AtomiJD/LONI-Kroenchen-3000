// Prüft den Sprachkern der Firmware am PC. Aufruf über Tests/pruefen.sh
#include "../pico/loni2.h"
#include "../pico/spiele.h"
#include <fstream>
#include <iostream>
#include <string>
using namespace loni2;
static uint8_t px[W*H];
static Machine vm(px);
struct Board : Io {
    uint32_t x=1, clock=1234; int down=0, taps=0;
    void led(bool) override {} void output(bool) override {} bool pressed() override { return false; }
    int32_t takeEdges() override { return 0; } void note(int,int) override {}
    bool held(int n) override { return down>>n&1; }
    bool tapped(int n) override { const bool t=taps>>n&1; taps&=~(1<<n); return t; }
    uint32_t millis() override { return clock; }
    uint32_t random() override { x^=x<<13; x^=x>>17; x^=x<<5; return x; }
};
struct Rng { uint32_t x; uint32_t operator()() { x^=x<<13; x^=x>>17; x^=x<<5; return x; } };
static uint32_t hash() { uint32_t h=2166136261u; for (uint8_t b:px) h=(h^b)*16777619u; return h; }
static int builtin=0;
static int cases(const char* file, int& bad) {
    std::ifstream in(file); std::string line; int n=0;
    while (std::getline(in,line)) {
        if (!line.empty() && line.back()=='\r') line.pop_back();
        if (line.empty() || line[0]=='#') continue;
        const size_t a=line.find(" | "), b=line.find(" | ",a+3);
        std::string code, want=line.substr(b+3), got;
        for (char c:line.substr(a+3,b-a-3)) if (c!=' ') code+=c;
        if (line.compare(0,9,"Beispiel ")==0) {          // Das eingebaute Beispiel muss der Originaldatei gleichen.
            const int nr=std::stoi(line.substr(9)); ++builtin;
            if (code!=beispiele[nr-1].code) { ++bad; std::cout<<"FEHLER spiele.h: Beispiel "<<nr<<"\n"; }
        }
        Board io; uint32_t t=0;
        memset(vm.field,0,sizeof vm.field);
        vm.start(code.data(),int(code.size()),t);
        while (vm.busy()) { vm.poll(t,io); if (vm.state==State::Paused||vm.state==State::Frame) t+=100000000u; }
        if (vm.state==State::Failed) got="! "+(vm.errorWord<0?std::string("?"):std::to_string(vm.errorWord+1));
        else { got="= "; for (const char* p=vm.text; *p; ++p) { if (*p=='\n') got+="\\n"; else got+=*p; } }
        ++n; if (got!=want && ++bad<=10) std::cout<<"FEHLER "<<line<<"\n  bekommen "<<got<<(vm.error?std::string(" ")+vm.error:"")<<"\n";
    }
    return n;
}
static int pictures(const char* file, int& bad) {
    std::ifstream in(file); std::string name, code, line; int n=0;
    while (in>>name>>code) {
        std::getline(in,line);
        ++builtin; if (code!=beispiele[name=="Pong"?15:16].code) { ++bad; std::cout<<"FEHLER spiele.h: "<<name<<"\n"; }
        Board io; io.x=5; Rng rnd{99}; uint32_t t=0;
        memset(vm.field,0,sizeof vm.field);
        vm.start(code.data(),int(code.size()),t);
        for (int frame=0; frame<4000; ++frame) {
            io.clock=uint32_t(frame*33);
            t+=70000000u;                       // länger als jede Pause
            do vm.poll(t,io); while (vm.state==State::Running);
            const bool wait=vm.state==State::Paused;
            if (!vm.busy()) { std::getline(in,line); const std::string got="ende "+std::to_string(frame)+" "+std::to_string(hash());
                ++n; if (got!=line) { ++bad; std::cout<<"FEHLER "<<name<<" "<<line<<" bekommen "<<got<<(vm.error?vm.error:"")<<"\n"; } break; }
            if (frame%20==0 || wait) {
                std::getline(in,line); int f,ms; uint32_t st,h; sscanf(line.c_str(),"%d %d %u %u",&f,&ms,&st,&h);
                ++n; if (f!=frame || (ms>0)!=wait || h!=hash() || (!wait && st!=vm.frameSteps))
                    if (++bad<=10) std::cout<<"FEHLER "<<name<<" Bild "<<frame<<": "<<line<<"\n";
            }
            if (rnd()%8==0) { const int next=int(rnd()>>8&15); io.taps|=next&~io.down; io.down=next; }
        }
        while (std::getline(in,line) && line!="schluss") { ++bad; std::cout<<"FEHLER "<<name<<" übrig: "<<line<<"\n"; }
    }
    return n;
}
int main(int, char** arg) {
    int bad=0;
    const int a=cases(arg[1],bad), b=cases(arg[2],bad), c=pictures(arg[3],bad);
    if (builtin!=beispielZahl) { ++bad; std::cout<<"FEHLER nur "<<builtin<<" Beispiele verglichen\n"; }
    std::cout<<"Sprachkern: "<<a<<" Testfälle, "<<b<<" Beispiele und Zufallsprogramme, "<<c<<" Bildvergleiche, "<<builtin<<" eingebaute Beispiele, "<<bad<<" Fehler. Größe "<<sizeof vm<<" Byte\n";
    return bad?1:0;
}
