#pragma once
#include "sound/z80.h"
#include "sound/emu2149.h"
#include <array>
#include <vector>
#include <cstdint>
struct Site {
    void (*run)(cps2recomp::Z80&,const Site&);
    uint16_t next,target,p1,p2,p3,p4;
};
extern const Site maincode[],audiocode[];
struct Board;
struct Processor : cps2recomp::Z80Bus {
    Board& board;
    bool sound;
    std::array<uint8_t,65536> ram{};
    cps2recomp::Z80 cpu;
    bool nmiEnabled=false,nmiLine=false;
    uint64_t fallback=0;
    Processor(Board& b,bool s):board(b),sound(s),cpu(*this){}
    uint8_t Read(uint16_t a) override {return ram[a];}
    void Write(uint16_t a,uint8_t v) override;
    uint8_t In(uint16_t p) override;
    void Out(uint16_t p,uint8_t v) override;
    void advance(uint64_t target);
    void interrupt();
};
struct Board {
    Processor main{*this,false}, audio{*this,true};
    std::vector<uint8_t> graphics;
    PSG* psg[2]{};
    uint8_t controls=255,system=255,latch=0,dac=128;
    unsigned frames=0;
    uint64_t audioClock=0,nmiClock=0;
    int lastSample=0;
    float hp=0;
    bool flip=false;
    Board();
    ~Board();
    void frame(std::vector<int16_t>& samples);
};
