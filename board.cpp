#include "board.h"
#include <fstream>
#include <stdexcept>
#include <iterator>
#include <algorithm>
using namespace cps2recomp;
Board::Board(){
    std::ifstream input("assets.bin",std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(input)),{});
    if(data.size()!=0xc000+0xe000+0x8000+0x18000+768) throw std::runtime_error("Wrong assets.bin");
    std::copy_n(data.begin(),0xc000,main.ram.begin());
    std::copy_n(data.begin()+0xc000,0xe000,audio.ram.begin());
    graphics.assign(data.begin()+0x1a000,data.end());
    for(auto& chip:psg){chip=PSG_new(1000000,48000);PSG_reset(chip);PSG_setVolumeMode(chip,2);}
    main.cpu.Reset();audio.cpu.Reset();
}
Board::~Board(){for(auto* p:psg)PSG_delete(p);}
void Processor::Write(uint16_t a,uint8_t v){
    if(sound ? (a>=0xe000 && a<0xe300) : (a>=0xc000 && (a<0xe800 || a>=0xea00))) ram[a]=v;
}
uint8_t Processor::In(uint16_t p){
    p&=255;
    if(sound){if(p==6){cpu.SetInterruptLine(false);return board.latch;}return 255;}
    switch(p){
    case 0x80:return 0x1f; // Normal (lowest), free play, upright, demo audio.
    case 0x90:return board.controls;
    case 0x98:return 255;
    case 0xa0:return board.system;
    case 0xa8:board.audio.cpu.Reset();return 0;
    default:return 255;
    }
}
void Processor::Out(uint16_t p,uint8_t v){
    p&=255;
    if(sound){
        if(p<=3) PSG_writeIO(board.psg[p/2],(p&1)^1,v);
        else if(p==4) board.dac=v;
        else if(p==5){nmiEnabled=v&128;if(!nmiEnabled)nmiLine=false;}
    }else if(p==0x81){nmiEnabled=v&1;if(!nmiEnabled)nmiLine=false;}
    else if(p==0x80) board.flip=v&1;
    else if(p==0xa8){board.latch=v;board.audio.cpu.SetInterruptLine(true);}
}
void Processor::interrupt(){if(nmiEnabled&&!nmiLine){nmiLine=true;cpu.Nmi();}}
void Processor::advance(uint64_t target){
    const auto* code=sound?audiocode:maincode;
    const unsigned limit=sound?0xe000:0xc000;
    while(cpu.cycles<target){
        if(auto t=cpu.BeforeInstruction()){cpu.cycles+=t;continue;}
        if(cpu.halted){cpu.cycles=target;break;}
        uint8_t r=cpu.refresh;
        if(cpu.pc<limit){const auto &site=code[cpu.pc];site.run(cpu,site);}
        else{fallback++;cpu.Interpret(cpu.pc);}
        if(sound)cpu.cycles+=1; // sound board adds a wait to opcode fetch.
    }
}
void Board::frame(std::vector<int16_t>& samples){
    // 384 x 264 clocks at 6 MHz, 811.008 samples per board refresh.
    uint64_t start=uint64_t(frames)*384*264;
    auto first=start*48000/6000000, end=(start+384*264)*48000/6000000;
    main.interrupt();
    for(auto t=first;t<end;++t){
        main.advance((t+1)*3000000/48000);
        audio.advance((t+1)*4000000/48000);
        nmiClock+=8000000;
        if(nmiClock>=48000ull*65536){nmiClock-=48000ull*65536;audio.interrupt();}
        int sample=(PSG_calc(psg[0])+PSG_calc(psg[1]))*1.3+(int(dac)-128)*82;
        hp=0.995f*(hp+sample-lastSample);lastSample=sample;
        samples.push_back(std::clamp(int(hp),-32767,32767));
    }
    ++frames;
}
