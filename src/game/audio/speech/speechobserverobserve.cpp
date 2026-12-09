#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/containers/linked_list.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/speech/speech_observer.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// Speech_Observer_Observe, zSpeech.obj.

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

// 0x007131C0. One sample kept per key on the ring the object holds at +0x18.
// If the key is already on it the entry is refreshed in place and its float at
// +0x10 is raised to the larger of the two -- a tie keeps what was there, and
// so does a comparison that has no answer. Otherwise a new entry is built from
// four words on the stack and spliced in at the head.
//
// Three states of the object 0x00993CC8 leads to turn the whole thing off, and
// the last thing done on either path is to remember the key at +0x24.
void NFS_THISCALL Speech_Observer_Observe(void* self, int key, int extra,
                                        float value) {
    auto* const observer = static_cast<::nfs::audio::Speech_Observer*>(self);
    void* const owner = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (At<void*>(owner, 0x130) == nullptr) {
        return;
    }
    const int state = At<int>(owner, 0x138);
    if (state == 1 || state == 0x3e7) {
        return;
    }

    unsigned char* found = nullptr;
    unsigned char* node = At<unsigned char*>(observer->field_18, 0x00);
    while (node != observer->field_18) {
        if (At<int>(node, 0x08) == key) {
            At<unsigned>(node, 0x0c) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
            At<int>(node, 0x14) = extra;
            const float held = At<float>(node, 0x10);
            At<float>(node, 0x10) = value > held ? value : held;
            found = node;
        }
        node = At<unsigned char*>(node, 0x00);
    }

    if (found == nullptr) {
        unsigned char sample[0x10];
        At<int>(sample, 0x00) = key;
        At<unsigned>(sample, 0x04) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
        ::nfs::StoreWord(sample, 0x08, value);
        At<int>(sample, 0x0c) = extra;

        unsigned char* const ring = observer->field_18;
        unsigned char* const made =
            static_cast<unsigned char*>(
                ::nfs::containers::NodeList::CreateWordNode(
                    4u, ring, At<void*>(ring, 0x04), sample));
        ::nfs::CodeAt<void NFS_THISCALL(void*, int)>(0x0070f970u)(
            static_cast<unsigned char*>(self) + 0x14, 1);
        At<unsigned char*>(ring, 0x04) = made;
        At<unsigned char*>(At<void*>(made, 0x04), 0x00) = made;
    }
    observer->field_24 = key;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007131c0, nfs::audio::Speech_Observer_Observe);
NFS_DIAGNOSTIC_CODE(0x007131c0, nfs::audio::Speech_Observer_Observe);
