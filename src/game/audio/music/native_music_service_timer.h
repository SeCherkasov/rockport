#pragma once

#include <cstdint>
#include <bit>

namespace nfs::audio {

// AudioFileDevice::Install (82BCE0/82BD50) registers ServiceTimer82B9B0
// with delay 100 and period 5 on StartupServices' 100 Hz timer.
class NativeMusicServiceTimer {
public:
    void Install(std::uint32_t tick) { Cancel();due_=tick+100u; }
    void Request() { pending_=true;active_=false; }
    // Stopping a path never unregisters/reinstalls its audio owner.
    void Cancel() { pending_=active_=false; }
    bool Active()const{return active_;}
    void Finish(std::uint32_t tick){due_=tick+5u;}
    bool Service(std::uint32_t tick) {
        if(std::bit_cast<std::int32_t>(tick)<std::bit_cast<std::int32_t>(due_))return false;
        // CooperativeTimers::Dispatch reschedules from the serviced clock,
        // rather than catching up missed callbacks after a stalled frame.
        Finish(tick);
        if(pending_){pending_=false;active_=true;}
        return true;
    }
private:
    std::uint32_t due_=100;
    bool pending_=false,active_=false;
};

} // namespace nfs::audio
