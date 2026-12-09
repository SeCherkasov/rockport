#include "game/frontend/scripts/fereflist.h"
#include "game/frontend/scripts/fekeytrack.h"

#include "core/opaque.h"

namespace nfs::math {
void SampleTrack_5b9d10(void* track, int time, void* output);
}

namespace nfs::frontend {
void FEInterpNone(void* track, int time, void* output);

// Native 5BDDA0: the interpolation kind selects the existing sampler.
void FEKeyTrack::Sample(FEKeyTrack* self, int time, void* output) {
    const auto* track = static_cast<volatile FEKeyTrack*>(self);
    switch (track->field_2) {
    case 0:
        FEInterpNone(self, time, output);
        return;
    case 1:
    case 3:
        math::SampleTrack_5b9d10(self, time, output);
        return;
    default:
        return;
    }
}

// Native 5BDDD0: sample first, then inspect the callback's current list.
void FEKeyTrack::SampleUntilFinished(FEKeyTrack* self, int time, void* output) {
    auto* track = static_cast<volatile FEKeyTrack*>(self);
    if ((track->field_3 & 0x80u) != 0) {
        return;
    }
    Sample(self, time, output);
    void* key;
    if (track->field_2c != 0) {
        key = FERefList::ResolveHead(
            static_cast<FERefList*>(track->field_30));
    } else {
        key = track->field_30;
    }
    unsigned count = 0;
    while (key != nullptr) {
        key = Opaque(*reinterpret_cast<void* volatile*>(
            static_cast<unsigned char*>(key) + 4));
        ++count;
    }
    if (count == 0) {
        track->field_3 = track->field_3 | 0x80u;
    }
}

}  // namespace nfs::frontend
