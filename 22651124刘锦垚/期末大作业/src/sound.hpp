#pragma once
#include "dispatch.hpp"
#include <cstdint>
#include <memory>

// 只合成机械音效。实时播放与录制共用同一段采样代码。
class EngineSound {
    std::uint32_t seed=7146;
    float bass=0,air=0,slow=0,phase=0,horn=0,beat=0,rail=0;
    float speed=0,level=0,brake=0,steam=0;
    float previous=0;
    int waveCount=0;
public:
    static constexpr int rate=24000;
    void render(const Dispatch& g,std::int16_t* buffer,int count,bool mute=false);
};

class SoundDevice {
    struct Device;
    std::unique_ptr<Device> device;
public:
    SoundDevice();
    ~SoundDevice();
    void update(const Dispatch& g,bool mute);
    bool available() const;
};
