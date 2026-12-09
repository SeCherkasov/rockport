#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// Speech::SpeechFlow, as its methods read it. Offsets are from the bodies
// at 0x006FE610, 0x00700680 and the methods of the flows built on it
// (tables 0x008B1EBC, 0x008B1EE0, 0x008B1F28, 0x008B1F4C, 0x008B2598);
// the size is not known (no constructor read).
struct Speech_SpeechFlow {
    // Literal native profiles; virtual transition dispatch remains polymorphic.
    static void NFS_THISCALL ChangeStateTo(void* self, int state);
    static void NFS_THISCALL Stop(void* self);
    static void NFS_THISCALL OnCopRemoved(Speech_SpeechFlow*, unsigned);
    static void NFS_THISCALL OnCopAdded(Speech_SpeechFlow*, unsigned);

    static void NFS_THISCALL RestoreBaseTable(Speech_SpeechFlow* self);
    static Speech_SpeechFlow* NFS_THISCALL DeleteBase(Speech_SpeechFlow* self, unsigned flags);

    unsigned table;
    int currentState;
    int previousState;
    unsigned field_c;
};
static_assert(offsetof(Speech_SpeechFlow, currentState) == 0x4);
static_assert(offsetof(Speech_SpeechFlow, previousState) == 0x8);
static_assert(offsetof(Speech_SpeechFlow, field_c) == 0xc);

}  // namespace nfs::audio
