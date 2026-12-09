#include "game/frontend/online/onlineracer.h"

namespace nfs::frontend {
void OnlineRacer::ArmModeTwoTimers() {
    auto& fields = *static_cast<volatile OnlineRacer*>(this);
    fields.modeTwoTimerB = 0x13880;
    fields.modeTwoTimerA = 0x5dc0;
    fields.modeTwoClockWord = 0;
}

void OnlineRacer::SetSessionModeAndTag(ModeArguments& arguments) {
    auto& fields = *static_cast<volatile OnlineRacer*>(this);
    const int current = fields.sessionMode;
    if (current != 4 && current != 6 && current != 0 && current != 5) {
        const int requested = arguments.mode;
        if (requested != current) {
            fields.sessionMode = requested;
            if (requested == 2) {
                ArmModeTwoTimers();
            }
        }
    }
    // The original second formal may alias the mode/timer stores above.
    fields.modeTag = arguments.tag;
}
}  // namespace nfs::frontend
