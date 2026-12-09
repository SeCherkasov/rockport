#pragma once
#include <deque>
#include <memory>
#include <string>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#else
#include <SDL2/SDL.h>
#endif
namespace nfs::audio {
class NativePcmOutput {
public:
    ~NativePcmOutput(){Close();}
    bool Open(std::string& error) {
#ifdef _WIN32
        WAVEFORMATEX f{};f.wFormatTag=WAVE_FORMAT_PCM;f.nChannels=2;f.nSamplesPerSec=44100;
        f.wBitsPerSample=16;f.nBlockAlign=4;f.nAvgBytesPerSec=176400;
        if(waveOutOpen(&device_,WAVE_MAPPER,&f,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){error="cannot open native PCM output";return false;}
#else
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)!=0){error=SDL_GetError();return false;}initialized_=true;
        SDL_AudioSpec f{};f.freq=44100;f.format=AUDIO_S16SYS;f.channels=2;f.samples=512;
        device_=SDL_OpenAudioDevice(nullptr,0,&f,nullptr,0);
        if(!device_){error=SDL_GetError();return false;}SDL_PauseAudioDevice(device_,0);
#endif
        return true;
    }
    unsigned Queued() {
#ifdef _WIN32
        while(!blocks_.empty()&&(blocks_.front()->header.dwFlags&WHDR_DONE)){
            waveOutUnprepareHeader(device_,&blocks_.front()->header,sizeof(WAVEHDR));blocks_.pop_front();
        }
        unsigned count=0;for(const auto& b:blocks_)count+=b->header.dwBufferLength;return count/4;
#else
        return device_?SDL_GetQueuedAudioSize(device_)/4:0;
#endif
    }
    bool Submit(std::vector<short> pcm) {
#ifdef _WIN32
        auto b=std::make_unique<Block>();b->pcm=std::move(pcm);b->header.lpData=reinterpret_cast<char*>(b->pcm.data());
        b->header.dwBufferLength=DWORD(b->pcm.size()*2);
        if(waveOutPrepareHeader(device_,&b->header,sizeof(WAVEHDR))!=MMSYSERR_NOERROR)return false;
        if(waveOutWrite(device_,&b->header,sizeof(WAVEHDR))!=MMSYSERR_NOERROR){waveOutUnprepareHeader(device_,&b->header,sizeof(WAVEHDR));return false;}
        blocks_.push_back(std::move(b));return true;
#else
        return device_&&SDL_QueueAudio(device_,pcm.data(),Uint32(pcm.size()*2))==0;
#endif
    }
    void Pause(bool paused) {
#ifdef _WIN32
        if(device_){waveOutReset(device_);for(auto& b:blocks_)waveOutUnprepareHeader(device_,&b->header,sizeof(WAVEHDR));blocks_.clear();if(paused)waveOutPause(device_);else waveOutRestart(device_);}
#else
        if(device_){SDL_PauseAudioDevice(device_,paused?1:0);SDL_ClearQueuedAudio(device_);}
#endif
    }
    void Close() {
#ifdef _WIN32
        if(device_){waveOutReset(device_);for(auto& b:blocks_)waveOutUnprepareHeader(device_,&b->header,sizeof(WAVEHDR));blocks_.clear();waveOutClose(device_);device_=nullptr;}
#else
        if(device_){SDL_ClearQueuedAudio(device_);SDL_CloseAudioDevice(device_);device_=0;}
        if(initialized_){SDL_QuitSubSystem(SDL_INIT_AUDIO);initialized_=false;}
#endif
    }
private:
#ifdef _WIN32
    struct Block {WAVEHDR header{};std::vector<short> pcm;};
    HWAVEOUT device_=nullptr;std::deque<std::unique_ptr<Block>> blocks_;
#else
    SDL_AudioDeviceID device_=0;bool initialized_=false;
#endif
};
}
