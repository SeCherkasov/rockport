#pragma once

#include <cstdint>

namespace nfs::audio {
// StepPastMarkers830260 tests only the low sample word for its zero marker.
constexpr bool NativeMusicPartMarker(unsigned word){return (word&0xffffu)==0;}
struct NativeMusicPartEntry {
    unsigned node=~0u;
    unsigned segment=0;
};
// Resource preparation only describes a marker. The playback owner stages its
// sample boundary, then activates it when the live output cursor reaches it.
class NativeMusicPartPublication {
public:
    void Request(unsigned event,NativeMusicPartEntry entry) {
        event_=event;entry_=entry;queued_=entered_=announced_=false;boundary_=0;
    }
    void QueueMarker(unsigned event,unsigned segment,std::uint64_t submittedFrames) {
        if(requested(event) && !queued_ && segment==entry_.segment) {
            boundary_=submittedFrames;queued_=true;
            if(boundary_==0)entered_=true;
        }
    }
    bool NeedsProgress()const{return queued_ && !entered_ && !announced_;}
    void Advance(std::uint64_t consumedFrames) {
        if(queued_ && consumedFrames>=boundary_)entered_=true;
    }
    bool Take() {
        if(!entered_ || announced_)return false;
        announced_=true;return true;
    }
    void Reset(){*this={};}
private:
    bool requested(unsigned event)const{return event_!=0 && event==event_ && entry_.node!=~0u;}
    unsigned event_=0;
    NativeMusicPartEntry entry_{};
    std::uint64_t boundary_=0;
    bool queued_=false,entered_=false,announced_=false;
};
}
