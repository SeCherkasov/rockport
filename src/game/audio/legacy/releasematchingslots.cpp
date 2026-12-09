#include "game/time/published_clock_ticks.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/soundai.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Remove_701010(void* self, void* listener);
}  // namespace nfs::audio
namespace nfs::stl {
}  // namespace nfs::stl



// ReleaseMatchingSlots, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00704D50. Slot six of vtable 0x008B24A8. The notice carries at +4 the
// thing that is going away, and this drops every reference the object still
// holds to it. The first call is a lookup on the departing thing itself, and
// what it answers is handed to the object's own base sub-object at -0x38 --
// the negative offset is not a mistake but the shape of the multiple
// inheritance the original compiled.
//
// The two slots at +0xF8 and +0xFC are cleared in order, and the second
// clearing reads the state word the first one wrote: that is why the test
// against three stands before the store and not after it.
void NFS_THISCALL ReleaseMatchingSlots_704d50(void* self, void* notice) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    // `this` is the listener base at +0x38 of the speech AI.
    auto* const soundAI = reinterpret_cast<SoundAI*>(base - 0x38);
    void* const subject = At<void*>(notice, 0x04);

    void* const found = ::nfs::CodeAt<void* NFS_THISCALL(void*, void*)>(0x005d59f0u)(subject,
                    ::nfs::OpaqueAt<unsigned char>(CodeAddress(0x004040e0)));
    if (found != nullptr) {
        ::nfs::Named<void NFS_THISCALL(void*, void*)>(&::nfs::audio::Remove_701010)(base - 0x38,
                                                                  found);
    }

    void* const first = soundAI->field_130;
    if (first != nullptr && At<void*>(first, 0x04) == subject) {
        soundAI->field_130 = nullptr;
        soundAI->field_228 = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
        soundAI->field_1d4 = (soundAI->field_134 != nullptr) + 2;
    }

    void* const second = soundAI->field_134;
    if (second != nullptr && At<void*>(second, 0x04) == subject) {
        const bool wasThird = soundAI->field_1d4 == 3;
        soundAI->field_134 = nullptr;
        if (wasThird && soundAI->field_130 == nullptr) {
            soundAI->field_1d4 = 2;
        }
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00704d50, nfs::audio::ReleaseMatchingSlots_704d50);
NFS_DIAGNOSTIC_CODE(0x00704d50, nfs::audio::ReleaseMatchingSlots_704d50);
