#pragma once
struct FakeWire {
    int sda=-1,scl=-1,address=-1;
    void setSDA(int n){sda=n;}
    void setSCL(int n){scl=n;}
    void begin(){assert(sda==4 && scl==5);}
    void beginTransmission(int a){address=a;}
    int endTransmission(){return address==0x3d ? 0 : 1;}
} Wire;
