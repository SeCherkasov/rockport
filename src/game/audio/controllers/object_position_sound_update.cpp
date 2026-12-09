#if defined(__i386__)
#include "game/audio/controllers/object_position_sound_detail.h"
namespace nfs::audio {
void NFS_THISCALL SFXCTL_3DObjPos_UpdateDoppler(void*, unsigned, unsigned);
using namespace objectpositiondetail;
void ObjectPositionSoundController::Update(const volatile unsigned& elapsedWord) {
    auto* self = this; Hold(self);
    if (self->position == nullptr) {
        At<unsigned>(Output(self), 0x0c) = 0;
        At<int>(Output(self), 0x04) = -1;
        At<unsigned>(Output(self), 0x08) = 0;
        At<int>(Output(self), 0x00) = -1;
        At<unsigned>(Output(self), 0x3c) &= ~1u;
        return;
    }
    At<unsigned>(Output(self), 0x3c) |= 1u;
    At<unsigned>(Output(self), 0x2c) = self->segment;
    Slot<StepFn>(self, 0x34)(self, 0u);
    // Physical caller word is loaded after the callback, before the fresh
    // segment read; the native two-word Doppler packet/RET8 remains real.
    unsigned held = elapsedWord; Hold(held);
    SFXCTL_3DObjPos_UpdateDoppler(self, self->segment, held);
}
}  // namespace nfs::audio

#endif
