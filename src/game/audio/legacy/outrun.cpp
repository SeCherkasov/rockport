#include "game/time/published_clock_ticks.h"
#include "game/memory/pools/fast_memory.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/containers/partition_sort.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

namespace nfs::audio {
bool NFS_THISCALL IsCopSpeechBusy_4bac70(void* self);;
using IsCopSpeechBusy_4bac70Fn = bool NFS_THISCALL(void* self);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::memory {
}  // namespace nfs::memory



namespace nfs::audio {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using PlainFn = void NFS_THISCALL(void* self);
using PushFn = void NFS_THISCALL(void* self, const void* value);

using NextFn = void NFS_THISCALL(void* self, int state);
// The count 0x00712180 is asked to reserve: the eight-byte pursuer entries
// at +0x5C of the sound AI, none while +0x5C is null.
unsigned Pursuers(void* ai) {
    const unsigned first = At<unsigned>(ai, 0x5c);
    if (first == 0u) {
        return 0u;
    }
    return static_cast<unsigned>(
        static_cast<int>(At<unsigned>(ai, 0x60) - first) >> 3);
}

// The part of 0x00714EE0 past its first gathering, with at most one
// pursuer running.
void Pursue(void* self, void* ai, void** first, unsigned count) {
    using FlagFn = bool NFS_THISCALL (void* self);
    using LengthFn = unsigned NFS_THISCALL(void* self);
    using DefaultFn = void*(unsigned size);
    using ReserveFn = void NFS_THISCALL(void* self, unsigned count);
    using FreeFn = void NFS_THISCALL(void* pool, void* block, unsigned size,
                                     const char* tag);
    unsigned char* const tuning =
        static_cast<unsigned char*>(At<void*>(ai, 0x184));
    if (::nfs::CodeAt<LengthFn>(0x00452940u)(tuning + 0x10) == 0u) {
        ::nfs::Named<DefaultFn>(&::nfs::attrib::DefaultValuePtr)(4u);
    }
    const float limit = At<float>(At<void*>(ai, 0x184), 0xac);
    if (first != nullptr) {
        if (count == 1u && ((At<unsigned>(ai, 0x54) >> 5) & 1u) == 0u &&
            At<float>(ai, 0x13c) >= At<float>(At<void*>(ai, 0x184), 0xa8)) {
            Slot<PlainFn>(*first, 0xc8)(*first);
            Slot<NextFn>(self, 0xc)(self, 0x14d);
            return;
        }
        if (count != 0u) {
            Slot<NextFn>(self, 0xc)(self, 0x14d);
            return;
        }
    }
    const long double elapsed =
        static_cast<long double>(NFS_OBJ(publishedWorldClockTicks) -
                                 At<int>(ai, 0x218)) *
        NFS_OBJ(sharedQuarterMillisecond);
    if (!(elapsed >= limit)) {
        Slot<NextFn>(self, 0xc)(self, 0x14d);
        return;
    }
    unsigned active[5] = {NFS_AT(rdata_008B264C, 0xc), 0u, 0u, 0u, 0u};
    ::nfs::CodeAt<ReserveFn>(0x00712180u)(&active[1], Pursuers(ai));
    for (unsigned char* entry = At<unsigned char*>(ai, 0x5c);
         entry != At<unsigned char*>(ai, 0x60); entry += 8) {
        void* pursuer = At<void*>(entry, 0x4);
        if (Slot<FlagFn>(pursuer, 0x60)(pursuer) != 0) {
            ::nfs::CodeAt<PushFn>(0x00713750u)(&active[1], &pursuer);
        }
    }
    void** const lead = reinterpret_cast<void**>(active[2]);
    if (lead != nullptr) {
        void** const last = reinterpret_cast<void**>(active[3]);
        const int size = static_cast<int>(active[3] - active[2]) >> 2;
        if (size != 0) {
            if (static_cast<unsigned>(size) > 1u) {
                nfs::containers::PartitionSort::SortPursuitWords(lead, last, size);
            }
            void* const cop = *lead;
            if (Slot<FlagFn>(cop, 0x1a0)(cop) != 0) {
                void* const chaser = At<void*>(ai, 0xe0);
                Slot<PlainFn>(chaser, 0xd4)(chaser);
            } else {
                Slot<PlainFn>(cop, 0xd4)(cop);
                void* const chaser = At<void*>(ai, 0xe0);
                if (chaser != nullptr &&
                    Slot<FlagFn>(chaser, 0x70)(chaser) != 0 &&
                    Slot<FlagFn>(At<void*>(ai, 0xe0), 0x60)(
                        At<void*>(ai, 0xe0)) != 0) {
                    void* const again = At<void*>(ai, 0xe0);
                    Slot<PlainFn>(again, 0x118)(again);
                    void* const third = At<void*>(ai, 0xe0);
                    Slot<PlainFn>(third, 0x8c)(third);
                }
            }
        }
    }
    Slot<NextFn>(self, 0xc)(self, 3);
    if (lead != nullptr) {
        const unsigned bytes = static_cast<unsigned>(
            static_cast<int>(active[4] - active[2]) >> 2) * 4u;
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, lead, bytes, nullptr);
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00714EE0, 874 bytes (Speech::StrategyFlow::Outrun in the reference
// map). thiscall, bare `ret`; our slot +0x0C takes the next state. Outside
// the sound AI's states 0 and 1 (+0x1D4) it is 999; nothing happens
// without a cop at +0xDC or while the speech manager (0x00992230) has bit
// 3 of +0x28 set or its channel at +0x2C quiet (0x004BAC70).
//
// The pursuers at +0x5C whose slots +0x60 and +0x70 both answer are
// gathered into a local word vector. More than one gives 0x14D. The
// attribute length at +0x10 of the AI's +0x184 is asked (0x00452940, the
// default area taken when it is zero), and +0xAC there is the limit. One
// gathered with bit 5 of the AI's +0x54 clear and its +0x13C not below
// +0xA8 has slot +0xC8 run and gives 0x14D; any other nonzero count gives
// 0x14D. With none, 0x14D also follows while the seconds since the AI's
// +0x218 are below the limit (mask 0x01). Past it, the pursuers whose
// slot +0x60 answers are gathered again and, with more than one, sorted
// (0x0070FEB0); the first one either hands slot +0xD4 to the cop at +0xE0
// (its slot +0x1A0 answering) or runs +0xD4 itself, and then the cop at
// +0xE0, when its slots +0x70 and +0x60 answer, runs +0x118 and +0x8C. The
// state is then 3. Both vectors go back to the pool at 0x00925B30 by hand.
void NFS_THISCALL Outrun_714ee0(void* self) {
    using FlagFn = unsigned char NFS_THISCALL(void* self);
    using ReserveFn = void NFS_THISCALL(void* self, unsigned count);
    using FreeFn = void NFS_THISCALL(void* pool, void* block, unsigned size,
                                     const char* tag);
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    const int state = At<int>(ai, 0x1d4);
    if (state != 1 && state != 0) {
        Slot<NextFn>(self, 0xc)(self, 999);
        return;
    }
    if (At<void*>(ai, 0xdc) == nullptr) {
        return;
    }
    void* const speech = NFS_OBJ(bss_00992230);
    if (speech != nullptr) {
        if (((At<unsigned>(speech, 0x28) >> 3) & 1u) != 0u) {
            return;
        }
        if (::nfs::Named<::nfs::audio::IsCopSpeechBusy_4bac70Fn>(&::nfs::audio::IsCopSpeechBusy_4bac70)(
                static_cast<unsigned char*>(At<void*>(speech, 0x2c)) + 4) ==
            0) {
            return;
        }
    }
    void* const pool = reinterpret_cast<void*>(NFS_AT(fastMemoryPool));
    // +0x00 the vtable, +0x08 first, +0x0C last, +0x10 end; the helpers
    // take the body at +0x04, which the original leaves unwritten.
    unsigned running[5] = {NFS_AT(rdata_008B264C, 0xc), 0u, 0u, 0u, 0u};
    ::nfs::CodeAt<ReserveFn>(0x00712180u)(&running[1], Pursuers(ai));
    for (unsigned char* entry = At<unsigned char*>(ai, 0x5c);
         entry != At<unsigned char*>(ai, 0x60); entry += 8) {
        void* pursuer = At<void*>(entry, 0x4);
        if (Slot<FlagFn>(pursuer, 0x60)(pursuer) != 0 &&
            Slot<FlagFn>(pursuer, 0x70)(pursuer) != 0) {
            ::nfs::CodeAt<PushFn>(0x00713750u)(&running[1], &pursuer);
        }
    }
    void** const first = reinterpret_cast<void**>(running[2]);
    const unsigned count =
        first != nullptr ? static_cast<unsigned>(
                               static_cast<int>(running[3] - running[2]) >> 2)
                         : 0u;
    if (first != nullptr && count > 1u) {
        Slot<NextFn>(self, 0xc)(self, 0x14d);
    } else {
        Pursue(self, ai, first, count);
    }
    if (first != nullptr) {
        const unsigned bytes = static_cast<unsigned>(
            (static_cast<int>(running[4] - running[2]) >> 2) << 2);
        ::nfs::memory::FastMemFree(static_cast<::nfs::memory::FastMem*>(pool), first, bytes, nullptr);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00714ee0, nfs::audio::Outrun_714ee0);
NFS_DIAGNOSTIC_CODE(0x00714ee0, nfs::audio::Outrun_714ee0);
