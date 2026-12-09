#pragma once

#include "game/input/native_driving_input.h"
#include "game/car/vehicles/native_driving_vehicle.h"

namespace nfs::input::native {
// InputPlayerDrag has a newly constructed ActionQueue at RaceSession::Start.
// Device polling precedes simulation; its first FetchInput connects the mapping
// only after the engine task has consumed the preceding PlayerControls record.
class NativeDragInput {
public:
    void PollInput(const DrivingFrame& sample) {
        if(!configured_)return;
        queued_=sample;
        if(const int shift=sample.ShiftCommand())shift_=shift;
    }
    void ClearControls() {
        queued_={};record_={};shift_=0;
    }
    const car::DrivingControls& Record()const{return record_;}
    template<class Fetch> void FetchInput(Fetch&& fetch) {
        car::DrivingControls next{queued_.throttle,queued_.brake,queued_.steering,
            queued_.handbrake,queued_[DrivingAction::Nos].held,shift_};
        // Reuse ShiftBy/direction/brake assistance with the post-dynamics body.
        fetch(queued_,next);
        record_=next;
        shift_=0;
        configured_=true;
    }
private:
    DrivingFrame queued_{};
    car::DrivingControls record_{};
    int shift_=0;
    bool configured_=false;
};
}
