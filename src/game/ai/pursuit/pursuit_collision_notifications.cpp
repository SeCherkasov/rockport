#include "game/ai/pursuit/aipursuit.h"
#include "game/attrib/original_data/low_rdata.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
void NFS_THISCALL IncValue_5edb50(void* manager, const char* name);

namespace {
using Query = void* NFS_THISCALL(void*);
using Accept = unsigned char NFS_THISCALL(void*, void*);
using Ask = long double NFS_THISCALL(void*, int, float*, void* volatile*);
using Take = void NFS_THISCALL(void*, void*);
using Find = int NFS_THISCALL(void*, void*);
using Notify = void NFS_THISCALL(void*);

// Borrowed virtual prefixes expose only the slots used by these notifications.
struct PursuitTable {
    void* unknown00[15];
    Query* volatile source;
    void* unknown40[14];
    Take* volatile take;
};
struct __attribute__((may_alias)) PursuitView { PursuitTable* volatile table; };
struct SourceTable {
    void* unknown00[3];
    Accept* volatile accept;
    void* unknown10[13];
    Ask* volatile ask;
};
struct __attribute__((may_alias)) SourceView { SourceTable* volatile table; };
struct CopTable { void* unknown00; Query* volatile vehicle; };
struct __attribute__((may_alias)) CopView { CopTable* volatile table; };
struct VehicleTable { void* unknown00[13]; Query* volatile key; };
struct __attribute__((may_alias)) VehicleView { VehicleTable* volatile table; };
struct HelperTable {
    void* unknown00[12];
    Notify* volatile damaged;
    void* unknown34[9];
    Find* volatile find;
};
struct __attribute__((may_alias)) HelperView { HelperTable* volatile table; };
static_assert(offsetof(PursuitTable, source) == 0x3c);
static_assert(offsetof(PursuitTable, take) == 0x78);
static_assert(offsetof(SourceTable, accept) == 0xc);
static_assert(offsetof(SourceTable, ask) == 0x44);
static_assert(offsetof(CopTable, vehicle) == 4);
static_assert(offsetof(VehicleTable, key) == 0x34);
static_assert(offsetof(HelperTable, damaged) == 0x30);
static_assert(offsetof(HelperTable, find) == 0x58);

AIPursuit* Owner(IPursuitPrefix* addressPoint) {
    return reinterpret_cast<AIPursuit*>(reinterpret_cast<unsigned char*>(addressPoint) -
                                        offsetof(AIPursuit, field_48));
}
}  // namespace

void AIPursuit::NotifyCopDamaged(void* cop) {
    if (statisticsEnabled == 0) return;
    const unsigned previous = damagedCopCount;
    void* const initialHelper = pendingAttachment;
    damagedCopCount = previous + 1u;
    if (initialHelper != nullptr) NotifyDamagedCopTarget(cop);

    void* const manager = ::nfs::attrib::GameplayManager::Current();
    IncValue_5edb50(manager, reinterpret_cast<const char*>(
        NFS_AT(copsDamagedStatName)));
}

void AIPursuit::NotifyDamagedCopTarget(void* object) {
    auto* const cop = static_cast<CopView*>(object);
    auto* const vehicle = static_cast<VehicleView*>(cop->table->vehicle(cop));
    auto* const helper = static_cast<HelperView*>(pendingAttachment);
    HelperTable* const heldTable = helper->table;
    // The key callback may replace the helper. Keep its old table, then
    // capture the current receiver and only then read the lookup slot.
    void* const key = vehicle->table->key(vehicle);
    auto* const current = static_cast<HelperView*>(pendingAttachment);
    if (heldTable->find(current, key) != 0) {
        auto* const again = static_cast<HelperView*>(pendingAttachment);
        again->table->damaged(again);
    }
}

void AIPursuit::SpikesHit(void* hit) {
    void* volatile found = hit;
    HandleSpikeHit(found);
}

void AIPursuit::HandleSpikeHit(void* volatile& found) {
    if (found == nullptr || roadblockAttachmentCount != 0) return;
    auto* const pursuit = reinterpret_cast<PursuitView*>(&field_48);
    for (unsigned remaining = 3; remaining != 0; --remaining) {
        auto* const source = static_cast<SourceView*>(pursuit->table->source(pursuit));
        if (source == nullptr) continue;
        SourceTable* const heldTable = source->table;
        float ignored;
        // Native clears its mutable argument only when an Ask will be made.
        found = nullptr;
        static_cast<void>(heldTable->ask(source, 0, &ignored, &found));
        void* const offered = found;
        if (offered == nullptr) continue;
        if (source->table->accept(source, offered) == 0) continue;
        // Accept can mutate the out cell retained from Ask.
        void* const accepted = found;
        pursuit->table->take(pursuit, accepted);
        const unsigned count = __builtin_bit_cast(unsigned, roadblockAttachmentCount);
        roadblockAttachmentCount = __builtin_bit_cast(int, count + 1u);
    }
}

struct PursuitCollisionEntries {
    static void __attribute__((noipa, force_align_arg_pointer))
    Hit(IPursuitPrefix* pursuit, void* volatile& argument) {
        Owner(pursuit)->HandleSpikeHit(argument);
    }
};

void NFS_THISCALL PursuitNotifyCopDamaged(IPursuitPrefix* self, void* cop) {
    Owner(self)->NotifyCopDamaged(cop);
}

__attribute__((naked, noipa)) void NFS_THISCALL PursuitSpikesHit(IPursuitPrefix*, void*) {
    // Ask receives the original writable S4 cell, not a relocated C++ formal.
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: [run] "i"(&PursuitCollisionEntries::Hit) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0040af40, nfs::ai::PursuitNotifyCopDamaged);
NFS_DIAGNOSTIC_CODE(0x0040af40, nfs::ai::PursuitNotifyCopDamaged);
NFS_BIND_CODE(0x0040afc0, nfs::ai::PursuitSpikesHit);
NFS_DIAGNOSTIC_CODE(0x0040afc0, nfs::ai::PursuitSpikesHit);
