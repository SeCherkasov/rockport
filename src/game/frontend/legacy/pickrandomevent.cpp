#include "game/race/status/race_publication.h"
#include "game/memory/runtime_memory.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned char Allowed_576a20(unsigned key);
unsigned char Any_576790(unsigned mask, unsigned key, unsigned third);
void* NFS_THISCALL SlotAt_5dc930(void* self, unsigned index);
}  // namespace nfs::frontend
namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math
namespace nfs::sweep09 {
unsigned NFS_THISCALL SumFields04(void* self);
}  // namespace nfs::sweep09



// 0x00512F90, 261 bytes, `ret 0x4` over one stack word and nothing in ecx:
// 0x00512F9D writes ecx before anything reads it, so the word at [esp+0x1C]
// is the only argument and the convention is stdcall. Its single caller is
// 0x00535970.
//
// The word is in and out both. Going in it is the race type wanted, with 0xB
// standing for "any of the three" (0x00513017); coming out it is the race type
// of whatever was picked (0x0051307F). The answer in eax is that entry's tag.
//
// The manager is the one at 0x0091E004. Its entry count comes from 0x005DC920
// and an array of that many words is taken off 0x00652AD0 -- a five-byte relay
// whose far end reads one word off the stack, which is why the call site here
// pushes and then clears with `add esp,0x4`.
//
// The filter is three tests in order, each one ending the round on false:
// 0x005FD160 with a 1, then 0x00576A20 on the entry's tag, then 0x00576790
// with a 7, the tag and a zero -- the three words are pushed out of order at
// 0x00512FFB, 0x00513004 and 0x00513005, so the zero is the last of them.
//
// The type test is the last. With 0xB asked for, the original asks the entry
// for its type three separate times -- 0x0051301E, 0x0051302A, 0x00513035 --
// and takes it when the answer is 1, or 0, or 2; those three calls are written
// out as three calls here, because that is what they are. Anything else asks
// once and compares.
//
// The pick is 0x0045DA30 over the number accepted, with no guard on that
// number being zero: `push edi; call` at 0x0051305D whatever edi holds, and
// then the slot is read out of the array all the same. The array is handed
// back through 0x00652B10, the free at the other end of the same pair, and the
// tag taken before that is what comes out.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005DC920 and 0x005DC930: how many entries the manager holds and the one at
// an index. Replaced by nfs::sweep09::SumFields04 and
// nfs::frontend::SlotAt_5dc930, hence CodeAt.
using CountFn = unsigned NFS_THISCALL(void* manager);
using SlotFn = void* NFS_THISCALL(void* manager, unsigned index);

// 0x005FD160: thiscall, `ret 0x4`, answers in al. Not ours.

// 0x005FAB40: the entry's tag. thiscall, bare `ret`. Not ours.

// 0x00576A20 and 0x00576790: replaced by nfs::frontend::Allowed_576a20 and
// Any_576790, hence CodeAt. Both cdecl, both bare `ret`.
using AllowedFn = unsigned char(unsigned key);
using AnyFn = unsigned char(unsigned mask, unsigned key, unsigned third);

// 0x005FAA20: the entry's race type. thiscall, bare `ret`. Replaced by
// nfs::frontend::RaceTypeId_5faa20, hence CodeAt.

// 0x00652AD0 and 0x00652B10: the five-byte relays in front of the allocator
// and the free. Both reached cdecl with one word, the way the original
// reaches them. Replaced by ::nfs::memory::runtime::Allocate and Relay_652b10, hence
// CodeAt.

// 0x0045DA30: replaced by nfs::math::RandomBelow, hence CodeAt.
using PickFn = unsigned(unsigned bound);

constexpr int kAnyRaceType = 0xb;

}  // namespace

void* NFS_STDCALL UIOnlineGameSessionSearch_pick_random_event(int* type) {
    void* const manager = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
    const unsigned count = ::nfs::Named<CountFn>(&::nfs::sweep09::SumFields04)(manager);
    void** const accepted = static_cast<void**>(
        ::nfs::memory::runtime::Allocate(count * 4u));

    unsigned taken = 0u;
    for (unsigned index = 0u; index < count; ++index) {
        void* const entry =
            ::nfs::Named<SlotFn>(&::nfs::frontend::SlotAt_5dc930)(manager, index);
        if (static_cast<char>(::nfs::race::RaceParameters::IsAvailable(entry, static_cast<int>(1))) == 0) {
            continue;
        }
        if (::nfs::Named<AllowedFn>(&::nfs::frontend::Allowed_576a20)(reinterpret_cast<unsigned>(
                reinterpret_cast<void*>(reinterpret_cast<const ::nfs::race::RaceParameters*>(entry)->EventHash()))) == 0) {
            continue;
        }
        if (::nfs::Named<AnyFn>(&::nfs::frontend::Any_576790)(
                7u,
                reinterpret_cast<unsigned>(
                    reinterpret_cast<void*>(reinterpret_cast<const ::nfs::race::RaceParameters*>(entry)->EventHash())),
                0u) == 0) {
            continue;
        }

        bool wanted;
        if (*type == kAnyRaceType) {
            wanted = static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(entry)->RaceType()) == 1 ||
                     static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(entry)->RaceType()) == 0 ||
                     static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(entry)->RaceType()) == 2;
        } else {
            wanted = *type == static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(entry)->RaceType());
        }
        if (!wanted) {
            continue;
        }

        accepted[taken] = entry;
        ++taken;
    }

    const unsigned chosen = ::nfs::Named<PickFn>(&::nfs::math::RandomBelow)(taken);
    void* const tag =
        reinterpret_cast<void*>(reinterpret_cast<const ::nfs::race::RaceParameters*>(accepted[chosen])->EventHash());
    *type = static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(accepted[chosen])->RaceType());
    ::nfs::memory::runtime::Release(accepted);
    return tag;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00512f90, nfs::frontend::UIOnlineGameSessionSearch_pick_random_event);
NFS_DIAGNOSTIC_CODE(0x00512f90, nfs::frontend::UIOnlineGameSessionSearch_pick_random_event);
