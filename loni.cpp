// LONI Pico, Desktop-Simulator. g++ -std=c++17 -O2 loni.cpp -o loni
// Der Ordner LoniPico mit dem Interpreter und den Vorlagen gehört dazu.
#include "LoniPico/Loni.h"
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#if defined(_WIN32)
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <conio.h>
#  include <io.h>
#  include <windows.h>
#elif defined(__unix__) || defined(__APPLE__)
#  include <termios.h>
#  include <unistd.h>
#endif


namespace desktop {
using std::string;
using std::string_view;
constexpr size_t maxChars=3*loni::MaxWords;
string encode(int n) {
    constexpr string_view digits="LONI";
    return {digits[n/16],digits[n/4%4],digits[n%4]};
}

// Komfortfunktion für normale Tastaturen. Erzeugt regulären LONI-Code.
// Sonstige druckbare ASCII-Zeichen werden als 10 * Zehner + Einer berechnet.
string textProgram(string_view text) {
    string src;
    for (char c : text) {
        if (c >= 'A' && c <= 'Z') { src += "ONI"; c = static_cast<char>(c - 'A' + 'a'); }
        if (c >= 'a' && c <= 'z') src += encode(loni::FirstLetter + c - 'a');
        else if (c == ' ') src += "INN";
        else if (c == '!') src += "INI";
        else if (c == '\n') src += "ONN";
        else if (c >= 32 && c <= 126)
            src += encode(c / 10) + "LNNOON" + encode(c % 10) + "OOLONOOLI";
        else throw std::runtime_error("Text muss aus druckbarem ASCII oder Zeilenumbrüchen bestehen.");
        if (src.size() > maxChars - 3) throw std::runtime_error("Text zu lang.");
    }
    return src + "III";
}

#if defined(_WIN32)
bool isTerminal() { return _isatty(_fileno(stdin)) != 0; }
struct Keyboard {
    int get() const {
        int c = _getch();
        if (c == 0 || c == 224) { _getch(); return 0; }
        return c;
    }
};
#elif defined(__unix__) || defined(__APPLE__)
bool isTerminal() { return isatty(STDIN_FILENO) != 0; }
class Keyboard {
    termios saved{};
public:
    Keyboard() {
        if (tcgetattr(STDIN_FILENO, &saved) != 0) throw std::runtime_error("Kein Terminal.");
        auto mode = saved;
        mode.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO | ISIG | IEXTEN));
        mode.c_iflag &= static_cast<tcflag_t>(~(IXON | IXOFF));
        mode.c_cc[VMIN] = 1;
        mode.c_cc[VTIME] = 0;
        if (tcsetattr(STDIN_FILENO, TCSANOW, &mode) != 0)
            throw std::runtime_error("Tastaturmodus nicht verfügbar.");
    }
    ~Keyboard() { tcsetattr(STDIN_FILENO, TCSANOW, &saved); }
    int get() const { return std::cin.get(); }
};
#else
bool isTerminal() { return false; }
struct Keyboard { int get() const { return std::cin.get(); } };
#endif

string readProgram(std::istream& in) {
    string src;
    char c;
    while (in.get(c)) {
        if (src.size() == maxChars) throw std::runtime_error("Programm zu lang.");
        src += c;
    }
    if (in.bad()) throw std::runtime_error("Lesefehler.");
    return src;
}


// Auf dem PC werden Wartezeiten übersprungen. Der simulierte GP14 ist offen.
// Die interaktive Browser-Version stellt auch die zeitlichen Abläufe dar.
struct TestBoard {
    bool light=false, pin=false;
    void led(bool b) { light=b; }
    void output(bool b) { pin=b; }
    void off() { light=pin=false; }
    bool pressed() const { return false; }
    int32_t takeEdges() { return 0; }
};
void finish(loni::Computer& c,TestBoard& io) {
    uint32_t t=0;
    while (c.vm.busy()) {
        c.poll(t,io);
        if (c.vm.state==loni::State::Paused) t+=c.vm.duration;
    }
    if (c.vm.error) throw std::runtime_error("Befehl "+std::to_string(c.vm.pc+1)+": "+c.vm.error);
    std::cout << c.vm.text;
    if (c.vm.length && c.vm.text[c.vm.length-1]!='\n') std::cout<<'\n';
}
void printResult(string_view code) {
    loni::Computer c; TestBoard io;
    c.vm.start(code.data(),code.size());
    finish(c,io);
}
void interactive() {
    Keyboard keyboard;
    loni::Computer c; TestBoard io;
    std::cout<<"L O N I   |   Pico-Simulator, drei Tasten pro Wort.\n"
               "IIL Beispiel   III Start   IIN Zurück   IIO Leeren / leer beenden\n"
               "IILIII Hello World!    IILIILIII Fibonacci    LIOIILIII Herz\n"
               "Im Terminal vergehen Pausen sofort, GP14 ist offen.\n";
    auto prompt=[&]{
        if (c.note) std::cout<<c.note<<'\n';
        if (c.selected>=0) std::cout<<loni::examples[c.selected].name<<" geladen. III startet.\n";
        std::cout<<"> ";
        for (size_t j=0;j<c.size;j+=3) std::cout.write(c.source+j,3)<<' ';
        std::cout<<std::flush;
    };
    prompt();
    for (;;) {
        const int key=keyboard.get();
        if (key==EOF || key==3 || key==4) break;
        const char ch=loni::normalized(static_cast<char>(key));
        if (!ch) continue;
        char word[4]={c.partial[0],c.partial[1],ch,0};
        std::cout<<ch<<std::flush;
        const bool emptyBefore=!c.size;
        c.key(ch,io);
        if (c.typed) continue;
        const int op=loni::decode(word);
        if (op<loni::Demo && !c.note) { std::cout<<' '<<std::flush; continue; }
        std::cout<<'\n';
        if (op==loni::Run) {
            try { finish(c,io); c.clear(); }
            catch (const std::runtime_error& e) { std::cout<<"Fehler: "<<e.what()<<"\n"; }
        } else if (op==loni::Clear) {
            if (emptyBefore) break;
            std::cout<<"Geleert.\n";
        }
        prompt();
    }
    std::cout<<"Bis bald!\n";
}
} // namespace desktop

int main(int argc, char** argv) {
#ifdef _WIN32
    struct ConsoleEncoding {
        UINT previous = GetConsoleOutputCP();
        ConsoleEncoding() { if (previous) SetConsoleOutputCP(CP_UTF8); }
        ~ConsoleEncoding() {
            std::cout.flush();
            if (previous) SetConsoleOutputCP(previous);
        }
    } encoding;
#endif
    try {
        using namespace desktop;
        const string_view arg = argc > 1 ? argv[1] : "";
        if (argc == 1 && isTerminal()) interactive();
        else if (argc == 1 || (argc == 2 && arg == "-")) printResult(readProgram(std::cin));
        else if (argc == 3 && arg == "--code") printResult(argv[2]);
        else if (argc == 3 && arg == "--text") std::cout << textProgram(argv[2]); // kein Zeilenumbruch
        else if (argc == 2 && !arg.empty() && arg.front() != '-') {
            std::ifstream file(argv[1], std::ios::binary);
            if (!file) throw std::runtime_error("Kann Datei nicht öffnen: " + string(arg));
            printResult(readProgram(file));
        } else {
            std::cout << "Aufruf: loni [datei.loni | - | --code LONI_CODE | --text \"Text\"]\n"
                         "Ohne Argumente im Terminal: direkt mit L, O, N und I programmieren.\n"
                         "IIL lädt ein Beispiel. III startet. IIO leert oder beendet.\n";
            return arg == "--help" && argc == 2 ? 0 : 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "Fehler: " << e.what() << '\n';
        return 1;
    }
}
