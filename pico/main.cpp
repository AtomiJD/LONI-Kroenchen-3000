// LONI Krönchen 3000 für Raspberry Pi Pico 2 und Pico 2 W: Pins, Display, Tasten, Flash und USB.
// Die Sprache steht in loni2.h, Editor und Menü in geraet.h.
#include "pico/stdlib.h"
#include "pico/flash.h"
#include "pico/rand.h"
#include "hardware/flash.h"
#include "hardware/spi.h"
#include "hardware/sync.h"
#include "anzeige.h"
#include "geraet.h"
#include <initializer_list>
#ifdef CYW43_WL_GPIO_LED_PIN
#include "pico/cyw43_arch.h"
static bool wireless=false;
#endif

constexpr uint keyPins[4]={6,7,8,9};         // L O N I gegen GND
constexpr uint buttonPin=14, outputPin=15, heartPin=13;
constexpr uint csPin=17, clkPin=18, dinPin=19, dcPin=20, rstPin=21, blPin=22;
constexpr uint spiSpeed=40000000;            // Bei langen Kabeln und Bildfehlern: 20000000
constexpr uint8_t rotation=0xa0;             // MADCTL MY + MV, quer. Steht das Bild auf dem Kopf: 0x60 (MX + MV)

// ---- Display ST7789. Reihenfolge und Werte wie in Adafruit_ST7789 (Lizenzen/Adafruit-GFX.txt).
static void command(uint8_t cmd, const uint8_t* data=nullptr, size_t n=0) {
    gpio_put(csPin,0); gpio_put(dcPin,0);
    spi_write_blocking(spi0,&cmd,1);
    gpio_put(dcPin,1);
    if (n) spi_write_blocking(spi0,data,n);
    gpio_put(csPin,1);
}
static void displayBegin() {
    for (uint pin:{csPin,dcPin,rstPin,blPin}) { gpio_init(pin); gpio_set_dir(pin,GPIO_OUT); }
    gpio_put(csPin,1); gpio_put(blPin,0);
    spi_init(spi0,spiSpeed);
    gpio_set_function(clkPin,GPIO_FUNC_SPI); gpio_set_function(dinPin,GPIO_FUNC_SPI);
    gpio_put(rstPin,1); sleep_ms(100); gpio_put(rstPin,0); sleep_ms(100); gpio_put(rstPin,1); sleep_ms(200);
    const uint8_t color=0x55;
    command(0x01); sleep_ms(150);            // SWRESET
    command(0x11); sleep_ms(120);            // SLPOUT
    command(0x3a,&color,1); sleep_ms(10);    // COLMOD: 16 Bit pro Bildpunkt
    command(0x36,&rotation,1);               // MADCTL
    command(0x21); sleep_ms(10);             // INVON
    command(0x13); sleep_ms(10);             // NORON
    command(0x29); sleep_ms(10);             // DISPON
}
static void sendRow(int x, int y, int w, const uint8_t* px) {
    static uint8_t line[2*loni2::W];
    for (int j=0; j<w; ++j) { const uint16_t c=loni2::palette[px[j]]; line[2*j]=uint8_t(c>>8); line[2*j+1]=uint8_t(c); }
    const int r=x+w-1;
    const uint8_t cols[4]={uint8_t(x>>8),uint8_t(x),uint8_t(r>>8),uint8_t(r)}, rows[4]={0,uint8_t(y),0,uint8_t(y)};
    command(0x2a,cols,4); command(0x2b,rows,4); command(0x2c,line,size_t(2*w));
}

// ---- Dateisystem: 1 MB im Flash. Die letzten 64 KB bleiben frei, weil UF2-Dateien für den RP2350
// einen Block ganz am Ende des Adressraums schreiben können.
constexpr uint32_t block=FLASH_SECTOR_SIZE, fsSize=1024*1024, fsStart=PICO_FLASH_SIZE_BYTES-64*1024-fsSize;
struct FlashJob { uint32_t at; const uint8_t* data; size_t n; };
static int flashDo(void (*job)(void*), FlashJob& j) { return flash_safe_execute(job,&j,2000)==PICO_OK?0:LFS_ERR_IO; }
static int fsRead(const lfs_config*, lfs_block_t b, lfs_off_t o, void* p, lfs_size_t n) {
    memcpy(p,reinterpret_cast<const void*>(XIP_NOCACHE_NOALLOC_BASE+fsStart+b*block+o),n); return 0;
}
static int fsProgram(const lfs_config*, lfs_block_t b, lfs_off_t o, const void* p, lfs_size_t n) {
    FlashJob j{fsStart+b*block+o,static_cast<const uint8_t*>(p),n};
    return flashDo([](void* q){ const auto& f=*static_cast<FlashJob*>(q); flash_range_program(f.at,f.data,f.n); },j);
}
static int fsErase(const lfs_config*, lfs_block_t b) {
    FlashJob j{fsStart+b*block,nullptr,block};
    return flashDo([](void* q){ const auto& f=*static_cast<FlashJob*>(q); flash_range_erase(f.at,f.n); },j);
}
static int fsSync(const lfs_config*) { return 0; }
static lfs_config fsConfig() {
    lfs_config c{};
    c.read=fsRead; c.prog=fsProgram; c.erase=fsErase; c.sync=fsSync;
    c.read_size=256; c.prog_size=256; c.block_size=block; c.block_count=fsSize/block;
    c.block_cycles=500; c.cache_size=256; c.lookahead_size=16;
    return c;
}

// ---- Interrupts: nur zählen und entprellen, nichts ausgeben
static Entpreller keys;
static volatile uint32_t edges=0, lastEdge=0;
static bool sampleKeys(repeating_timer_t*) {
    uint8_t raw=0;
    for (int k=0; k<4; ++k) if (!gpio_get(keyPins[k])) raw|=uint8_t(1<<k);
    keys.sample(raw,to_ms_since_boot(get_absolute_time()));
    return true;
}
static void buttonEdge(uint, uint32_t) {
    const uint32_t t=time_us_32();
    if (t-lastEdge>25000) { lastEdge=t; edges=edges+1; }
}

struct Hardware : loni2::Io {
    loni2::Geraet* g=nullptr;
    int lamp=-1;
    void led(bool on) override {
        if (lamp==on) return;
        lamp=on; gpio_put(heartPin,on);
#ifdef CYW43_WL_GPIO_LED_PIN
        if (wireless) cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN,on);
#else
        gpio_put(PICO_DEFAULT_LED_PIN,on);
#endif
    }
    void output(bool on) override { gpio_put(outputPin,on); }
    bool pressed() override { return !gpio_get(buttonPin); }
    int32_t takeEdges() override {
        const uint32_t s=save_and_disable_interrupts(); const uint32_t n=edges; edges=0; restore_interrupts(s);
        return int32_t(n);
    }
    bool held(int k) override { return g->isHeld[k]; }
    bool tapped(int k) override { return g->tapped(k); }
    uint32_t millis() override { return to_ms_since_boot(get_absolute_time()); }
    uint32_t random() override { return get_rand_32(); }
    void note(int, int) override {}          // Der Lautsprecher kommt später.
};

static uint8_t picture[loni2::W*loni2::H];
static Aenderungen changes;
static Speicher store;
static Hardware hardware;
static loni2::Geraet device(picture,hardware,store,[](const char* s){ stdio_put_string(s,int(strlen(s)),false,true); });

int main() {
    for (uint pin:keyPins) { gpio_init(pin); gpio_pull_up(pin); }
    gpio_init(buttonPin); gpio_pull_up(buttonPin);
    gpio_init(outputPin); gpio_set_dir(outputPin,GPIO_OUT);
    gpio_init(heartPin); gpio_set_dir(heartPin,GPIO_OUT);
#ifdef CYW43_WL_GPIO_LED_PIN
    wireless=cyw43_arch_init()==0;           // Nur für die LED. Ohne Funkchip läuft alles andere weiter.
#else
    gpio_init(PICO_DEFAULT_LED_PIN); gpio_set_dir(PICO_DEFAULT_LED_PIN,GPIO_OUT);
#endif
    stdio_init_all();
    hardware.g=&device; hardware.led(false);
    displayBegin();
    static const lfs_config config=fsConfig();
    store.begin(&config);
    static repeating_timer_t timer;
    add_repeating_timer_ms(-1,sampleKeys,nullptr,&timer);
    gpio_set_irq_enabled_with_callback(buttonPin,GPIO_IRQ_EDGE_FALL,true,buttonEdge);

    bool lit=false;
    while (true) {
        const uint32_t ms=hardware.millis();
        Entpreller::Event e;
        while (keys.next(e)) device.key(e.key,e.down,e.ms);
        for (int n=0; n<256; ++n) {
            const int c=getchar_timeout_us(0);
            if (c<0) break;
            device.receive(char(c),ms);
        }
        device.poll(time_us_32(),ms);
        if (device.render()) {
            const uint32_t from=time_us_32();
            changes.update(picture,sendRow);
            device.sent(time_us_32()-from);
            if (!lit) { lit=true; gpio_put(blPin,1); }   // Licht erst an, wenn ein Bild da ist
        } else if (device.vm.state!=loni2::State::Running) sleep_us(200);
    }
}
