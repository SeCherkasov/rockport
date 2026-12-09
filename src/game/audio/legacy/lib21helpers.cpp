#include "game/audio/memory/audio_record_arena.h"
#include "game/thread/semaphore.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/voices/voice_description.h"
#include "game/audio/original_data/objects.h"



// Bodies of EA library unit 21 that have no file of their own yet.

namespace nfs::audio {
// 0x008267DC, 92 bytes. Grows an array to hold `need` elements: below
// it, a zero capacity becomes `need`, any other doubles until it reaches
// it (signed compares); a block of capacity*size bytes comes from the
// arena (0x0081E9E7), the old elements are copied over (0x00819670, old
// capacity*size bytes) and the old block released (0x0081EAE9). cdecl,
// `ret`; the caller 0x00825853 ignores eax.
using Copy8267dcFn = void(void* destination, const void* source,
                          unsigned bytes);

void Grow_8267dc(void** array, int* capacity, int need, int size) {
    const int old = *capacity;
    if (old >= need) {
        return;
    }
    if (old == 0) {
        *capacity = need;
    } else {
        int grown = *capacity;
        do {
            grown <<= 1;
        } while (grown < need);
        *capacity = grown;
    }
    void* const previous = *array;
    void* const block = ::nfs::audio::AudioRecordArena::Allocate(*capacity * size);
    if (previous != nullptr) {
        ::nfs::CodeAt<Copy8267dcFn>(0x00819670u)(
            block, previous, static_cast<unsigned>(old * size));
        ::nfs::audio::AudioRecordArena::Release(
            reinterpret_cast<unsigned>(previous));
    }
    *array = block;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00829260, 46 bytes. Calls slot +0xC of the object at +0x12C (thiscall,
// no arguments), then sets the low 16 bits of +4 and bits 20..24 of +8.
// Answers 0. cdecl, ret.
using Notify829260Fn = void NFS_THISCALL(void* self);

int Reset_829260(void* self) {
    void* const owner = At<void*>(self, 0x12c);
    Slot<Notify829260Fn>(owner, 0xc)(owner);
    const unsigned low = At<unsigned>(self, 0x4) | 0xffffu;
    At<unsigned>(self, 0x8) |= 0x1f00000u;
    At<unsigned>(self, 0x4) = low;
    return 0;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0082A150, 39 bytes. Deleting destructor: closes the handle at +0
// (0x00834DE4, thiscall, `ret`) and, with bit 0 of the flags, hands self to
// the free hook stored at 0x009C298C when there is one (cdecl, one word,
// add esp,0x4 at 0x0082A16D). Answers self. thiscall, ret 0x4.
using Free82a150Fn = void(void* block);

void* NFS_THISCALL Delete_82a150(void* self, unsigned flags) {
    ::nfs::thread::Semaphore::Close(static_cast<::nfs::thread::Semaphore*>(self));
    if ((flags & 1u) != 0) {
        Free82a150Fn* const hook = Global<Free82a150Fn*>(NFS_AT(bss_009C298C));
        if (hook != nullptr) {
            hook(self);
        }
    }
    return self;
}

}  // namespace nfs::audio

namespace nfs::audio {
}  // namespace nfs::audio

NFS_BIND_CODE(0x008267dc, nfs::audio::Grow_8267dc);
NFS_DIAGNOSTIC_CODE(0x008267dc, nfs::audio::Grow_8267dc);
NFS_BIND_CODE(0x00829260, nfs::audio::Reset_829260);
NFS_DIAGNOSTIC_CODE(0x00829260, nfs::audio::Reset_829260);
NFS_BIND_CODE(0x0082a150, nfs::audio::Delete_82a150);
NFS_DIAGNOSTIC_CODE(0x0082a150, nfs::audio::Delete_82a150);
