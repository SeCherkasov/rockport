#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/containers/partition_sort.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



// Engage, Forward, Remove, zSpeech.obj.

namespace nfs::audio {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using PushFn = void NFS_THISCALL(void* self, const void* value);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00715250, 346 bytes. thiscall, bare `ret`; called from 0x0071E8A0. With
// the speech system's +0x138 at 1 or 0x29A, bit 5 of +0x4C is cleared.
// Once the seconds since the system's +0x21C are above 0x00890968 (mask
// 0x41, `jne`) with that bit still set, the pursuers (+0x5C, eight-byte
// entries) answering both their slots +0x60 and +0x70 are gathered into a
// local word vector (vtable 0x008B2658, 0x00712180, 0x00713750), sorted
// when more than one (0x0070FEB0, cdecl), and the first of any runs its
// slot +0xD8 and clears the bit. The vector's storage goes back to the
// pool at 0x00925B30 by hand, as the original's inlined destructor does.
void NFS_THISCALL Engage_715250(void* self) {
    using ByteSlotFn = unsigned char NFS_THISCALL(void* self);
    unsigned char* const speech =
        *reinterpret_cast<unsigned char* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    unsigned char* const base = static_cast<unsigned char*>(self);
    const int mode = At<int>(speech, 0x138);
    if ((mode == 1 || mode == 0x29a) && (At<unsigned>(base, 0x4c) & 0x20u)) {
        At<unsigned>(base, 0x4c) &= ~0x20u;
    }
    const int elapsed = *reinterpret_cast<const int*>(NFS_AT(publishedWorldClockTicks)) -
                        At<int>(speech, 0x21c);
    if (!(static_cast<long double>(elapsed) *
              *reinterpret_cast<const float*>(NFS_AT(sharedQuarterMillisecond)) >
          *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero))) ||
        (At<unsigned char>(base, 0x4c) & 0x20u) == 0u) {
        return;
    }
    // +0x00 the vtable, +0x08 first, +0x0C last, +0x10 end; the helpers
    // take the body at +0x04, which the original leaves unwritten.
    unsigned gathered[5] = {NFS_AT(rdata_008B264C, 0xc), 0u, 0u, 0u, 0u};
    void* const body = &gathered[1];
    const unsigned first = At<unsigned>(speech, 0x5c);
    unsigned count = 0u;
    if (first != 0u) {
        count = static_cast<unsigned>(
            static_cast<int>(At<unsigned>(speech, 0x60) - first) >> 3);
    }
    using ReserveFn = void NFS_THISCALL(void* self, unsigned count);
    ::nfs::CodeAt<ReserveFn>(0x00712180u)(body, count);
    for (unsigned char* entry = At<unsigned char*>(speech, 0x5c);
         entry != At<unsigned char*>(speech, 0x60); entry += 8) {
        void* pursuer = At<void*>(entry, 0x4);
        if (Slot<ByteSlotFn>(pursuer, 0x60)(pursuer) != 0 &&
            Slot<ByteSlotFn>(pursuer, 0x70)(pursuer) != 0) {
            ::nfs::CodeAt<PushFn>(0x00713750u)(body, &pursuer);
        }
    }
    void** const words = reinterpret_cast<void**>(gathered[2]);
    if (words != nullptr) {
        const unsigned last = gathered[3];
        const unsigned size = static_cast<unsigned>(
            static_cast<int>(last - gathered[2]) >> 2);
        if (size > 1u) {
            nfs::containers::PartitionSort::SortPursuitWords(words, reinterpret_cast<void*>(last),
                static_cast<int>(size));
        }
        if (size != 0u) {
            void* const leader = words[0];
            using PlainSlotFn = void NFS_THISCALL(void* self);
            Slot<PlainSlotFn>(leader, 0xd8)(leader);
            At<unsigned>(base, 0x4c) &= ~0x20u;
        }
        const unsigned bytes = static_cast<unsigned>(
            (static_cast<int>(gathered[4] - gathered[2]) >> 2) << 2);
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, words, bytes, nullptr);
    }
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x00715250, nfs::audio::Engage_715250);
NFS_DIAGNOSTIC_CODE(0x00715250, nfs::audio::Engage_715250);
