#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include "sound.hpp"

void EngineSound::render(const Dispatch& g,std::int16_t* buffer,int count,bool mute) {
    constexpr float dt=1.f/rate,tau=2*pi;
    bool active=g.mode==Mode::Title || g.mode==Mode::Driving || g.mode==Mode::Unloading;
    float target=mute || g.pause || g.help || !active?0.f:g.mode==Mode::Title?.41f:1.f;
    bool doors=g.mode==Mode::Unloading && (g.delivery<.71f || (g.delivery>2.68f && g.delivery<3.45f));
    float whistle=g.whistle;
    // 每次鸣笛的起音由事件触发，防止缓冲区边界出现相位跳变。
    if(whistle>previous+.15f) waveCount=int(rate*1.12f);
    previous=whistle;
    for(int i=0;i<count;i++) {
        level+=.011f*(target-level);speed+=.003f*(g.speed-speed);
        brake+=.002f*((g.braking && g.speed>.1f?1.f:0.f)-brake);
        steam+=.002f*((g.powering || g.mode==Mode::Title?1.f:.39f)-steam);
        seed=seed*1664525u+1013904223u;
        float noise=float(seed>>8)/8388608.f-1;
        bass+=.064f*(noise-bass);
        slow+=.021f*(bass-slow);
        air+=.45f*(noise-air);
        float v=std::min(1.f,speed/15.f);
        beat+=speed*dt/(tau*.835f/4.f);
        rail+=speed*dt/6.4f;
        beat-=std::floor(beat);rail-=std::floor(rail);
        float pulse=std::exp(-7.6f*beat)*std::min(1.f,beat*40);
        float joint=std::exp(-67*rail)+.71f*std::exp(-67*std::abs(rail-.132f));
        phase+=dt*(64+speed*3.3f);
        phase-=std::floor(phase);
        float roll=(bass-slow)*(.57f*v+.072f)+v*.041f*std::sin(tau*phase);
        float chuff=pulse*steam*std::min(1.f,speed*.94f)*(.46f*air+.79f*bass);
        float clank=joint*v*(.29f*air+.34f*std::sin(tau*phase*2));
        float sample=roll+chuff+clank+air*(.013f+brake*.133f+(doors?.086f:0));
        if(waveCount>0) {
            float t=1.12f-waveCount*dt;
            horn+=dt*(385.f-44.f*std::exp(-17*t)+3.2f*std::sin(t*29)-23*smooth(.79f,1.12f,t));
            horn-=std::floor(horn);
            float shape=smooth(0,.09f,t)*(1-smooth(.68f,1.12f,t));
            sample+=shape*(.128f*std::sin(tau*horn)+.049f*std::sin(tau*2*horn)+.04f*air);
            --waveCount;
        }
        buffer[i]=std::int16_t(26000*std::clamp(sample*level,-1.f,1.f));
    }
}
struct SoundDevice::Device {
    static constexpr int size=480, buffers=5;
    HWAVEOUT handle=nullptr;
    WAVEHDR headers[buffers]{};
    std::int16_t samples[buffers][size]{};
    EngineSound source;
    int next=0;
    Device() {
        WAVEFORMATEX f{WAVE_FORMAT_PCM,1,EngineSound::rate,2*EngineSound::rate,2,16,0};
        if(waveOutOpen(&handle,WAVE_MAPPER,&f,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) {
            handle=nullptr;return;
        }
        for(int i=0;i<buffers;i++) {
            auto& h=headers[i];h.lpData=reinterpret_cast<LPSTR>(samples[i]);h.dwBufferLength=size*2;
            if(waveOutPrepareHeader(handle,&h,sizeof(h))!=MMSYSERR_NOERROR) {close();return;}
        }
    }
    void close() {
        if(!handle) return;
        waveOutReset(handle);
        for(auto& h:headers) if(h.dwFlags&WHDR_PREPARED) waveOutUnprepareHeader(handle,&h,sizeof(h));
        waveOutClose(handle);handle=nullptr;
    }
    ~Device(){close();}
};
SoundDevice::SoundDevice():device(new Device){}
SoundDevice::~SoundDevice()=default;
bool SoundDevice::available() const {return device->handle!=nullptr;}
void SoundDevice::update(const Dispatch& g,bool mute) {
    auto& d=*device;
    if(!d.handle) return;
    for(int i=0;i<d.buffers;i++) {
        auto& h=d.headers[d.next];
        if(h.dwFlags&WHDR_INQUEUE) break;
        d.source.render(g,d.samples[d.next],d.size,mute);
        if(waveOutWrite(d.handle,&h,sizeof(h))!=MMSYSERR_NOERROR) {d.close();return;}
        d.next=(d.next+1)%d.buffers;
    }
}
