#include "view.h"
#include <algorithm>
void View::draw(const Board& b){
    const auto& g=b.graphics; const auto& ram=b.main.ram;
    for(int i=0;i<256;i++)palette[i]=0xff000000u|((g[0x20000+i]&15)*17u<<16)|((g[0x20100+i]&15)*17u<<8)|(g[0x20200+i]&15)*17u;
    for(int y=0;y<256;y++)for(int x=0;x<256;x++){
        const int index=(y>>3)*32+(x>>3);
        int attr=ram[0xe400+index],code=ram[0xe000+index]+((attr&7)<<8);
        int a=code*8+(y&7), bit=7-(x&7);
        int pen=(((g[a+0x4000]>>bit)&1)<<1)|((g[a]>>bit)&1);
        tiles[y*256+x]=palette[128+(attr>>3)*4+pen];
    }
    // Build the expanded tile layer first. Keep HUD glyphs out of synthesized
    // scenery and retain the arcade monitor's pixel aspect in the final raster.
    constexpr int field=532, margin=(field-224)/2;
    std::array<uint32_t,field*256> wide;
    auto original=[&](int x,int y){return tiles[(239-x)*256+y];};
    const auto sky=original(0,10);
    bool outside=(sky&255)>100 && ((sky>>8)&255)>100 && ((sky>>16)&255)<145;
    const bool arena=ram[0xea03]>0 && (ram[0xea02]&15)==4 && ram[0xea03]<=100;
    for(int y=0;y<256;y++){
        auto edgeColor=[&](int edge){
            uint32_t colors[24]; int counts[24]={},used=0,high=0;
            for(int j=0;j<24;j++){
                auto color=original(edge?223-j:j,y);
                int i=0;while(i<used&&colors[i]!=color)++i;
                if(i==used)colors[used++]=color;
                if(++counts[i]>counts[high])high=i;
            }
            return colors[high];
        };
        auto l=edgeColor(0),r=edgeColor(1);
        auto* row=&wide[y*field];
        std::fill_n(row,margin,l);std::fill_n(row+margin+224,margin,r);
        for(int x=0;x<224;x++)row[margin+x]=original(x,y);
        if(outside && y>92 && y<216){
            // This screen's building continues out of frame. Repeat a roof bay;
            // the left edge is open sky and ground.
            for(int i=0;i<margin;i++)row[margin+224+i]=original(208+(i%16),y);
        }
        if(arena && y<64){
            // Dock the two scoreboard blocks, including their labels, exactly once.
            std::fill_n(row,margin+56,0xff000000);std::fill_n(row+margin+168,margin+56,0xff000000);
            for(int x=0;x<56;x++){row[x+6]=original(x,y);row[field-62+x]=original(168+x,y);}
        }
    }
    // Zero parks one object in overscan, even inside an otherwise active pose.
    // Track the occupied object grid, independent of a punch's changing artwork.
    if(!arena)cameraOffset=0;
    else if(lastCameraFrame!=b.frames){
        int left=224,right=-1;
        for(int slot=7;slot<43;++slot){
            const int i=0xea00+slot*4;
            if(!ram[i] || ram[i+3]<96 || ram[i+3]>204)continue;
            const int center=ram[i]-15;
            if(center<0 || center>=224)continue;
            left=std::min(left,center);right=std::max(right,center);
        }
        if(left<=right){
            const int mid=(left+right)/2;
            const int distance=mid-std::clamp(mid,72,152);
            const int target=std::clamp(distance*margin/64,-margin,margin);
            cameraOffset+=std::clamp(target-cameraOffset,-1,1);
        }
    }
    lastCameraFrame=b.frames;
    for(int slot=0;slot<64;slot++){
        int i=0xea00+slot*4,attr=ram[i+2],bank=(attr>>5)&3;
        int offset=0x8000+(2-bank%3)*0x4000,code=ram[i+1]+((attr&16)<<4);
        bool fighter=arena && slot>=7 && slot<43 && ram[i+3]>=96 && ram[i+3]<=204;
        if(!ram[i])continue;
        for(int y=0;y<16;y++)for(int x=0;x<16;x++){
            int yy=int(ram[i+3])-8+x;
            int ox=int(ram[i])-8-y;
            int xx=margin+ox+(fighter?cameraOffset:0);
            if(xx<0||xx>=field||yy<0||yy>=256||(!fighter&&(ox<0||ox>=224)))continue;
            int a=offset+code*16+((attr&128)?15-y:y)+(x>>3)*0x2000,bit=7-(x&7);
            int pen=(((g[a+0xc000]>>bit)&1)<<1)|((g[a]>>bit)&1);
            if(pen)wide[yy*field+xx]=palette[(attr&15)*4+pen];
        }
    }
    // Nearest-neighbour sampling, at the final 1920x1080 raster.
    for(int y=0;y<HEIGHT;++y){
        auto* out=screen.data()+y*WIDTH;
        if(y && y*256/HEIGHT==(y-1)*256/HEIGHT){std::copy_n(out-WIDTH,WIDTH,out);continue;}
        auto* row=wide.data()+(y*256/HEIGHT)*field;
        for(int x=0;x<WIDTH;x++)out[x]=row[x*field/WIDTH];
    }
}
