#pragma once
#include <cstdint>
#include <chrono>
namespace nfs::copy {extern std::int32_t realTimeTicks __asm__("realTimeTicks");}
namespace nfs::time {
struct NativeRealTimePublication {
    float remainder=0;
    int publishedTicks=1,frameTicks=0;
    unsigned frames=0;
};
// 65C6D0: after Present, with PrepareFrameTicks' unscaled elapsed float.
// This also publishes copy::publishedWallClockTicks in 0.25ms units.
void AdvanceNativeRealTime(float frameSeconds);
const NativeRealTimePublication& ReadNativeRealTime();
// A single interval cursor serves ordinary and nested loading presentations.
// An unpresented frame never advances 65C6D0; successful presentation does so
// exactly once. Input/physics retain their separate existing scheduler.
class NativePresentedFrameClock {
public:
    using Stamp=std::chrono::steady_clock::time_point;
    void Anchor(Stamp value){previous_=value;anchored_=true;}
    bool Prepare(Stamp,float simulationStep,float limit,unsigned frame);
    bool Complete();
    void Abort(){pending_=false;}
    float Seconds()const{return seconds_;}
    float RawSeconds()const{return raw_;}
    float Carry()const{return carry_;}
    int Ticks()const{return ticks_;}
private:
    Stamp previous_{};
    bool anchored_=false,pending_=false;
    float carry_=0,seconds_=0,raw_=0;
    int ticks_=0;
};
void AnchorNativePresentedFrames(NativePresentedFrameClock::Stamp);
bool PrepareNativePresentedFrame(float simulationStep);
void CompleteNativePresentedFrame();
void AbortNativePresentedFrame();
float NativeFrameElapsedSeconds();
// NISActivity::Begin6F5750 saves the ordinary limit and sets7; Finish restores
// it. A named CDActionIce camera action alone never acquires this scope.
class NativeNisFrameTimeLimit {
public:
    ~NativeNisFrameTimeLimit(){Finish();}
    void Begin();
    void Finish();
    NativeNisFrameTimeLimit()=default;
    NativeNisFrameTimeLimit(const NativeNisFrameTimeLimit&)=delete;
    NativeNisFrameTimeLimit& operator=(const NativeNisFrameTimeLimit&)=delete;
private:
    float saved_=4;
    bool active_=false;
};
float NativeFrameTimeLimit();
}
