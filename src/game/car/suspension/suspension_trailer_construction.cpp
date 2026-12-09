#include "game/attrib/keys/reference_key.h"
#include "game/car/suspension/suspensiontrailer.h"
#include "platform/debug_break.h"
#include "game/car/suspension/suspension_base.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"

namespace nfs::attrib {
struct Lookup_696480;
struct Lookup_696530;
struct Attrib_Gen_brakes_brakes;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKeyOrDefault(
    CollectionHandle*, unsigned);
}
namespace nfs::message {
unsigned* SuspensionParams_TypeName(unsigned*);
}
namespace nfs::car {

namespace {
struct TrailerConstruction {
    SuspensionTrailer& suspension;
    SuspensionConstructionSource* const source;
    volatile int credit = -1;
    void* pendingWheel = nullptr;

    void InitializeState() {
        suspension.unkInterface_cc = nullptr;
        suspension.unkInterface_d0 = nullptr;
        suspension.unkInterface_d4 = nullptr;
        suspension.unk_dc = 0;
        suspension.unk_e0 = 0;
        suspension.unk_e4 = 0;
        suspension.unk_e8 = 1.1f;
        suspension.unk_ec = 0;
        suspension.unk_f0Byte = 0;
        suspension.unk_44 = 0;
    }

    void CacheInterfaces(void* firstRegistry) {
        suspension.unkInterface_cc = stl::SortedFindValue8(
            firstRegistry, CodeAddress(0x004039f0u));
        suspension.unkInterface_d4 = stl::SortedFindValue8(
            suspension.owner->registry, CodeAddress(0x004039c0u));
        suspension.unkInterface_d0 = stl::SortedFindValue8(
            suspension.owner->registry, CodeAddress(0x00622540u));
        suspension.unkInterface_d8 = stl::SortedFindValue8(
            suspension.owner->registry, CodeAddress(0x00405000u));
    }

    static void WheelAllocationChanged(void* payload, void* wheel, bool published) {
        auto& state = *static_cast<TrailerConstruction*>(payload);
        if (published) {
            state.credit = 3;
        } else {
            state.pendingWheel = wheel;
            state.credit = 4;
        }
    }

    static void ConstructMembers(void* payload) {
        auto& state = *static_cast<TrailerConstruction*>(payload);
        SuspensionTrailer& suspension = state.suspension;
        SuspensionBase::ConstructEntry(&suspension, state.source);
        SuspensionConstructionOwner* const tireOwner = suspension.owner;
        state.credit = 0;
        suspension.primaryTable = NFS_AT(rdata_008ABCE0, 0x80);
        suspension.secondaryTable = NFS_AT(rdata_008ABCE0, 0x78);
        suspension.suspensionTable = NFS_AT(rdata_008ABCE0);
        unsigned key = attrib::RefKey<attrib::ReferenceKey::Tires>(tireOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696480>(
            &suspension.tireAttributes, key);
        SuspensionConstructionOwner* const brakeOwner = suspension.owner;
        state.credit = 1;
        key = attrib::RefKey<attrib::ReferenceKey::Brakes>(brakeOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Attrib_Gen_brakes_brakes>(
            &suspension.brakeAttributes, key);
        SuspensionConstructionOwner* const suspensionOwner = suspension.owner;
        state.credit = 2;
        key = attrib::RefKey<attrib::ReferenceKey::Chassis>(suspensionOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696530>(
            &suspension.suspensionAttributes, key);
        SuspensionConstructionOwner* const interfaceOwner = suspension.owner;
        state.InitializeState();
        void* const firstRegistry = interfaceOwner->registry;
        state.credit = 3;
        state.CacheInterfaces(firstRegistry);
        suspension.CreateWheels(&state, &WheelAllocationChanged);
        state.credit = -1;
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<TrailerConstruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 4: memory::FastMem::ReleaseBlock(state.pendingWheel, 0x10cu); break;
        case 3: state.suspension.suspensionAttributes.Release(); break;
        case 2: state.suspension.brakeAttributes.Release(); break;
        case 1: state.suspension.tireAttributes.Release(); break;
        case 0: SuspensionBase::DestroyEntry(&state.suspension); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<TrailerConstruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};

struct __attribute__((may_alias)) SuspensionCreationRecord {
    void* volatile name;
    volatile unsigned type;
};
static_assert(offsetof(SuspensionCreationRecord, type) == 4);

struct TrailerCreation {
    volatile unsigned* const originalWord;
    void** const heldSource;
    void* result = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<TrailerCreation*>(payload);
        // Hold the initial record before TypeName overwrites the caller word.
        void* const initialRecord = *reinterpret_cast<void* volatile*>(state.heldSource);
        auto* const record = static_cast<SuspensionCreationRecord*>(initialRecord);
        message::SuspensionParams_TypeName(const_cast<unsigned*>(state.originalWord));
        if (record->type == 0xa6b47facu) {
            void* recordName = record->name;
            asm volatile("" : "+r"(recordName) :: "memory");
            if (recordName != reinterpret_cast<void*>(*state.originalWord)) {
                ::nfs::platform::BreakIntoDebugger();
            }
        }
        void* const allocation = memory::FastMemAlloc(
            memory::kFastMem, sizeof(SuspensionTrailer), nullptr);
        *state.originalWord = reinterpret_cast<unsigned>(allocation);
        state.allocationCredit = true;
        if (allocation != nullptr) {
            unsigned scratch[4];
            state.result = SuspensionTrailer::ConstructEntry(
                allocation, state.heldSource, scratch);
        }
        state.allocationCredit = false;
    }
    static void ReleaseAllocation(void* payload) {
        auto& state = *static_cast<TrailerCreation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            void* const allocation = reinterpret_cast<void*>(*state.originalWord);
            memory::FastMem::ReleaseBlock(allocation, sizeof(SuspensionTrailer));
        }
    }
};
}  // namespace

SuspensionTrailer* SuspensionTrailer::Construct(SuspensionConstructionSource* source) {
    TrailerConstruction construction{*this, source};
    platform::RunWithRuntimeCleanup(&TrailerConstruction::ConstructMembers,
                                   &TrailerConstruction::ReleaseRemaining, &construction);
    return this;
}
void* NFS_THISCALL SuspensionTrailer::ConstructEntry(void* self, void** source, void*) {
    return static_cast<SuspensionTrailer*>(self)->Construct(
        reinterpret_cast<SuspensionConstructionSource*>(source));
}
void* SuspensionTrailer::CreateIncoming(volatile unsigned* originalWord) {
    void** const source = reinterpret_cast<void**>(*originalWord);
    TrailerCreation creation{originalWord, source};
    platform::RunWithRuntimeCleanup(&TrailerCreation::Build,
                                   &TrailerCreation::ReleaseAllocation, &creation);
    return creation.result;
}
__attribute__((naked, noipa)) void* SuspensionTrailer::CreateEntry(void**) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SuspensionTrailer::CreateIncoming) : "memory");
}

unsigned NFS_THISCALL SuspensionTrailerGroundedWheelCountEntry(const void* face) {
    static_assert(offsetof(SuspensionTrailer, groundedWheelCount) - offsetof(SuspensionTrailer, suspensionTable) == 0x94);
    const auto* owner = reinterpret_cast<const SuspensionTrailer*>(
        static_cast<const unsigned char*>(face) - offsetof(SuspensionTrailer, suspensionTable));
    return owner->groundedWheelCount;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b2c00, nfs::car::SuspensionTrailer::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b2c00, nfs::car::SuspensionTrailer::ConstructEntry);
NFS_BIND_CODE(0x006b6bf0, nfs::car::SuspensionTrailer::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b6bf0, nfs::car::SuspensionTrailer::CreateEntry);

NFS_BIND_CODE(0x006ad490, nfs::car::SuspensionTrailerGroundedWheelCountEntry);
NFS_DIAGNOSTIC_CODE(0x006ad490, nfs::car::SuspensionTrailerGroundedWheelCountEntry);

namespace nfs::car {
unsigned NFS_THISCALL SuspensionTrailer::WheelCount(void*) {
    return sizeof(wheels) / sizeof(wheels[0]);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006ad360, nfs::car::SuspensionTrailer::WheelCount);
NFS_DIAGNOSTIC_CODE(0x006ad360, nfs::car::SuspensionTrailer::WheelCount);
