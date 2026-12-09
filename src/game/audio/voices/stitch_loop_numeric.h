#pragma once
namespace nfs::audio {
class StitchLoopServices {
public:
    virtual void Update(void* voice, const void* settings) = 0;
    virtual unsigned char Pending(void* voice) = 0;
    virtual void Delete(void* voice) = 0;
    virtual void* Create() = 0;
    virtual void Play(void* voice) = 0;
    virtual ~StitchLoopServices() = default;
};
struct StitchLoopRuntime {
    void* volatile* voices;
    volatile unsigned short* reload;
    volatile unsigned short* remaining;
    StitchLoopServices* services;
};
void UpdateStitchLoop(StitchLoopRuntime&, const void* settings, const volatile float& step);
#if defined(__i386__)
void UpdateStitchLoopLegacy(void* loop, const void* settings, const volatile float& step);
#endif
}
