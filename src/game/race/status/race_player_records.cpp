#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_status.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/language/language_services.h"
#include "game/sim/world.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
// Accepted record lookup: thiscall1/RET4, complete pointer reply.
void* NFS_THISCALL FindRecordByPairValue_5e8b20(void*, const void*);
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
unsigned RacerCount(RaceStatus* status) {
    return ReadWord(reinterpret_cast<unsigned>(status) + offsetof(RaceStatus, racerCount));
}
void SetRacerCount(RaceStatus* status, unsigned count) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(status) +
        offsetof(RaceStatus, racerCount)) = count;
}
unsigned PlayerBegin() {
    return ReadWord(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, words)));
}
unsigned PlayerCount() {
    return ReadWord(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, count)));
}
template<class Method> Method* Virtual(void* object, unsigned offset) {
    const unsigned table = ReadWord(reinterpret_cast<unsigned>(object));
    return reinterpret_cast<Method*>(ReadWord(table + offset));
}
}

RacerInfo* RaceStatus::AddPlayerRecordIncoming(
        RaceStatus* status, void* const volatile* incomingPlayer) {
    const unsigned index = RacerCount(status);
    // Native is unchecked and uses wrapping DWORD address arithmetic.
    auto* const info = reinterpret_cast<RacerInfo*>(reinterpret_cast<unsigned>(status) +
        offsetof(RaceStatus, racers) + index * 0x194u);
    SetRacerCount(status, index + 1u);
    info->InitializeIdentity();
    void* const player = *incomingPlayer; // Actual S4 is read after reset.
    auto& fields = *static_cast<volatile RacerInfo*>(info);
    fields.racerHandle = player != nullptr ? ReadWord(reinterpret_cast<unsigned>(player) + 8u) : 0u;
    fields.index = RacerCount(status) - 1u;
    if (sim::SimulationWorld::UserMode() == 1) {
        const unsigned key = RacerCount(status) == 1u ? 0x7b070984u : 0x7b070985u;
        fields.displayName = frontend::FindOrFallback(key);
        return info;
    }
    using Owner = void* NFS_THISCALL(void*);
    using Index = unsigned NFS_THISCALL(void*);
    // Null player is deliberately dereferenced on this native path.
    void* const owner = Virtual<Owner>(player, 0x20)(player);
    const unsigned number = Virtual<Index>(owner, 0x1c)(owner);
    const unsigned profiles = ReadWord(NFS_AT(bss_0091CF90, 0));
    auto* const profile = reinterpret_cast<attrib::UserProfile*>(
        ReadWord(profiles + 0x10u + number * 4u));
    fields.displayName = profile != nullptr
        ? reinterpret_cast<unsigned>(attrib::UserProfile::Name(profile))
        : frontend::FindOrFallback(0xf760eabeu);
    return info;
}
RacerInfo* RaceStatus::AddPlayerRecord(void* player) {
    void* volatile playerHome = player;
    return AddPlayerRecordIncoming(this, &playerHome);
}
RacerInfo* NFS_THISCALL RaceStatus::AddPlayerRecordEntry(RaceStatus*, void*) {
    asm volatile(
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-20\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 20(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P[add]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,16\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\tret $4\n\t"
        : : [add] "i"(&RaceStatus::AddPlayerRecordIncoming));
}

RacerInfo* RaceStatus::FindWinningPlayerInfo(RaceStatus* status) {
    if (PlayerCount() == 0) return nullptr;
    unsigned player = ReadWord(PlayerBegin());
    while (player != 0) {
        using Key = const void* NFS_THISCALL(void*);
        void* const subject = reinterpret_cast<void*>(player);
        const void* const key = Virtual<Key>(subject, 4)(subject);
        auto* const info = static_cast<RacerInfo*>(FindRecordByPairValue_5e8b20(status, key));
        if (info != nullptr) {
            auto& fields = *static_cast<volatile RacerInfo*>(info);
            if (fields.finished != 0 && fields.position == 1) return info;
        }
        // Native normalizes a nullable +8 face before searching by value.
        // Keep DWORD wrap: player FFFFFFF8 maps to search key0.
        const unsigned face = player + 8u;
        const unsigned wanted = face != 0 ? face - 8u : 0u;
        unsigned cursor = PlayerBegin();
        const unsigned count = PlayerCount();
        const unsigned end = cursor + count * 4u;
        while (cursor != end && ReadWord(cursor) != wanted) cursor += 4u;
        if (cursor == end) return nullptr;
        cursor += 4u;
        if (cursor == end) return nullptr;
        player = ReadWord(cursor);
    }
    return nullptr;
}
RacerInfo* NFS_THISCALL RaceStatus::FindWinningPlayerInfoEntry(RaceStatus* status) {
    return FindWinningPlayerInfo(status);
}
}

NFS_BIND_CODE(0x005e8bf0, nfs::race::RaceStatus::AddPlayerRecordEntry);
NFS_DIAGNOSTIC_CODE(0x005e8bf0, nfs::race::RaceStatus::AddPlayerRecordEntry);
NFS_BIND_CODE(0x005eb4e0, nfs::race::RaceStatus::FindWinningPlayerInfoEntry);
NFS_DIAGNOSTIC_CODE(0x005eb4e0, nfs::race::RaceStatus::FindWinningPlayerInfoEntry);
