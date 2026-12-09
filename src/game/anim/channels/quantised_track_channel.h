#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::anim {
// Shared witnessed cache prefix of the 896048 and 896098 track interfaces.
// The two sampling modes reuse +20 as reset flag or selection identity.
// This prefix does not assert an allocation size or a file layout.
struct __attribute__((may_alias)) QuantisedTrackChannel {
    void** volatile table;
    unsigned volatile unk_04;
    unsigned volatile unk_08;
    void* volatile descriptor;
    int volatile cachedFrame;
    void* volatile values;
    int volatile selectedCount;
    unsigned short* volatile selectedIndices;
    union { int volatile resetPending; const unsigned* volatile selectionIdentity; };

    QuantisedTrackChannel* Initialize(bool grouped);
    static QuantisedTrackChannel* NFS_THISCALL InitializeWords(QuantisedTrackChannel*);
    static QuantisedTrackChannel* NFS_THISCALL InitializeFourWords(QuantisedTrackChannel*);
    static unsigned NFS_THISCALL SampleWords(void*, float, void*, void*);
    static unsigned NFS_THISCALL SampleFourWords(void*, float, void*, void*);
    static unsigned NFS_THISCALL EvaluateWords(void*, void*, float, void*);
    static unsigned NFS_THISCALL EvaluateFourWords(void*, unsigned, float, void*);
    static unsigned NFS_THISCALL EvaluateSelectedWords(void*, float, void*, const unsigned*);
    static unsigned NFS_THISCALL EvaluateSelectedFourWords(void*, float, void*, const unsigned*);
private:
    template<bool Grouped>
    static unsigned EvaluateSelected(void*, float, void*, const unsigned*);
};
static_assert(offsetof(QuantisedTrackChannel, descriptor) == 0x0c);
static_assert(offsetof(QuantisedTrackChannel, cachedFrame) == 0x10);
static_assert(offsetof(QuantisedTrackChannel, values) == 0x14);
static_assert(offsetof(QuantisedTrackChannel, selectedCount) == 0x18);
static_assert(offsetof(QuantisedTrackChannel, selectedIndices) == 0x1c);
static_assert(offsetof(QuantisedTrackChannel, selectionIdentity) == 0x20);
}  // namespace nfs::anim
