#pragma once
// Host audio delivery: the SDL device belongs to the desktop, while clock
// bridging, resampling, the bounded ring and stall concealment come from the
// pinned recomp-audio-core. Game Boy APU synthesis stays in the machine.
#include <recomp_audio.h>
#include <SDL.h>
#include <cstdint>
#include <span>

class DesktopAudio {
public:
    // Native machine PCM: interleaved signed 16-bit stereo at this rate.
    static constexpr int source_rate=48000,channels=2;
    DesktopAudio()=default;
    ~DesktopAudio();
    DesktopAudio(const DesktopAudio&)=delete;
    DesktopAudio& operator=(const DesktopAudio&)=delete;
    // Opens the default output device. Returns false when no device is
    // available (SDL_GetError holds the reason); throws when the shared
    // bridge refuses the device format.
    bool open();
    explicit operator bool() const {return device_!=0;}
    void push(std::span<const int16_t> interleaved);
    // Discards queued and history audio, e.g. after a load, rewind or menu.
    void reset();
    int device_rate() const {return rate_;}
    rab_stats stats() const;
private:
    static void pull(void*,Uint8*,int);
    SDL_AudioDeviceID device_=0;
    recomp_audio* bridge_=nullptr;
    int rate_=0;
};
