#include "game/memory/pools/fast_memory.h"
#include "game/memory/byte_memory.h"
#include "game/memory/legacy/memory.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/soundai.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
unsigned char NFS_THISCALL Assign_713310(void* self, void* cop);
void NFS_THISCALL Remove_7159d0(void* self, unsigned key);
}  // namespace nfs::audio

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

using KindFn = int NFS_THISCALL(void* self);
using PlainFn = void NFS_THISCALL(void* self);
using PushFn = void NFS_THISCALL(void* self, const void* value);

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

// The words between two pointers, counted as the original does: the byte
// distance shifted right by two as a signed number.
unsigned Words(void* const* first, void* const* last) {
    return static_cast<unsigned>(
        static_cast<int>(reinterpret_cast<const unsigned char*>(last) -
                         reinterpret_cast<const unsigned char*>(first)) >> 2);
}

using FlagFn = unsigned char NFS_THISCALL(void* self);
using KeyFn = unsigned NFS_THISCALL(void* self);
using ReachFn = long double NFS_THISCALL(void* self);
using ReserveFn = void NFS_THISCALL(void* self, unsigned count);
using RemoveFn = void NFS_THISCALL(void* self, unsigned key);
using AssignFn = unsigned char NFS_THISCALL(void* self, void* cop);

}  // namespace

// 0x0071CC80: void thiscall0, RET0. Reconcile pursuit voices by kind,
// retaining the original local buffers and normal-path release policy.
void NFS_THISCALL SoundAI::ShuffleActors(SoundAI* self) {
    if (At<void*>(self, 0x5c) == nullptr || Pursuers(self) == 0u) {
        return;
    }
    unsigned active[5] = {NFS_AT(rdata_008B264C, 0xc), 0u, 0u, 0u, 0u};
    unsigned idle[5] = {NFS_AT(rdata_008B264C, 0xc), 0u, 0u, 0u, 0u};
    self->CollectPursuitLists(active, idle);
    void** last = reinterpret_cast<void**>(active[3]);
    self->RemoveIdlePursuitDuplicates(active, idle, last);
    void** const first = reinterpret_cast<void**>(active[2]);
    if (first != nullptr) {
        self->CullActivePursuitDuplicates(active, first, last);
        self->SelectPursuitSpeaker(active, last);
    }
    ReleasePursuitLists(active, idle);
}

void SoundAI::CollectPursuitLists(unsigned* active, unsigned* idle) {
    ::nfs::CodeAt<ReserveFn>(0x00712180u)(&active[1], Pursuers(this));
    ::nfs::CodeAt<ReserveFn>(0x00712180u)(&idle[1], Pursuers(this));
    for (unsigned char* entry = At<unsigned char*>(this, 0x5c);
         entry != At<unsigned char*>(this, 0x60); entry += 8) {
        void* cop = At<void*>(entry, 0x4);
        if (Slot<FlagFn>(cop, 0x60)(cop) != 0) {
            ::nfs::CodeAt<PushFn>(0x00713750u)(&active[1], &cop);
        } else {
            ::nfs::CodeAt<PushFn>(0x00713750u)(&idle[1], &cop);
        }
    }
}

void SoundAI::RemoveIdlePursuitDuplicates(unsigned* active, unsigned* idle, void** last) {
    for (void** spare = reinterpret_cast<void**>(idle[2]);
         spare != reinterpret_cast<void**>(idle[3]); ++spare) {
        for (void** busy = reinterpret_cast<void**>(active[2]);
             busy != last; ++busy) {
            void* const other = *spare;
            const int kind = Slot<KindFn>(*busy, 0x30)(*busy);
            if (Slot<KindFn>(other, 0x30)(other) == kind) {
                ::nfs::Named<RemoveFn>(&::nfs::audio::Remove_7159d0)(
                    this, Slot<KeyFn>(*spare, 0x28)(*spare));
                break;
            }
        }
    }
}

void SoundAI::CullActivePursuitDuplicates(unsigned* active, void** first, void**& last) {
    if (Words(first, last) > 1u) {
        void** outer = first;
        while (outer != last &&
               Words(reinterpret_cast<void**>(active[2]), last) > 1u) {
            void** const next = outer + 1;
            bool erased = false;
            for (void** inner = next; inner != last; ++inner) {
                void* const other = *inner;
                const int kind = Slot<KindFn>(*outer, 0x30)(*outer);
                if (kind != Slot<KindFn>(other, 0x30)(other)) {
                    continue;
                }
                const unsigned theirs =
                    Slot<KeyFn>(*inner, 0x28)(*inner);
                void* const mine = *outer;
                if (Slot<KeyFn>(mine, 0x28)(mine) == theirs) {
                    continue;
                }
                void* const kept = *inner;
                volatile float reachSlot = static_cast<float>(
                    Slot<ReachFn>(mine, 0x58)(mine));
                const float reach = reachSlot;
                void** gone;
                void* leaving;
                if (Slot<ReachFn>(kept, 0x58)(kept) > reach) {
                    gone = inner;
                    leaving = kept;
                } else {
                    gone = outer;
                    leaving = mine;
                }
                ::nfs::Named<RemoveFn>(&::nfs::audio::Remove_7159d0)(
                    this, Slot<KeyFn>(leaving, 0x28)(leaving));
                const unsigned bytes = Words(gone + 1, last) * 4u;
                ::nfs::memory::Copy(gone, gone + 1, bytes);
                last -= 1;
                active[3] = reinterpret_cast<unsigned>(last);
                erased = true;
                break;
            }
            if (!erased) {
                outer = next;
            }
        }
    }
}

void SoundAI::SelectPursuitSpeaker(unsigned* active, void** last) {
    void** const front = reinterpret_cast<void**>(active[2]);
    if (Words(front, last) != 0u) {
        void* const held = field_dc;
        bool search = true;
        if (held != nullptr && Slot<FlagFn>(held, 0x60)(held) != 0) {
            void* const again = field_dc;
            search = again == nullptr ||
                     Slot<FlagFn>(again, 0x1a0)(again) != 0;
        }
        if (search) {
            for (void** at = front; at != last; ++at) {
                void* const cop = *at;
                if (Slot<FlagFn>(cop, 0x19c)(cop) != 0 &&
                    Slot<FlagFn>(cop, 0x70)(cop) != 0) {
                    const bool engaged = field_138 == 2;
                    field_dc = cop;
                    if (engaged && Slot<FlagFn>(cop, 0x1a0)(cop) == 0) {
                        void* const now = field_dc;
                        Slot<PlainFn>(now, 0x128)(now);
                    }
                    break;
                }
            }
        }
        void* const kept = field_dc;
        if (kept != nullptr && Slot<FlagFn>(kept, 0x60)(kept) == 0) {
            ::nfs::Named<AssignFn>(&::nfs::audio::Assign_713310)(this,
                                                 field_dc);
        }
    }
}

void SoundAI::ReleasePursuitLists(unsigned* active, unsigned* idle) {
    void* const pool = reinterpret_cast<void*>(NFS_AT(fastMemoryPool));
    if (idle[2] != 0u) {
        ::nfs::memory::FastMemFree(
            static_cast<::nfs::memory::FastMem*>(pool), reinterpret_cast<void*>(idle[2]),
            Words(reinterpret_cast<void**>(idle[2]),
                  reinterpret_cast<void**>(idle[4])) * 4u,
            nullptr);
    }
    if (active[2] != 0u) {
        ::nfs::memory::FastMemFree(
            static_cast<::nfs::memory::FastMem*>(pool), reinterpret_cast<void*>(active[2]),
            Words(reinterpret_cast<void**>(active[2]),
                  reinterpret_cast<void**>(active[4])) * 4u,
            nullptr);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0071cc80, nfs::audio::SoundAI::ShuffleActors);
NFS_DIAGNOSTIC_CODE(0x0071cc80, nfs::audio::SoundAI::ShuffleActors);
