#include "desktop_audio.hpp"
#include <cstring>
#include <stdexcept>
#include <string>

DesktopAudio::~DesktopAudio() {
    // Stop the callback before releasing the bridge it reads.
    if(device_)SDL_CloseAudioDevice(device_);
    recomp_audio_destroy(bridge_);
}
bool DesktopAudio::open() {
    if(device_)return true;
    SDL_AudioSpec want{},got{};
    want.freq=source_rate;want.format=AUDIO_S16SYS;want.channels=channels;want.samples=1024;
    want.callback=pull;want.userdata=this;
    // The device keeps its native rate; the shared bridge resamples to it.
    device_=SDL_OpenAudioDevice(nullptr,0,&want,&got,SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
    if(!device_)return false;
    rab_config config;rab_config_defaults(&config);
    config.delivery_profile=RECOMP_AUDIO_GENESIS;
    config.channels=channels;config.source_rate=source_rate;config.host_rate=got.freq;
    bridge_=recomp_audio_create(&config);
    if(!bridge_) {
        SDL_CloseAudioDevice(device_);device_=0;
        throw std::runtime_error("shared audio bridge refused the "+std::to_string(got.freq)+" Hz output device");
    }
    rate_=got.freq;
    SDL_PauseAudioDevice(device_,0);
    return true;
}
void DesktopAudio::pull(void* user,Uint8* stream,int bytes) {
    auto* self=static_cast<DesktopAudio*>(user);
    recomp_audio_pull(self->bridge_,reinterpret_cast<int16_t*>(stream),bytes/int(sizeof(int16_t)*channels));
}
void DesktopAudio::push(std::span<const int16_t> interleaved) {
    if(!device_||interleaved.size()<channels)return;
    SDL_LockAudioDevice(device_);
    recomp_audio_push(bridge_,interleaved.data(),int(interleaved.size()/channels));
    SDL_UnlockAudioDevice(device_);
}
void DesktopAudio::reset() {
    if(!device_)return;
    SDL_LockAudioDevice(device_);recomp_audio_reset(bridge_);SDL_UnlockAudioDevice(device_);
}
rab_stats DesktopAudio::stats() const {
    rab_stats result{};
    if(!device_)return result;
    SDL_LockAudioDevice(device_);recomp_audio_stats(bridge_,&result);SDL_UnlockAudioDevice(device_);
    return result;
}
