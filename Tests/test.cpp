// Aus dem Projektordner: g++ -std=c++17 -ITests/stubs Tests/test.cpp -o check
// Testet Sketch und Interpreter mit nachgebildeten GPIO-, Uhr- und Anzeigeaufrufen.
#include "../LoniPico/LoniPico.ino"
#include <iostream>
#include <fstream>
#include <iterator>
#include <string>
#include <cassert>

void advance(uint32_t n) { while(n--) loop(); }
void typeKeys(const std::string& str) {
    for(char c:str) {
        const unsigned pin=6+unsigned(std::string("LONI").find(c));
        assert(pin>=6&&pin<=9);
        level[pin]=LOW; advance(2); // Prellen vor einer stabilen Betätigung
        level[pin]=HIGH; advance(3);
        level[pin]=LOW; advance(36);
        level[pin]=HIGH; advance(36);
    }
}
void edge() {
    level[14]=LOW;
    assert(irq && !masked);
    irq(); advance(5); irq(); // Prellen
    level[14]=HIGH;advance(55);
}
void checkFailure(const std::string& src) {
    loni::Computer c;
    c.vm.start(src.c_str(),src.size());
    while(c.vm.busy()) c.poll(millis(),board);
    assert(c.vm.state==loni::State::Failed);
}
int main() {
    setup(); assert(hasScreen && irq);
    for(int k=6;k<=9;++k) assert(modes[k]==INPUT_PULLUP);
    assert(modes[14]==INPUT_PULLUP && modes[15]==OUTPUT);
    assert(screen.rows[0].find("PICO 2")!=std::string::npos);
    typeKeys("IILIII");assert(screen.rows[1].find("Hello World!")==0);
    typeKeys("IILIILIII");assert(std::string(computer.vm.text)=="0 1 1 2 3 5 8 13 21 34");
    typeKeys("LLLLLOIINONLIII");assert(std::string(computer.vm.text)=="0");
    typeKeys("ONLIII");assert(computer.vm.error);
    typeKeys("IINLLOONLIII");assert(std::string(computer.vm.text)=="1");
    typeKeys("LIOIILIII");assert(screen.rows[3].find("##Loni##")==0);
    changes.clear();typeKeys("LINIILIII");
    assert(level[25]&&level[15]&&screen.rows[1].find("An")==0);
    advance(410);assert(!level[25]&&!level[15]&&screen.rows[1].find("Aus")==0);
    advance(2200);assert(!computer.vm.busy());assert(changes.size()==12);
    typeKeys("LIIIILIII");assert(computer.vm.busy());
    edge();edge();edge();assert(edgeCount==3);
    advance(5100);assert(std::string(computer.vm.text)=="Klicks 3\nAktiv 0");
    assert(edgeCount==0 && !masked);
    typeKeys("LINIILIII");typeKeys("IIO");assert(!level[25]&&!level[15]&&!computer.vm.busy());
    typeKeys("NLLONIONNNLOIII");assert(std::string(computer.vm.text)=="b");
    typeKeys("LLOONIOLLIII");assert(level[25]);typeKeys("IIO");assert(!level[25]);
    clockMs=UINT32_MAX-160;
    typeKeys("LLIONIOILNLLIII");assert(computer.vm.busy());advance(330);
    assert(std::string(computer.vm.text)=="a");
    typeKeys("IIO");clockMs=UINT32_MAX-15;level[6]=LOW;advance(90);
    assert(computer.typed==1);level[6]=HIGH;advance(20);typeKeys("LLIIO");
    for(size_t n=0;n<loni::exampleCount;n++) {
        typeKeys("IIL");assert(computer.selected==int(n));
        assert(std::string(computer.source)+"III"==loni::examples[n].source);
    }
    typeKeys("IIL");assert(computer.selected==0);
    for(const char* bad:{"","IIIi","ONIINIiIi","LLOOIIOIOIII","ONIOLNIII","LLNONIOLLIII","LLOLLLOOIIII",
        "LLLOILOINIII","OIOIII","LL LII","LILIIIOIO","LIIOLLOONOLLOONOLLOONIII","OIIIII"}) checkFailure(bad);
    std::string many;
    for(int i=0;i<129;++i)many+="LLO";
    checkFailure(many+"III");
    checkFailure(std::string(1536,'N')+"III");
    checkFailure("LIIOILLIIOILLIIOILNLLOIOOIOOIOIII");
    checkFailure("LIIOILLIIOILLIIOILLIIOILLIIOILOIOOIOOIOOIOOIOIII");
    std::cout<<"OK | GPIO, IRQ, OLED, Debounce, Timer und Fehlerpfade (simuliert)\n"
             <<"sizeof(Computer) = "<<sizeof(computer)<<" Bytes auf dem Testsystem\n";
}
