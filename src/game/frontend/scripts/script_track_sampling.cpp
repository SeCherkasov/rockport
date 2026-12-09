#include "game/frontend/scripts/fescript.h"

#include "game/frontend/scripts/fekeytrack.h"

namespace nfs::math {
void SampleTrack_5b9d10(void* track, int time, void* output);
}

namespace nfs::frontend {
void FEInterpNone(void* track, int time, void* output);

namespace {
FEKeyTrack* TrackAt(FEScript* self, unsigned offset) {
    auto* script = static_cast<volatile FEScript*>(self);
    return reinterpret_cast<FEKeyTrack*>(
        static_cast<unsigned char*>(script->tracks) + offset);
}

signed char OutputSlot(const FEKeyTrack* track) {
    return *reinterpret_cast<const volatile signed char*>(
        reinterpret_cast<const unsigned char*>(track) + 7);
}

void* ObjectOutput(FEObject* target, signed char slot) {
    auto* object = reinterpret_cast<unsigned char*>(target);
    auto* values = *reinterpret_cast<unsigned char* volatile*>(object + 0x2c);
    return values + static_cast<int>(slot) * 4;
}
}

// Native 5BDE50 always interpolates; the output slot is a signed BYTE.
void FEScript::SampleTrack(FEScript* self, unsigned char index, int time,
                          unsigned char* outputs) {
    FEKeyTrack* const track = TrackAt(self, static_cast<unsigned>(index) * 0x38u);
    const auto slot = OutputSlot(track);
    math::SampleTrack_5b9d10(track, time, outputs + static_cast<int>(slot) * 4);
    // The native call uses a separate packet, preserving the incoming words.
    asm volatile("" ::: "memory");
}

// Native 5C07B0 reloads the script's track table on the kind-zero path.
void FEScript::SampleTrackToObject(FEScript* self, unsigned char index,
                                  int time, FEObject* target) {
    const unsigned offset = static_cast<unsigned>(index) * 0x38u;
    FEKeyTrack* track = TrackAt(self, offset);
    const auto* entry = static_cast<volatile FEKeyTrack*>(track);
    switch (entry->field_2) {
    case 0: {
        track = TrackAt(self, offset);
        const auto slot = OutputSlot(track);
        void* const output = ObjectOutput(target, slot);
        FEInterpNone(track, time, output);
        asm volatile("" ::: "memory");
        return;
    }
    case 1:
    case 3: {
        const auto slot = OutputSlot(track);
        void* const output = ObjectOutput(target, slot);
        math::SampleTrack_5b9d10(track, time, output);
        asm volatile("" ::: "memory");
        return;
    }
    default:
        return;
    }
}

}  // namespace nfs::frontend
