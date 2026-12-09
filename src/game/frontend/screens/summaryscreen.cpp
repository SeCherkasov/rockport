#include "game/frontend/language/package_text.h"
#include "game/race/infractions/infraction_tracker.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/screens/base_screen.h"
#include "core/original_data/unreferenced/objects.h"
#include "game/frontend/career/infraction_counters.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/postpursuitinfractionsscreen.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/file/archives/stream_entry_requests.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void*, void*);
void* SelectByName(const char*, const void*);
void MarkSubtree(void*);
unsigned HashForMode_57d380();
void* SelectNodeOfKind1_5251a0(const char*, const void*);
void SetField24_515b90(void*, unsigned);
unsigned NFS_THISCALL WeighInfractions_581cb0(void*);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
void SetFlagById_515f20(void*, unsigned, unsigned char);
}
namespace nfs::frontend {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template<class T> T Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void* Interior(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
void* OwnerRecord() {
    return At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
}
int CountWanted() {
    int count = 0;
    for (const volatile FEMarkerRecord& row : CareerMarkerRecords().primary) {
        if (row.key_0 == 0x11u && row.key_1 == 0u && row.active == 1u) ++count;
    }
    return count;
}
void SelectGroup(const char* package, unsigned group, unsigned child) {
    SelectChildByKey_524920(package, reinterpret_cast<const void*>(group),
                          reinterpret_cast<const void*>(child), 1);
}
}

struct PostPursuitInfractionsScreen::Creation {
    volatile unsigned* setup;
    PostPursuitInfractionsScreen* result;
    void* allocation;
    volatile int stage = -1;
};

PostPursuitInfractionsScreen* NFS_THISCALL PostPursuitInfractionsScreen::Initialize(void*, void*) {
    // The setup word becomes the actual texture-key cell at native 58D01F.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&PostPursuitInfractionsScreen::InitializeArguments));
}
PostPursuitInfractionsScreen* PostPursuitInfractionsScreen::InitializeArguments(
    PostPursuitInfractionsScreen* self, volatile unsigned* setup) {
    Lifetime state{self, setup};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseBase, &state);
    return self;
}
void PostPursuitInfractionsScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage == 0) reinterpret_cast<::nfs::frontend::BaseScreen*>(state.owner)->Destroy();
}
void NFS_THISCALL PostPursuitInfractionsScreen::SetCounterBits(void*, unsigned) {
    // Native passes the complete tracker word; the existing service reads AL.
    asm volatile("jmp %P0" :: "i"(&FEInfractionsData::SetFromMask));
}
void PostPursuitInfractionsScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    PostPursuitInfractionsScreen* const self = state.owner;
    auto* const fields = static_cast<volatile PostPursuitInfractionsScreen*>(self);
    ConstructBaseScreen_586290(self, reinterpret_cast<void*>(*state.setup));
    fields->base.table = NFS_AT(rdata_008A0ECC);
    fields->record = nullptr;
    fields->limitReached = 0;
    fields->textureKey = 0;
    fields->seededWanted = 0;

    const bool previouslySeeded = (At<unsigned>(OwnerRecord(), 0xac) & 0x1000u) != 0;
    // Native 58CF44 arms only after the first owner flag read/test.
    state.stage = 0;
    if (!previouslySeeded) {
        if (CountWanted() < 1) {
            for (unsigned pass = 0; pass < 4; ++pass) {
                for (volatile FEMarkerRecord& row : CareerMarkerRecords().primary) {
                    if (row.key_0 == 0) {
                        row.key_0 = 0x11;
                        row.key_1 = 0;
                        row.active = 1;
                        break;
                    }
                }
            }
        }
        fields->seededWanted = 1;
    }
    void* const owner = OwnerRecord();
    const unsigned ownerFlags = At<unsigned>(owner, 0xac);
    At<unsigned>(owner, 0xac) = ownerFlags | 0x1000u;

    MarkSubtree(SelectByName(fields->base.packageName,
                            reinterpret_cast<const void*>(0x2347122au)));
    const unsigned mode = HashForMode_57d380();
    const char* const modePackage = fields->base.packageName;
    fields->textureKey = mode;
    SetField24_515b90(SelectNodeOfKind1_5251a0(modePackage,
                         reinterpret_cast<const void*>(0x2347122au)), mode);

    const unsigned key = fields->textureKey;
    *state.setup = key;
    file::StreamEntryRequests::LoadTextures(const_cast<const unsigned*>(state.setup), 1,
                               TextureLoadedCallback, self, 0);

    void* const heldOwner = OwnerRecord();
    void* const table = Interior(heldOwner, 0x414);
    const unsigned currentKey = At<unsigned>(heldOwner, 0xa8);
    void* found = nullptr;
    for (unsigned index = 0; index < 200; ++index) {
        void* const candidate = Interior(table, index * 20);
        if (At<unsigned>(candidate, 0) == currentKey) {
            found = candidate;
            break;
        }
    }
    found = Opaque(found);
    const unsigned char which = At<unsigned char>(found, 0x11);
    void* chosen = nullptr;
    if (which <= 0x19) {
        void* const candidate = Interior(table, 0x8728u + static_cast<unsigned>(which) * 0x38u);
        if (At<unsigned char>(candidate, 0) != 0xff) chosen = candidate;
    }
    fields->record = chosen;

    volatile unsigned short counters[8];
    const unsigned trackerBits = race::InfractionTracker::Current()->OccurredKinds();
    SetCounterBits(const_cast<unsigned short*>(counters), trackerBits);
    const unsigned weighed = WeighInfractions_581cb0(const_cast<unsigned short*>(counters));
    FormatPackageText(const_cast<char*>(fields->base.packageName), 0xbd66334au,
                 Text(NFS_AT(rdata_0089C2BC, 0x14)), weighed);
    // Only low sixteen bits survive the native overlapping DWORD sum.
    unsigned raised = counters[5];
    raised += counters[6];
    raised += counters[4];
    raised += counters[3];
    raised += counters[2];
    raised += counters[1];
    raised += counters[7];
    raised += counters[0];
    raised &= 0xffffu;
    FormatPackageText(const_cast<char*>(fields->base.packageName), 0xb967f64du,
                 Text(NFS_AT(rdata_0089D748, 0x1c)), raised);

    const unsigned recordWeighed = WeighInfractions_581cb0(Interior(fields->record, 0x18));
    FormatPackageText(const_cast<char*>(fields->base.packageName), 0xa4c79522u,
                 Text(NFS_AT(rdata_0089C2BC, 0x14)), recordWeighed - weighed);
    void* const record = fields->record;
    unsigned recordRaised = At<unsigned short>(record, 0x26);
    recordRaised += At<unsigned short>(record, 0x24);
    recordRaised += At<unsigned short>(record, 0x22);
    const char* const recordPackage = fields->base.packageName;
    recordRaised += At<unsigned short>(record, 0x20);
    recordRaised += At<unsigned short>(record, 0x1e);
    recordRaised += At<unsigned short>(record, 0x1c);
    recordRaised += At<unsigned short>(record, 0x1a);
    recordRaised += At<unsigned short>(record, 0x18);
    FormatPackageText(const_cast<char*>(recordPackage), 0x5344f2a6u,
                 Text(NFS_AT(rdata_0089D748, 0x1c)), (recordRaised & 0xffffu) - raised);

    fields->hasWanted = CountWanted() > 0 ? 1 : 0;
    const unsigned firstCount = static_cast<unsigned>(CountWanted());
    FormatPackageText(const_cast<char*>(fields->base.packageName), 0x5b875870u,
                 Text(NFS_AT(rdata_0089D748, 0x1c)), firstCount);
    const unsigned secondCount = static_cast<unsigned>(CountWanted());
    FormatPackageText(const_cast<char*>(fields->base.packageName), 0xea8aecd9u,
                 Text(NFS_AT(rdata_0089D748, 0x1c)), secondCount);
    if (fields->hasWanted != 0) {
        SelectGroup(fields->base.packageName, 0x39f11e5cu, 0x6ebbfb68u);
    } else {
        SelectGroup(fields->base.packageName, 0xf9363f30u, 0x163c76u);
        SelectGroup(fields->base.packageName, 0x6b6973c1u, 0x163c76u);
        SelectGroup(fields->base.packageName, 0x39f11e5cu, 0x163c76u);
        SetFlagById_515f20(const_cast<char*>(fields->base.packageName), 0xb8a7c6ccu, 0);
    }

    const unsigned total = WeighInfractions_581cb0(Interior(fields->record, 0x18));
    const char* const totalPackage = fields->base.packageName;
    fields->total = total;
    FormatPackageText(const_cast<char*>(totalPackage), 0x854af1f4u,
                 Text(NFS_AT(rdata_0089C2BC, 0x14)), total);
    const int heldLimit = At<int>(OwnerRecord(), 0xb4);
    const char* const limitPackage = fields->base.packageName;
    fields->heldLimit = heldLimit;
    FormatPackageText(const_cast<char*>(limitPackage), 0x1930b057u,
                 Text(NFS_AT(rdata_0089C2BC, 0x14)), heldLimit);
    state.stage = -1;
}

void PostPursuitInfractionsScreen::CleanupAllocation(void*, unsigned, unsigned) {
    asm volatile("push 12(%%esp)\n\tpush 12(%%esp)\n\tpush 12(%%esp)\n\t"
                 "call %P0\n\tadd $12,%%esp\n\tret" :: "i"(&::nfs::memory::runtime::Release));
}
PostPursuitInfractionsScreen* PostPursuitInfractionsScreen::Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&PostPursuitInfractionsScreen::CreateArguments));
}
PostPursuitInfractionsScreen* PostPursuitInfractionsScreen::CreateArguments(volatile unsigned* setup) {
    Creation state{setup, nullptr, nullptr};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
void PostPursuitInfractionsScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    void* const allocation = ::nfs::memory::runtime::Allocate(0x48);
    state.allocation = allocation;
    state.stage = 0;
    if (allocation != nullptr) state.result = Initialize(allocation, reinterpret_cast<void*>(*state.setup));
    state.stage = -1;
}
void PostPursuitInfractionsScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage == 0) CleanupAllocation(state.allocation, NFS_AT(rdata_008A1C58), 0);
}
PostPursuitInfractionsScreen* NFS_THISCALL PostPursuitInfractionsScreen::Delete(
    PostPursuitInfractionsScreen*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4" :: "i"(&PostPursuitInfractionsScreen::DeleteArguments));
}
PostPursuitInfractionsScreen* PostPursuitInfractionsScreen::DeleteArguments(
    PostPursuitInfractionsScreen* self, volatile unsigned* flags) {
    Destroy(self);
    if ((*flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058cef0, nfs::frontend::PostPursuitInfractionsScreen::Initialize);
NFS_DIAGNOSTIC_CODE(0x0058cef0, nfs::frontend::PostPursuitInfractionsScreen::Initialize);
NFS_BIND_CODE(0x00595e20, nfs::frontend::PostPursuitInfractionsScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00595e20, nfs::frontend::PostPursuitInfractionsScreen::Create);
NFS_BIND_CODE(0x0058d2e0, nfs::frontend::PostPursuitInfractionsScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0058d2e0, nfs::frontend::PostPursuitInfractionsScreen::Delete);
