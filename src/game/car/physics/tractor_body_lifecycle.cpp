#include "game/ai/actions/registered_activity_tables.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/car/physics/articulation_binding.h"
#include "game/math/vectors/vector_constants.h"
#include "platform/debug_break.h"
#include "game/car/physics/rbtractor.h"

#include "core/hash.h"
#include "core/hook.h"
#include "game/car/physics/rbvehicle.h"
#include "core/opaque.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/creation_registry.h"
#include "game/sim/object.h"
#include "game/sim/registered_interface.h"
#include "game/sim/vehicle_cache_interface.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
}
namespace nfs::message {
unsigned* RBComplexParams_TypeName(unsigned*);
unsigned* VehicleParams_TypeName(unsigned*);
}
namespace nfs::car {

namespace {
using Word = unsigned __attribute__((may_alias));
using InstanceFn = void* NFS_THISCALL(void*);
using ActionFn = void NFS_THISCALL(void*);
using AttachFn = void NFS_THISCALL(void*, void*);

void* Offset(void* object, unsigned displacement) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(object) + displacement);
}
template <class T>
T Read(const void* object, unsigned displacement) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(object) + displacement);
}
template <class Fn>
Fn* Method(void* object, unsigned displacement) {
    void* const table = Read<void*>(object, 0);
    return Read<Fn*>(table, displacement);
}

// The factory preserves the physical 0x38-byte record, including the untouched
// word 0C and padding bytes 2D..2F. The existing base constructor owns its use.
struct TractorParameters {
    volatile unsigned unk_00, unk_04, unk_08, unk_0c;
    volatile unsigned unk_10, unk_14, unk_18, unk_1c;
    volatile unsigned unk_20, unk_24, unk_28;
    volatile unsigned char unk_2c;
    unsigned char padding_2d[3];
    volatile unsigned unk_30, unk_34;

    void CopyFrom(const void* parameters) {
        const unsigned first = Read<Word>(parameters, 0);
        const unsigned second = Read<Word>(parameters, 4);
        unk_00 = first;
        const unsigned third = Read<Word>(parameters, 8);
        unk_04 = second;
        const unsigned fourth = Read<Word>(parameters, 0x10);
        unk_08 = third;
        const unsigned fifth = Read<Word>(parameters, 0x14);
        unk_10 = fourth;
        const unsigned sixth = Read<Word>(parameters, 0x18);
        unk_14 = fifth;
        const unsigned seventh = Read<Word>(parameters, 0x1c);
        unk_18 = sixth;
        const unsigned eighth = Read<Word>(parameters, 0x20);
        unk_1c = seventh;
        const unsigned ninth = Read<Word>(parameters, 0x24);
        unk_20 = eighth;
        const unsigned tenth = Read<Word>(parameters, 0x28);
        unk_24 = ninth;
        const unsigned char byte = Read<unsigned char>(parameters, 0x2c);
        unk_28 = tenth;
        const unsigned eleventh = Read<Word>(parameters, 0x30);
        const unsigned twelfth = Read<Word>(parameters, 0x34);
        unk_2c = byte;
        unk_30 = eleventh;
        unk_34 = twelfth;
    }
};
static_assert(sizeof(TractorParameters) == 0x38);
static_assert(offsetof(TractorParameters, unk_2c) == 0x2c);
static_assert(offsetof(TractorParameters, unk_30) == 0x30);

struct TractorCreation {
    volatile unsigned* const originalWord;
    void** const source;
    void* result = nullptr;
    volatile bool allocationCredit = false;

    const void* ReadParameters() {
        const void* record = reinterpret_cast<const void*>(Read<Word>(source, 0));
        message::RBComplexParams_TypeName(const_cast<unsigned*>(originalWord));
        if (Read<Word>(record, 4) != 0xa6b47facu) {
            record = nullptr;
        } else {
            unsigned recordName = Read<Word>(record, 0);
            asm volatile("" : "+r"(recordName) : : "memory");
            if (recordName != *originalWord) {
                ::nfs::platform::BreakIntoDebugger();
                record = nullptr;
            }
        }
        // A rejected record still reaches the native read at address 8.
        return reinterpret_cast<const void*>(Read<Word>(record, 8));
    }
    static void Build(void* payload) {
        auto& state = *static_cast<TractorCreation*>(payload);
        TractorParameters parameters;
        parameters.CopyFrom(state.ReadParameters());
        void* allocation = memory::FastMemAlloc(memory::kFastMem, sizeof(RBTractor), nullptr);
        *state.originalWord = reinterpret_cast<unsigned>(allocation);
        asm volatile("" : "+r"(allocation) : : "memory");
        state.allocationCredit = true;
        if (allocation != nullptr) {
            state.result = RBTractor::ConstructEntry(allocation, state.source, &parameters);
        }
        state.allocationCredit = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<TractorCreation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            memory::FastMem::ReleaseBlock(reinterpret_cast<void*>(*state.originalWord), sizeof(RBTractor));
        }
    }
};
}  // namespace

void RBTractor::InstallInterfaceTables() {
    primaryTable = NFS_AT(rdata_008ACBA8);
    interfaceTable_08 = NFS_AT(rdata_008ACA48, 0x154);
    interfaceTable_48 = NFS_AT(rdata_008ACA48, 0xa8);
    interfaceTable_50 = NFS_AT(rdata_008ACA48);
    interfaceTable_58 = NFS_AT(rdata_008AC938, 0x108);
    interfaceTable_60 = NFS_AT(rdata_008AC938, 0xd0);
    interfaceTable_64 = NFS_AT(rdata_008AC938, 0xcc);
    interfaceTable_68 = NFS_AT(rdata_008AC938, 0xbc);
    interfaceTable_130 = NFS_AT(rdata_008AC938, 0x9c);
    hitchTable = NFS_AT(rdata_008AC938, 0x88);
    cacheTable = NFS_AT(rdata_008AC938, 0x78);
}

void RBTractor::InitializeHitchStorage() {
    trailerInterface = nullptr;
    ownerInterface = nullptr;
    hitchTask = 0;
    articulationActive = 0;
    ownerAnchorX = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    ownerAnchorY = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    ownerAnchorZ = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    trailerAnchorX = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    trailerAnchorY = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    trailerAnchorZ = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
}

// These are the three native credits: RBVehicle, hitch registration, cache.
// Lower one credit before entering its action, and retain the remaining
// boundary even if that action itself unwinds.
struct RBTractor::Lifetime {
    RBTractor* const owner;
    const bool nullableSubobjects;
    volatile int credit = -1;

    struct Stage {
        Lifetime& lifetime;
        const int credit;
        static void Run(void* payload) {
            auto& stage = *static_cast<Stage*>(payload);
            auto& state = stage.lifetime;
            if (stage.credit == 2) {
                void* cache = state.nullableSubobjects && state.owner == nullptr
                    ? nullptr : Offset(state.owner, 0x19c);
                sim::VehicleCacheInterface::ReleaseStorage(cache);
            } else if (stage.credit == 1) {
                void* hitch = state.nullableSubobjects && state.owner == nullptr
                    ? nullptr : Offset(state.owner, 0x194);
                sim::RegisteredInterface::ReleaseStorage(hitch);
            } else {
                RBVehicle::DestroyEntry(state.owner);
            }
        }
        static void Continue(void* payload) {
            Release(&static_cast<Stage*>(payload)->lifetime);
        }
    };
    static void Release(void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        if (state.credit < 0) return;
        const int credit = state.credit;
        state.credit = credit - 1;
        Stage stage{state, credit};
        platform::RunWithRuntimeCleanup(Stage::Run, Stage::Continue, &stage);
    }
};

void RBTractor::CreateConfiguredTrailer(volatile unsigned* originalWords) {
    void* const subject = instanceInterface;
    void* const instance = Method<InstanceFn>(subject, 0x48)(subject);
    void* attribute = attrib::GetValuePtr(instance, 0x9a5537feu, 0);
    if (attribute == nullptr) attribute = attrib::DefaultValuePtr(12);
    const unsigned configured = Read<Word>(attribute, 4);
    originalWords[1] = configured;
    if (configured == 0) return;

    void** const stateCell = bodyStateCell;
    void* const initialState = Read<void*>(stateCell, 0);
    volatile unsigned position[3];
    position[0] = Read<Word>(initialState, 0x90);
    position[1] = Read<Word>(initialState, 0x94);
    position[2] = Read<Word>(initialState, 0x98);
    void* const freshState = Read<void*>(stateCell, 0);
    volatile unsigned orientation[3];
    orientation[0] = Read<Word>(freshState, 0x10);
    orientation[1] = Read<Word>(freshState, 0x14);
    orientation[2] = Read<Word>(freshState, 0x18);

    // Native word 0C stays untouched. TypeName can also change original S+8.
    volatile unsigned block[12];
    message::VehicleParams_TypeName(const_cast<unsigned*>(&block[0]));
    block[5] = originalWords[1];
    unsigned type = block[0];
    asm volatile("" : "+r"(type) : : "memory");
    block[2] = reinterpret_cast<unsigned>(&block[0]);
    block[1] = 0xa6b47facu;
    block[9] = reinterpret_cast<unsigned>(Offset(this, 0x19c));
    block[4] = 4;
    block[6] = reinterpret_cast<unsigned>(&position[0]);
    block[7] = reinterpret_cast<unsigned>(&orientation[0]);
    block[8] = 0;
    block[10] = 0;
    block[11] = 0;
    unsigned name = block[1];
    unsigned parameters = block[2];
    asm volatile("" : "+r"(type), "+r"(name), "+r"(parameters) : : "memory");
    const unsigned key = HashString(reinterpret_cast<const char*>(NFS_AT(pVehicleFactoryName)));
    void* const made = sim::CreationRegistry::CreateObject(
        key, type, name, reinterpret_cast<const void*>(parameters));
    if (made == nullptr) return;

    void* const trailer = stl::SortedFindValue8(Read<void*>(made, 4), CodeAddress(0x004040e0u));
    trailerInterface = trailer;
    if (trailer != nullptr) {
        void* receiver = bodyInterface;
        asm volatile("" : "+r"(receiver) : : "memory");
        void* const freshTrailer = trailerInterface;
        Method<AttachFn>(receiver, 0x0c)(receiver, freshTrailer);
        SetHitchEntry(Offset(this, 0x194), 1);
    } else {
        Method<ActionFn>(made, 8)(made);
    }
}

struct RBTractor::Construction {
    Lifetime lifetime;
    volatile unsigned* const originalWords;
    void* const first;
    void* const second;

    static void Build(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        RBTractor* const owner = state.lifetime.owner;
        RBVehicle::ConstructEntry(owner, state.first, state.second);
        void* holder = Read<void*>(state.first, 4);
        asm volatile("" : "+r"(holder) : : "memory");
        state.lifetime.credit = 0;
        void* const registry = holder != nullptr ? Offset(holder, 0x10) : nullptr;
        owner->hitchTable = NFS_AT(sharedUnitAndBaseInterface, 4);
        owner->hitchRegistry = registry;
        stl::SortedInsert8(registry, CodeAddress(0x004040d0u), Offset(owner, 0x194));
        owner->hitchTable = NFS_AT(rdata_008AAF88, 0xa4);
        state.lifetime.credit = 1;
        sim::VehicleCacheInterface::Initialize(Offset(owner, 0x19c),
                                               owner != nullptr ? Offset(owner, 0x10) : nullptr);
        owner->InstallInterfaceTables();
        owner->InitializeHitchStorage();
        void* const body = owner->bodyInterface;
        void* registryForBody = Read<void*>(body, 4);
        asm volatile("" : "+r"(registryForBody) : : "memory");
        state.lifetime.credit = 2;
        owner->ownerInterface = stl::SortedFindValue8(registryForBody, CodeAddress(0x00403f90u));
        owner->CreateConfiguredTrailer(state.originalWords);
        state.lifetime.credit = -1;
    }
    static void Release(void* payload) {
        Lifetime::Release(&static_cast<Construction*>(payload)->lifetime);
    }
};

struct RBTractor::Destruction {
    Lifetime lifetime;
    static void Run(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        RBTractor* const owner = state.lifetime.owner;
        owner->InstallInterfaceTables();
        unsigned attached = owner->articulationActive;
        asm volatile("" : "+r"(attached) : : "memory");
        state.lifetime.credit = 2;
        if (attached != 0) {
            ArticulationRegistry::Release(Offset(owner, 0x60));
            owner->articulationActive = 0;
        }
        void* const holder = owner->trailerInterface;
        if (holder != nullptr) {
            void* const inner = Method<InstanceFn>(holder, 4)(holder);
            Method<ActionFn>(inner, 8)(inner);
        }
        void* const task = reinterpret_cast<void*>(owner->hitchTask);
        if (task != nullptr) {
            reinterpret_cast<sim::SimObject*>(owner)->RemoveTask(task);
            owner->hitchTask = 0;
        }
        state.lifetime.credit = 1;
        owner->cacheTable = NFS_AT(registeredAiInterfaceTables, offsetof(::nfs::copy::RegisteredAiInterfaceTables, vehicleCache));
        sim::VehicleCacheInterface::ReleaseMembership(Offset(owner, 0x1a4));
        owner->cacheTable = NFS_AT(sharedUnitAndBaseInterface, 4);
        stl::SortedRemoveValue8(owner->cacheRegistry, Offset(owner, 0x19c));
        owner->hitchTable = NFS_AT(sharedUnitAndBaseInterface, 4);
        void* registry = owner->hitchRegistry;
        asm volatile("" : "+r"(registry) : : "memory");
        state.lifetime.credit = 0;
        stl::SortedRemoveValue8(registry, Offset(owner, 0x194));
        state.lifetime.credit = -1;
        RBVehicle::DestroyEntry(owner);
    }
    static void Release(void* payload) {
        Lifetime::Release(&static_cast<Destruction*>(payload)->lifetime);
    }
};

void* RBTractor::ConstructIncoming(void* self, volatile unsigned* originalWords) {
    void* second = reinterpret_cast<void*>(originalWords[1]);
    asm volatile("" : "+r"(second) : : "memory");
    void* const first = reinterpret_cast<void*>(originalWords[0]);
    Construction state{{static_cast<RBTractor*>(self), false}, originalWords, first, second};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::Release, &state);
    return self;
}
__attribute__((naked, noipa)) void* NFS_THISCALL RBTractor::ConstructEntry(void*, void**, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : [run] "i"(&RBTractor::ConstructIncoming) : "memory");
}
void NFS_THISCALL RBTractor::DestroyEntry(void* self) {
    Destruction state{{static_cast<RBTractor*>(self), true}};
    platform::RunWithRuntimeCleanup(Destruction::Run, Destruction::Release, &state);
}
void* RBTractor::CreateIncoming(volatile unsigned* originalWord) {
    void** const source = reinterpret_cast<void**>(*originalWord);
    TractorCreation creation{originalWord, source};
    platform::RunWithRuntimeCleanup(TractorCreation::Build, TractorCreation::Release, &creation);
    return creation.result;
}
__attribute__((naked, noipa)) void* RBTractor::CreateEntry(void**) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[run]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [run] "i"(&RBTractor::CreateIncoming) : "memory");
}
void* RBTractor::DeleteIncoming(void* self, const volatile unsigned char* flags) {
    DestroyEntry(self);
    if ((*flags & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, sizeof(RBTractor), nullptr);
    }
    return self;
}
__attribute__((naked, noipa)) void* NFS_THISCALL RBTractor::DeleteEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [run] "i"(&RBTractor::DeleteIncoming) : "memory");
}

#define TRACTOR_DELETE_ADJUSTER(Name, Offset) \
    __attribute__((naked, noipa)) void* NFS_THISCALL RBTractor::Name(void*, unsigned) { \
        asm volatile("sub $%c[offset],%%ecx\n\tjmp %P[target]" \
                     : : [offset] "i"(Offset), [target] "i"(&RBTractor::DeleteEntry) : "memory"); \
    }
TRACTOR_DELETE_ADJUSTER(DeleteFrom08, 0x08)
TRACTOR_DELETE_ADJUSTER(DeleteFrom48, 0x48)
TRACTOR_DELETE_ADJUSTER(DeleteFrom50, 0x50)
TRACTOR_DELETE_ADJUSTER(DeleteFrom58, 0x58)
TRACTOR_DELETE_ADJUSTER(DeleteFrom68, 0x68)
TRACTOR_DELETE_ADJUSTER(DeleteFrom130, 0x130)
TRACTOR_DELETE_ADJUSTER(DeleteFrom194, 0x194)
TRACTOR_DELETE_ADJUSTER(DeleteFrom19C, 0x19c)
#undef TRACTOR_DELETE_ADJUSTER

}  // namespace nfs::car

NFS_BIND_CODE(0x006b8060, nfs::car::RBTractor::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b8060, nfs::car::RBTractor::ConstructEntry);
NFS_BIND_CODE(0x006b7e00, nfs::car::RBTractor::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b7e00, nfs::car::RBTractor::DestroyEntry);
NFS_BIND_CODE(0x006b8030, nfs::car::RBTractor::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b8030, nfs::car::RBTractor::DeleteEntry);
NFS_BIND_CODE(0x006b95c0, nfs::car::RBTractor::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b95c0, nfs::car::RBTractor::CreateEntry);
NFS_BIND_CODE(0x006b7f60, nfs::car::RBTractor::DeleteFrom08);
NFS_DIAGNOSTIC_CODE(0x006b7f60, nfs::car::RBTractor::DeleteFrom08);
NFS_BIND_CODE(0x006b7f70, nfs::car::RBTractor::DeleteFrom48);
NFS_DIAGNOSTIC_CODE(0x006b7f70, nfs::car::RBTractor::DeleteFrom48);
NFS_BIND_CODE(0x006b7f80, nfs::car::RBTractor::DeleteFrom50);
NFS_DIAGNOSTIC_CODE(0x006b7f80, nfs::car::RBTractor::DeleteFrom50);
NFS_BIND_CODE(0x006b7f90, nfs::car::RBTractor::DeleteFrom58);
NFS_DIAGNOSTIC_CODE(0x006b7f90, nfs::car::RBTractor::DeleteFrom58);
NFS_BIND_CODE(0x006b7fa0, nfs::car::RBTractor::DeleteFrom68);
NFS_DIAGNOSTIC_CODE(0x006b7fa0, nfs::car::RBTractor::DeleteFrom68);
NFS_BIND_CODE(0x006b7fb0, nfs::car::RBTractor::DeleteFrom130);
NFS_DIAGNOSTIC_CODE(0x006b7fb0, nfs::car::RBTractor::DeleteFrom130);
NFS_BIND_CODE(0x006b7fc0, nfs::car::RBTractor::DeleteFrom194);
NFS_DIAGNOSTIC_CODE(0x006b7fc0, nfs::car::RBTractor::DeleteFrom194);
NFS_BIND_CODE(0x006b7fd0, nfs::car::RBTractor::DeleteFrom19C);
NFS_DIAGNOSTIC_CODE(0x006b7fd0, nfs::car::RBTractor::DeleteFrom19C);

namespace nfs::car {
__attribute__((noipa))
void* NFS_THISCALL ReadHitchTrailerInterface(const sim::RegisteredInterface* hitch) {
    static_assert(offsetof(RBTractor, trailerInterface) - offsetof(RBTractor, hitchTable) == 0x10);
    const auto* tractor = reinterpret_cast<const RBTractor*>(
        reinterpret_cast<const unsigned char*>(hitch) - offsetof(RBTractor, hitchTable));
    return tractor->trailerInterface;
}

__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadHitchArticulationActive(const sim::RegisteredInterface*) {
    constexpr auto offset = offsetof(RBTractor, articulationActive) - offsetof(RBTractor, hitchTable);
    asm volatile("movb %c0(%%ecx),%%al\n\tret" : : "i"(offset) : "eax");
}

const char* RBTractor::NativeTypeName() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_008ACC00));
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b7f50, nfs::car::RBTractor::NativeTypeName);
NFS_DIAGNOSTIC_CODE(0x006b7f50, nfs::car::RBTractor::NativeTypeName);

NFS_BIND_CODE(0x006b7f30, nfs::car::ReadHitchTrailerInterface);
NFS_DIAGNOSTIC_CODE(0x006b7f30, nfs::car::ReadHitchTrailerInterface);

NFS_BIND_CODE(0x006b7f40, nfs::car::ReadHitchArticulationActive);
NFS_DIAGNOSTIC_CODE(0x006b7f40, nfs::car::ReadHitchArticulationActive);
