#pragma once

namespace nfs::init {

// Owns frame admission, clock publications and the idle render poll.
// Each state word retains its existing separately relocated storage label.
class GameFramePump {
public:
    // Native 64A7C0: skipped frames return the decremented holdoff word;
    // rendered frames retain the final ticker's low DWORD through the tail.
    static unsigned Present();
    // Native 64AB60: the paused path replaces only incoming AL.
    static unsigned PollIdle();

private:
    static unsigned ServiceIdle(unsigned incomingEax);
    static unsigned CommitFrame(unsigned finishedAt);
    static unsigned FixupIdle();
};

}  // namespace nfs::init
