#pragma once
#include <string>
#include <cassert>
enum {SSD1306_WHITE=1,SSD1306_SWITCHCAPVCC=2};
struct Adafruit_SSD1306 {
    int col=0,row=0;
    std::string rows[8];
    Adafruit_SSD1306(int w,int h,FakeWire* bus,int reset) {assert(w==128&&h==64&&bus==&Wire&&reset==-1);}
    bool begin(int,int addr,bool,bool start){assert(!start);return addr==0x3d;}
    void setTextSize(int s){assert(s==1);}
    void setTextColor(int){}
    void setTextWrap(bool enable){assert(!enable);}
    void setCursor(int x,int y){col=x/6;row=y/8;}
    void write(uint8_t c){assert(col>=0&&col<21&&row>=0&&row<8);rows[row][col++]=char(c);}
    void print(const char* s){while(*s)write(*s++);}
    void print(char ch){write(ch);}
    void clearDisplay(){for(auto& r:rows)r=std::string(21,' ');}
    void display(){assert(!masked);}
};
