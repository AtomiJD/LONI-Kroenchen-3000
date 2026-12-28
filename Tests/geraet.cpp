// Bedient die Firmware ohne Hardware: Tasten, Menü, Speichern in LittleFS (im RAM), USB-Befehle.
#include "../pico/geraet.h"
#include "../pico/anzeige.h"
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <csetjmp>
using namespace loni2;
static uint8_t px[W*H];
static std::vector<uint8_t> flash(4096*64,0xff);
static int programs=0;
static int writesLeft=-1;                          // simulierter Stromausfall: nach so vielen Schritten ist mittendrin Schluss
static jmp_buf power;
static void tick(){ if(writesLeft==0){writesLeft=-1;longjmp(power,1);} if(writesLeft>0)--writesLeft; }
static int rd(const lfs_config*,lfs_block_t b,lfs_off_t o,void* p,lfs_size_t n){memcpy(p,&flash[b*4096+o],n);return 0;}
static int pr(const lfs_config*,lfs_block_t b,lfs_off_t o,const void* p,lfs_size_t n){
    if(writesLeft==0)memcpy(&flash[b*4096+o],p,n/2);
    ++programs; tick(); memcpy(&flash[b*4096+o],p,n); return 0;}
static int er(const lfs_config*,lfs_block_t b){ tick(); memset(&flash[b*4096],0xff,4096);return 0;}
static int sy(const lfs_config*){return 0;}
static lfs_config config(){ lfs_config c{}; c.read=rd;c.prog=pr;c.erase=er;c.sync=sy;c.read_size=256;c.prog_size=256;c.block_size=4096;
    c.block_count=64;c.block_cycles=500;c.cache_size=256;c.lookahead_size=16; return c; }
static const lfs_config cfg=config();
struct Board : Io {
    Geraet* g=nullptr; uint32_t x=7; bool lamp=false, pin=false; int32_t edges=0;
    void led(bool b) override {lamp=b;} void output(bool b) override {pin=b;} bool pressed() override {return false;}
    int32_t takeEdges() override {const int32_t e=edges;edges=0;return e;} void note(int,int) override {}
    bool held(int k) override; bool tapped(int k) override; uint32_t millis() override;
    uint32_t random() override { x^=x<<13; x^=x>>17; x^=x<<5; return x; }
};
static uint32_t ms=0; static std::string said;
bool Board::held(int k){return g->isHeld[k];} bool Board::tapped(int k){return g->tapped(k);} uint32_t Board::millis(){return ms;}
static int bad=0,count=0;
static void check(bool ok,const std::string& what,const std::string& info=""){++count;if(!ok){++bad;std::cout<<"FEHLER "<<what<<" "<<info<<"\n";}}
struct Rig {                                       // ein eingeschaltetes Gerät
    Speicher store; Board io; Geraet g;
    Rig() : g(px,io,store,[](const char* s){said+=s;}) { io.g=&g; check(store.begin(&cfg),"Dateisystem"); }
    ~Rig(){ lfs_unmount(&store.fs); }
    void wait(int n){ while(n--){ ++ms; g.poll(ms*1000u,ms); g.render(); } }
    void down(char c){ g.key(digit(c),true,ms); } void up(char c){ g.key(digit(c),false,ms); }
    void type(const char* s){ for(;*s;++s) if(*s!=' '){ down(*s); wait(15); up(*s); wait(15); } }
    void menu(){ down('L'); wait(40); down('O'); wait(1050); up('L'); up('O'); wait(20); }
    void send(const std::string& s){ said.clear(); for(char c:s) g.receive(c,ms); wait(5); }
    std::string src(){ return g.source; }
};
static void shot(const char* dir,const char* name){
    if(!dir)return; std::ofstream f(std::string(dir)+"/"+name+".ppm",std::ios::binary); f<<"P6 320 240 255\n";
    for(uint8_t c:px){const uint16_t v=palette[c];const char p[3]={char(v>>11<<3),char((v>>5&63)<<2),char((v&31)<<3)};f.write(p,3);}
}
int main(int argc,char** argv){
    const char* dir=argc>1?argv[1]:nullptr;
    {
        Rig r; r.wait(5); shot(dir,"start");
        r.type("LLN LLI OOL ONL III"); check(std::string(r.g.vm.text)=="5","2 + 3",r.g.vm.text);
        r.type("III"); check(std::string(r.g.vm.text)=="5"&&r.g.finished(),"III startet neu");
        r.type("IIN"); check(r.src()=="LLNLLIOOL","IIN nach dem Lauf",r.src());
        r.type("III"); r.type("LOO"); check(r.src()=="LOO","neues Wort ersetzt fertiges Programm",r.src());
        r.type("IIO LIO IIL III"); check(r.g.finished(),"Kurzstart 13"); shot(dir,"herz");
        r.type("IIL"); check(std::string(r.g.title)=="Hello World!","IIL nach Lauf beginnt vorn",r.g.title);
        r.type("IIO LLN III IIL"); check(std::string(r.g.title)=="Hello World!","IIL nach eigenem Programm beginnt vorn",r.g.title);
        r.type("IIL"); check(std::string(r.g.title)=="Fibonacci","IIL blättert",r.g.title); shot(dir,"editor");
        for(int i=0;i<beispielZahl;++i) check(strlen(beispiele[i].name)<Speicher::NameSize,"Name passt");
        r.type("IIO OLL III"); check(r.g.vm.state==State::Failed&&r.g.cur==1,"Fehler zeigt Wort"); shot(dir,"fehler");
        // Menü: Die Tasten L und O selbst dürfen nichts verändern, auch nicht als Ende von IIO
        r.type("IIO LLN LLI OOL ONL"); r.type("II"); const std::string before=r.src();
        r.down('O'); r.wait(30); r.down('L'); r.wait(1050); r.up('O'); r.up('L'); r.wait(20);
        check(r.g.mode==Geraet::Mode::Menu&&r.src()==before,"L + O öffnet das Menü und ändert nichts",r.src()); shot(dir,"menue");
        // Speichern unter "Ab": Rad steht auf a
        r.type("I"); check(r.g.mode==Geraet::Mode::Name,"Name eingeben");
        for(int i=0;i<26;++i) r.type("O"); r.type("I"); for(int i=0;i<25;++i) r.type("L"); r.type("I"); shot(dir,"name");
        r.type("L"); r.type("L"); r.type("I"); check(r.g.note&&std::string(r.g.note)=="Gespeichert","gespeichert",r.g.note?r.g.note:"-");
        std::cout<<"Name: "<<r.g.title<<"\n"; check(std::string(r.g.title)=="Ab","Name Ab",r.g.title);
        // Cursor
        r.menu(); r.type("OOO I"); check(r.g.mode==Geraet::Mode::Cursor,"Bearbeiten"); r.type("LL"); shot(dir,"cursor");
        r.type("I LLO"); check(r.src()=="LLNLLILLOOOLONL","Wort in der Mitte eingefügt",r.src());
        r.menu(); r.type("I"); r.type("I"); check(r.g.mode==Geraet::Mode::SureSave,"Überschreiben fragt nach"); shot(dir,"sicher"); r.type("N N N N");
        r.send(":list\n"); check(said=="Ab\nok\n","USB list",said);
        r.send(":get Ab\n"); check(said=="LLNLLIOOLONLIII\nok\n","USB get zeigt alte Fassung",said);
        r.send(":put Zwei LLNONLIII\n"); check(said=="ok 3 Woerter\n","USB put",said);
        r.send(":put Zwei LLIONLIII\n"); check(said.find("fehler")==0,"USB put überschreibt nicht",said);
        r.send(":put! Zwei LLIONLIII\n"); check(said.find("ok")==0,"USB put!",said);
        for(const char* s:{":put a/b LLNIII\n",":put X LLX\n",":put X LLNIIOIII\n",":put X\n",":run Nix\n",":del ../f\n",":quatsch\n",":\n"}){ r.send(s); check(said.find("fehler")==0,std::string("USB lehnt ab: ")+s,said); }
        r.send(":put X "+std::string(7000,'L')+"\n"); check(said.find("fehler zu lang")==0,"USB zu lang",said);
        std::string big; for(int i=0;i<2047;++i) big+="LLL"; r.send(":put Voll "+big+"III\n"); check(said=="ok 2048 Woerter\n","volle Länge",said);
        r.send(":load Voll\n"); check(r.g.words()==2047,"volle Länge geladen"); r.type("LLL"); check(r.g.words()==2047&&r.g.note,"kein Wort zu viel"); shot(dir,"voll");
        r.send(":run Zwei\n"); check(said.find("3\n")!=std::string::npos,"USB run",said);
        r.send("iio"); check(r.g.size==0,"Buchstaben über USB wirken wie Tasten");
        r.type("ONI ONO LLL LLL LOI ONI ONO LOO LLO LLO ONI ONI NLL III"); // aktuell, Platz 511 = 7
    }
    {                                              // neu eingeschaltet
        Rig r; r.send(":list\n"); check(said=="Ab\nVoll\nZwei\nok\n","Programme überstehen Ausschalten",said);
        r.type("ONI ONO LOO LLO LLO ONI ONI NOI ONL III"); check(std::string(r.g.vm.text)=="7","Feldplatz 511 übersteht Ausschalten",r.g.vm.text);
        r.type("IIO"); r.menu(); r.type("OOOO I"); check(r.src()=="ONIONOLOOLLOLLOONIONINOIONL","Letzter Start",r.src());
        r.menu(); r.type("O I"); check(r.g.mode==Geraet::Mode::Load,"Laden"); shot(dir,"laden"); r.type("OO I"); check(r.src()=="LLIONL","Laden Zwei",r.src());
        r.menu(); r.type("L I O I"); check(r.g.mode==Geraet::Mode::SureDelete,"Löschen fragt"); r.type("I"); r.send(":list\n"); check(said=="Ab\nZwei\nok\n","gelöscht",said);
        r.send(":put Merk LOIONIONOLOOLLOLLOONIONINLLIII\n"); r.send(":run Merk\n"); check(r.store.exists("f/Merk"),"Merk hat Feldplätze"); r.send(":del Merk\n"); check(!r.store.exists("f/Merk"),"Löschen nimmt die Feldplätze mit");
        // Stopp
        r.type("IIO LNN ONI OIL III"); check(r.g.vm.busy(),"Pause läuft"); r.type("IIO"); check(!r.g.vm.busy()&&r.src()=="LNNONIOIL","IIO stoppt, Programm bleibt",r.src());
        r.type("IIO LLO ONI OLL LNN LOO OON ONI OIL III"); check(r.io.lamp,"LED an"); r.menu(); check(!r.io.lamp&&!r.g.vm.busy()&&r.g.mode==Geraet::Mode::Edit,"L + O stoppt, LED aus");
        r.type("IIO LLO"); r.down('L'); r.wait(20); r.up('L'); r.wait(20); r.type("LL IIO NLL LNN ONI OIL III"); r.wait(300);
        r.menu(); check(r.src()=="NLLLNNONIOIL"&&!r.g.vm.busy(),"Programm endet, während L + O gehalten wird",r.src()); if(r.g.mode!=Geraet::Mode::Edit) r.type("N");
        // Schleife mit kurzen Pausen, die einen bleibenden Platz ständig ändert
        r.send(":put! Oft ONIOINONILLOLLOOOLONIONLLLOONILLOONIONOLOOLLOLLOONIONINLLLLOONIOILOIOIII\n"); r.send(":run Oft\n"); r.wait(20); programs=0; const int from=programs; r.wait(20000);
        check(r.g.vm.busy()&&programs>from&&programs<60,"Flash wird geschont",std::to_string(programs)); r.send(":stop\n"); r.send(":del Oft\n");
        // Spiele
        r.type("IIO"); r.menu(); r.type("OO I LL I"); check(std::string(r.g.title)=="Pong","Beispiel Pong aus der Liste",r.g.title);
        r.type("III"); r.wait(100); shot(dir,"pong"); check(r.g.vm.graphics,"Pong zeigt Bild"); r.type("L"); r.wait(1500);
        r.type("IIO"); check(r.g.vm.busy(),"IIO stoppt Pong nicht"); r.menu(); check(!r.g.vm.busy()&&r.g.words()==705,"L + O stoppt Pong");
        r.type("IIL III"); r.wait(200); r.type("I"); r.wait(3000); shot(dir,"invaders");
        r.send(":info\n"); std::cout<<said; r.send(":shot\n"); check(said.find("bild 320 240\n")==0&&said.size()>3000&&said.substr(said.size()-3)=="ok\n","Bildschirmfoto");
        r.send(":put Neu LLNIII\n"); check(said.find("fehler Programm laeuft")==0,"kein Schreiben im Spiel",said);
        r.wait(60000*4); check(r.g.vm.busy(),"Invaders läuft weiter");
        // Taktung: 30 Bilder pro Sekunde
        int pics=0; for(int i=0;i<3000;++i){++ms;r.g.poll(ms*1000u,ms);pics+=r.g.render();} check(pics>=58&&pics<=91,"Bildtakt",std::to_string(pics));
        r.send(":stop\n"); check(!r.g.vm.busy(),"USB stop");
        check(r.store.write("p/Heil","LLNIII",6),"Vorbereitung Stromausfall");
    }
    {                                              // Display bekommt genau die Änderungen
        static Aenderungen a; static uint8_t lcd[W*H]; int sentPixels=0; memset(lcd,99,sizeof lcd); uint32_t x=3;
        const auto send=[&](int c,int y,int w,const uint8_t* p){ memcpy(lcd+y*W+c,p,size_t(w)); sentPixels+=w; };
        a.update(px,send); check(sentPixels==W*H&&!memcmp(lcd,px,sizeof px),"erstes Bild geht ganz raus");
        sentPixels=0; a.update(px,send); check(sentPixels==0,"gleiches Bild sendet nichts");
        for(int i=0;i<300;++i){ for(int j=0;j<5;++j){ x^=x<<13;x^=x>>17;x^=x<<5; px[x%(W*H)]=uint8_t(x>>28); } a.update(px,send); if(memcmp(lcd,px,sizeof px)){ check(false,"Änderungen"); break; } }
    }
    {                                              // Entprellen
        Entpreller e; Entpreller::Event v; uint32_t t=0; int n=0;
        for(int i=0;i<40;++i) e.sample(i%2?1:0,++t);
        check(!e.next(v),"Prellen gilt nicht"); for(int i=0;i<18;++i) e.sample(1,++t); check(e.next(v)&&v.key==0&&v.down,"Druck nach 18 ms");
        for(int i=0;i<18;++i) e.sample(0,++t); check(e.next(v)&&!v.down&&!e.next(v),"Loslassen");
        for(int r=0;r<41;++r) for(int i=0;i<20;++i) e.sample(r%2?0:15,++t);
        bool last[4]{}; const auto drain=[&]{ while(e.next(v)) { check(last[v.key]!=v.down,"Ereignisse wechseln sich ab"); last[v.key]=v.down; ++n; } };
        drain(); for(int i=0;i<40;++i) e.sample(15,++t); drain(); check(n>31&&last[0]&&last[1]&&last[2]&&last[3],"volle Schlange verliert keinen Endzustand");
    }
    // Stromausfall nach jeder denkbaren Zahl von Schreibschritten: Die alte oder die neue Fassung muss da sein.
    const std::vector<uint8_t> good=flash; int cuts=0;
    for(int k=0;k<40;++k){
        flash=good; writesLeft=-1;
        static Speicher dying; dying=Speicher{};
        if(!setjmp(power)){ dying.begin(&cfg); writesLeft=k; dying.write("p/Heil","LLILLIIII",9); writesLeft=-1; lfs_unmount(&dying.fs); } else ++cuts;
        Speicher s; s.begin(&cfg); char b[16]={}; const int n=s.read("p/Heil",b,15);
        check((n==6&&!strncmp(b,"LLNIII",6))||(n==9&&!strncmp(b,"LLILLIIII",9)),"Stromausfall nach "+std::to_string(k),b);
        check(s.exists("p/Ab"),"andere Programme bleiben"); lfs_unmount(&s.fs);
    }
    check(cuts>2,"Stromausfall wurde wirklich simuliert",std::to_string(cuts));
    std::cout<<"Gerät: "<<count<<" Prüfungen, "<<bad<<" Fehler. Größe "<<sizeof(Geraet)<<" Byte\n";
    return bad?1:0;
}
