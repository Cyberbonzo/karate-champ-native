#include "view.h"
#include <SDL3/SDL.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <thread>
#include <vector>
#include <cstdlib>
#include <filesystem>
using Clock=std::chrono::steady_clock;
static Board board;
static View view;
static int stick(int x,int y){
    if(std::max(std::abs(x),std::abs(y))<9500)return 0;
    if(std::abs(x)>std::abs(y))return x>0?1:2;
    return y<0?4:8;
}
static void headless(){
    std::vector<int16_t> audio;
    for(int f=0;f<5000;f++){
        board.system=(f>=340&&f<347)?0xfe:(f>=365&&f<372)?0xfb:0xff;
        board.controls=~((f/35)%3==0?17:(f/27)%2?34:0);
        board.frame(audio);
        if(f%50==0) view.draw(board);
    }
    int peaks=0;for(auto a:audio)if(std::abs(a)>200)peaks++;
    fprintf(stdout,"frames=%u audio_active_samples=%d cpu=%04x/%04x fallback_rom=%llu/%llu fallback_ram=%llu/%llu\n",board.frames,peaks,board.main.cpu.pc,board.audio.cpu.pc,(unsigned long long)board.main.cpu.interpreted,(unsigned long long)board.audio.cpu.interpreted,(unsigned long long)board.main.fallback,(unsigned long long)board.audio.fallback);
}
int main(int argc,char**argv){
    if(argc>1&&!strcmp(argv[1],"--verify")){headless();return 0;}
    if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_GAMEPAD)){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
    auto *win=SDL_CreateWindow("Karate Champ",1920,1080,SDL_WINDOW_FULLSCREEN);
    auto *r=win?SDL_CreateRenderer(win,nullptr):nullptr;
    if(!r){fprintf(stderr,"Video: %s\n",SDL_GetError());return 1;}
    SDL_SetRenderLogicalPresentation(r,1920,1080,SDL_LOGICAL_PRESENTATION_LETTERBOX);
    auto *tex=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,WIDTH,HEIGHT);
    SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);
    SDL_AudioSpec spec{SDL_AUDIO_S16,1,48000};
    auto *audio=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
    if(audio)SDL_ResumeAudioStreamDevice(audio);
    SDL_Gamepad* pad=nullptr;
    bool run=true,paused=false,previousStart=false,previousPause=false;
    int coin=0,start=0,delay=0;unsigned frame=0,phase=0;
    auto t0=Clock::now(), interval=t0;
    int outW=0,outH=0;SDL_GetCurrentRenderOutputSize(r,&outW,&outH);
    fprintf(stderr,"video=%s raster=%dx%d output=%dx%d audio=%s\n",SDL_GetCurrentVideoDriver(),WIDTH,HEIGHT,outW,outH,audio?"active":"failed");
    int lastInput=-1, eventsLogged=0;
    std::vector<int16_t> samples;samples.reserve(820);
    while(run){
        SDL_Event ev;while(SDL_PollEvent(&ev)){
            if(ev.type==SDL_EVENT_QUIT)run=false;
            if(ev.type==SDL_EVENT_GAMEPAD_REMOVED&&pad&&SDL_GetGamepadID(pad)==ev.gdevice.which){SDL_CloseGamepad(pad);pad=nullptr;}
        }
        if(!pad && frame%60==0){int count=0;auto ids=SDL_GetGamepads(&count);if(count){pad=SDL_OpenGamepad(ids[0]);if(pad)fprintf(stderr,"gamepad=%s\n",SDL_GetGamepadName(pad));}SDL_free(ids);}
        const bool *k=SDL_GetKeyboardState(nullptr);
        auto btn=[&](SDL_GamepadButton b){return pad&&SDL_GetGamepadButton(pad,b);};
        auto axis=[&](SDL_GamepadAxis a){return pad?int(SDL_GetGamepadAxis(pad,a)):0;};
        int left=stick(axis(SDL_GAMEPAD_AXIS_LEFTX),axis(SDL_GAMEPAD_AXIS_LEFTY));
        int right=stick(axis(SDL_GAMEPAD_AXIS_RIGHTX),axis(SDL_GAMEPAD_AXIS_RIGHTY));
        if(!left)left=stick((int(k[SDL_SCANCODE_D]||btn(SDL_GAMEPAD_BUTTON_DPAD_RIGHT))-int(k[SDL_SCANCODE_A]||btn(SDL_GAMEPAD_BUTTON_DPAD_LEFT)))*32767,
                          (int(k[SDL_SCANCODE_S]||btn(SDL_GAMEPAD_BUTTON_DPAD_DOWN))-int(k[SDL_SCANCODE_W]||btn(SDL_GAMEPAD_BUTTON_DPAD_UP)))*32767);
        if(!right)right=stick((int(k[SDL_SCANCODE_RIGHT]||btn(SDL_GAMEPAD_BUTTON_EAST))-int(k[SDL_SCANCODE_LEFT]||btn(SDL_GAMEPAD_BUTTON_WEST)))*32767,
                             (int(k[SDL_SCANCODE_DOWN]||btn(SDL_GAMEPAD_BUTTON_SOUTH))-int(k[SDL_SCANCODE_UP]||btn(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)))*32767);
        board.controls=~(left|(right<<4));
        bool s=btn(SDL_GAMEPAD_BUTTON_START)||k[SDL_SCANCODE_RETURN],p=btn(SDL_GAMEPAD_BUTTON_NORTH)||btn(SDL_GAMEPAD_BUTTON_BACK)||k[SDL_SCANCODE_P];
        int input=left|(right<<4)|(int(s)<<8)|(int(p)<<9);
        if(input!=lastInput && eventsLogged<80){fprintf(stderr,"input=%03x frame=%u\n",input,frame);lastInput=input;++eventsLogged;}
        if(s&&!previousStart){coin=5;delay=10;}previousStart=s;
        if(p&&!previousPause){paused=!paused;fprintf(stderr,"pause=%d frame=%u\n",int(paused),frame);}previousPause=p;
        if(k[SDL_SCANCODE_ESCAPE])run=false;
        board.system=255;if(coin>0){board.system&=~1;--coin;}if(delay&&!--delay)start=6;if(start){board.system&=~4;--start;}
        // Present at 60 Hz while retaining the timing of the arcade oscillators.
        phase+=6000000;
        if(phase>=60*384*264){phase-=60*384*264;
            if(!paused){samples.clear();board.frame(samples);if(audio&&SDL_GetAudioStreamQueued(audio)<12000)SDL_PutAudioStreamData(audio,samples.data(),samples.size()*2);}
        }
        view.draw(board);SDL_UpdateTexture(tex,nullptr,view.screen.data(),WIDTH*4);SDL_RenderClear(r);SDL_RenderTexture(r,tex,nullptr,nullptr);SDL_RenderPresent(r);
        ++frame;
        if(frame%300==0){auto now=Clock::now();if(frame<=3600)fprintf(stderr,"present_fps=%.2f frame=%u simulation=%u\n",300/std::chrono::duration<double>(now-interval).count(),frame,board.frames);interval=now;}
        auto target=t0+std::chrono::nanoseconds(frame*1000000000ull/60);
        if(Clock::now()>target+std::chrono::nanoseconds(1000000000/60))t0=Clock::now()-std::chrono::nanoseconds(frame*1000000000ull/60);
        else std::this_thread::sleep_until(target);
    }
    if(pad)SDL_CloseGamepad(pad);
    if(audio)SDL_DestroyAudioStream(audio);SDL_DestroyTexture(tex);SDL_DestroyRenderer(r);SDL_DestroyWindow(win);SDL_Quit();
}
