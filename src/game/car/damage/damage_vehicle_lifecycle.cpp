#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/sim/physics/collision_events.h"
#include "game/math/vectors/vector_constants.h"
#include "platform/debug_break.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/behavior_component.h"
#include "game/car/damage/damagevehicle.h"
#include "game/car/damage/damageracer.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message { unsigned* DamageParams_TypeName(unsigned*); }
namespace nfs::car {
void RemoveListener_6f8180(unsigned);
namespace {
using Word = unsigned __attribute__((may_alias));
void NFS_THISCALL ClearDamageTaskWord(DamageVehicle* owner) {
    // The four primary tables share this slot. A racer reads this same
    // cell as its float countdown, so preserve the native raw DWORD store.
    constexpr auto offset = offsetof(DamageVehicle, field_68);
    static_assert(offset == offsetof(DamageRacer, normalizedCountdown));
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned char*>(owner) + offset) = 0;
}
using Cleanup = void NFS_THISCALL(void*);
using Bind = void NFS_THISCALL(void*, unsigned, void*);
using Open = void* NFS_STDCALL(void*, void*);
using Adopt = void NFS_THISCALL(void*, void*);
using NewHead = void*();
using Query = void* NFS_THISCALL(void*);
using Notify = void NFS_THISCALL(void*);
using CloseBase = void* NFS_THISCALL(void*);

void* Offset(void* object, unsigned displacement) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(object) + displacement);
}
template <class T>
T Read(const void* object, unsigned displacement) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(object) + displacement);
}
void Write(void* object, unsigned displacement, unsigned value) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(object) + displacement) = value;
}
template <class Function>
Function* Slot(void* object, unsigned displacement) {
    return reinterpret_cast<Function*>(Read<Word>(Read<void*>(object, 0), displacement));
}
void BindListener(void* listener, void* registry, unsigned key) {
    Write(listener, 0, NFS_AT(sharedUnitAndBaseInterface, 4));
    Write(listener, 4, reinterpret_cast<unsigned>(registry));
    CodeAt<Bind>(0x005d7930u)(registry, key, listener);
}
}  // namespace

struct DamageVehicle::Lifetime {
    DamageVehicle* const owner;
    const bool nullableInterfaces;
    volatile int credit = -1;
    struct Stage {
        Lifetime& state;
        const int credit;
        static void Run(void* payload) {
            auto& stage = *static_cast<Stage*>(payload);
            DamageVehicle* const owner = stage.state.owner;
            switch (stage.credit) {
            case 5: CodeAt<Cleanup>(0x006b87a0u)(Offset(owner, 0xa8)); break;
            case 4: ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(Offset(owner, 0x70))); break;
            case 3:
                CodeAt<Cleanup>(0x00668450u)(
                    owner == nullptr && stage.state.nullableInterfaces ? nullptr : Offset(owner, 0x60));
                break;
            case 2:
                CodeAt<Cleanup>(0x0068b750u)(
                    owner == nullptr && stage.state.nullableInterfaces ? nullptr : Offset(owner, 0x58));
                break;
            case 1:
                CodeAt<Cleanup>(0x0068b6f0u)(
                    owner == nullptr && stage.state.nullableInterfaces ? nullptr : Offset(owner, 0x4c));
                break;
            case 0: ::nfs::attrib::Behavior::ReleaseBaseEntry(owner); break;
            }
        }
        static void Continue(void* payload) {
            Release(&static_cast<Stage*>(payload)->state);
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

void DamageVehicle::InstallInterfaceTables() {
    primaryTable = NFS_AT(rdata_008AD230, 0x9c);
    interfaceTable08 = NFS_AT(rdata_008AD230, 0x94);
    damageListenerTable = NFS_AT(rdata_008AD230, 0x70);
    collisionListenerTable = NFS_AT(rdata_008AD230, 0x6c);
    eventListenerTable = NFS_AT(rdata_008AD230, 0x60);
    sequencerListenerTable = NFS_AT(rdata_008AD230, 0x58);
}

void DamageVehicle::InitializeDamageData(void* heldHandle) {
    void* const data = Offset(this, 0x70);
    void* const opened = CodeAt<Open>(0x006a5700u)(heldHandle, nullptr);
    CodeAt<Adopt>(0x006a5360u)(data, opened);
    Write(this, 0x88, 0);
    Write(this, 0x98, 0);
    Write(this, 0x9c, ::nfs::math::vectorConstants.ReadZeroVectorBits(0));
    Write(this, 0xa0, ::nfs::math::vectorConstants.ReadZeroVectorBits(1));
    Write(this, 0xa4, ::nfs::math::vectorConstants.ReadZeroVectorBits(2));
}

void DamageVehicle::ResolveOwnerInterfaces(void* heldRegistry) {
    Write(this, 0x8c, reinterpret_cast<unsigned>(stl::SortedFindValue8(heldRegistry, CodeAddress<unsigned>(0x004039c0u))));
    void* registry = Read<void*>(Read<void*>(this, 0x34), 4);
    Write(this, 0x90, reinterpret_cast<unsigned>(stl::SortedFindValue8(registry, CodeAddress<unsigned>(0x004039f0u))));
    registry = Read<void*>(Read<void*>(this, 0x34), 4);
    Write(this, 0x94, reinterpret_cast<unsigned>(stl::SortedFindValue8(registry, CodeAddress<unsigned>(0x00404ff0u))));
    void* const source = Read<void*>(this, 0x34);
    sim::CollisionEvents::AddListener(Offset(this, 0x54), source,
                                    reinterpret_cast<const char*>(NFS_AT(rdata_008AD648)));
}

struct DamageVehicle::Construction {
    Lifetime lifetime;
    void* const source;
    static void Build(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        DamageVehicle* const owner = state.lifetime.owner;
        ::nfs::attrib::BehaviorComponent::ConstructEntry(owner, state.source, reinterpret_cast<void*>(2u));
        void* holder = Read<void*>(state.source, 4);
        asm volatile("" : "+r"(holder) : : "memory");
        state.lifetime.credit = 0;
        BindListener(Offset(owner, 0x4c), holder != nullptr ? Offset(holder, 0x10) : nullptr,
                     CodeAddress<unsigned>(0x00405000u));
        owner->damageListenerTable = NFS_AT(rdata_008AAF88, 0x158);
        owner->collisionListenerTable = NFS_AT(sharedBaseCollisionListenerTable);
        holder = Read<void*>(state.source, 4);
        asm volatile("" : "+r"(holder) : : "memory");
        state.lifetime.credit = 1;
        BindListener(Offset(owner, 0x58), holder != nullptr ? Offset(holder, 0x10) : nullptr,
                     CodeAddress<unsigned>(0x00620fd0u));
        owner->eventListenerTable = NFS_AT(rdata_008AAF88, 0x17c);
        state.lifetime.credit = 2;
        BindListener(Offset(owner, 0x60), owner != nullptr ? Offset(owner, 0x10) : nullptr,
                     CodeAddress<unsigned>(0x00668440u));
        owner->sequencerListenerTable = NFS_AT(cinematicEnrollmentDispatch);
        void* handle = Read<void*>(owner, 0x34);
        asm volatile("" : "+r"(handle) : : "memory");
        owner->eventListenerTable = NFS_AT(rdata_008AD230, 0x60);
        owner->sequencerListenerTable = NFS_AT(rdata_008AD230, 0x58);
        owner->damageListenerTable = NFS_AT(rdata_008AD230, 0x70);
        state.lifetime.credit = 3;
        owner->primaryTable = NFS_AT(rdata_008AD230, 0x9c);
        owner->interfaceTable08 = NFS_AT(rdata_008AD230, 0x94);
        owner->collisionListenerTable = NFS_AT(rdata_008AD230, 0x6c);
        Write(owner, 0x68, 0);
        owner->InitializeDamageData(handle);
        state.lifetime.credit = 4;
        void* head = CodeAt<NewHead>(0x006a57e0u)();
        owner->pendingDamageHead = head;
        Write(owner, 0xb0, 0);
        void* source = Read<void*>(owner, 0x34);
        asm volatile("" : "+r"(source) : : "memory");
        Write(owner, 0xb4, 0);
        void* registry = Read<void*>(source, 4);
        asm volatile("" : "+r"(registry) : : "memory");
        state.lifetime.credit = 5;
        owner->ResolveOwnerInterfaces(registry);
        state.lifetime.credit = -1;
    }
    static void Release(void* payload) {
        Lifetime::Release(&static_cast<Construction*>(payload)->lifetime);
    }
};

struct DamageVehicle::Destruction {
    Lifetime lifetime;
    static void Run(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        DamageVehicle* const owner = state.lifetime.owner;
        owner->InstallInterfaceTables();
        state.lifetime.credit = 5;
        RemoveListener_6f8180(reinterpret_cast<unsigned>(Offset(owner, 0x54)));
        void* registry = Read<void*>(Read<void*>(owner, 0x34), 4);
        void* target = stl::SortedFindValue8(registry, CodeAddress<unsigned>(0x00404ff0u));
        if (target != nullptr) {
            target = Slot<Query>(target, 0x10)(target);
            if (target != nullptr) Slot<Notify>(target, 0x64)(target);
        }
        state.lifetime.credit = 4;
        CodeAt<Cleanup>(0x006a62a0u)(Offset(owner, 0xa8));
        void* const head = Read<void*>(owner, 0xac);
        if (head != nullptr) memory::FastMemFree(memory::kFastMem, head, 0xcu, nullptr);
        owner->pendingDamageHead = nullptr;
        state.lifetime.credit = 3;
        ::nfs::attrib::HandleRelease(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(Offset(owner, 0x70)));
        owner->sequencerListenerTable = NFS_AT(sharedUnitAndBaseInterface, 4);
        registry = Read<void*>(owner, 0x64);
        asm volatile("" : "+r"(registry) : : "memory");
        state.lifetime.credit = 2;
        stl::SortedRemoveValue8(registry, Offset(owner, 0x60));
        owner->eventListenerTable = NFS_AT(sharedUnitAndBaseInterface, 4);
        registry = Read<void*>(owner, 0x5c);
        asm volatile("" : "+r"(registry) : : "memory");
        state.lifetime.credit = 1;
        stl::SortedRemoveValue8(registry, Offset(owner, 0x58));
        owner->damageListenerTable = NFS_AT(sharedUnitAndBaseInterface, 4);
        registry = Read<void*>(owner, 0x50);
        asm volatile("" : "+r"(registry) : : "memory");
        state.lifetime.credit = 0;
        stl::SortedRemoveValue8(registry, Offset(owner, 0x4c));
        state.lifetime.credit = -1;
        owner->primaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
        owner->interfaceTable08 = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
        CodeAt<CloseBase>(0x006ee930u)(owner);
    }
    static void Release(void* payload) {
        Lifetime::Release(&static_cast<Destruction*>(payload)->lifetime);
    }
};

void* NFS_THISCALL DamageVehicle::ConstructEntry(void* self, void* source, void*) {
    Construction state{{static_cast<DamageVehicle*>(self), false}, source};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::Release, &state);
    return self;
}
void NFS_THISCALL DamageVehicle::DestroyEntry(void* self) {
    Destruction state{{static_cast<DamageVehicle*>(self), true}};
    platform::RunWithRuntimeCleanup(Destruction::Run, Destruction::Release, &state);
}

struct DamageVehicle::Creation {
    volatile unsigned* const originalWord;
    void** const source;
    void* result = nullptr;
    volatile bool allocationCredit = false;
    static void Build(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        const void* record = Read<void*>(state.source, 0);
        message::DamageParams_TypeName(const_cast<unsigned*>(state.originalWord));
        if (Read<Word>(record, 4) == 0xa6b47facu) {
            unsigned name = Read<Word>(record, 0);
            asm volatile("" : "+r"(name) : : "memory");
            if (name != *state.originalWord) ::nfs::platform::BreakIntoDebugger();
        }
        void* allocation = memory::FastMemAlloc(memory::kFastMem, sizeof(DamageVehicle), nullptr);
        *state.originalWord = reinterpret_cast<unsigned>(allocation);
        asm volatile("" : "+r"(allocation) : : "memory");
        state.allocationCredit = true;
        if (allocation != nullptr) {
            unsigned char scratch[16];
            state.result = ConstructEntry(allocation, state.source, scratch);
        }
        state.allocationCredit = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        if (!state.allocationCredit) return;
        state.allocationCredit = false;
        memory::FastMem::ReleaseBlock(reinterpret_cast<void*>(*state.originalWord), sizeof(DamageVehicle));
    }
};
void* DamageVehicle::CreateIncoming(volatile unsigned* originalWord) {
    void** const source = reinterpret_cast<void**>(*originalWord);
    Creation state{originalWord, source};
    platform::RunWithRuntimeCleanup(Creation::Build, Creation::Release, &state);
    return state.result;
}
__attribute__((naked, noipa)) void* DamageVehicle::CreateEntry(void**) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[run]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [run] "i"(&DamageVehicle::CreateIncoming) : "memory");
}
void* DamageVehicle::DeleteIncoming(void* self, const volatile unsigned char* flags) {
    DestroyEntry(self);
    if ((*flags & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, sizeof(DamageVehicle), nullptr);
    }
    return self;
}
__attribute__((naked, noipa)) void* NFS_THISCALL DamageVehicle::DeleteEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [run] "i"(&DamageVehicle::DeleteIncoming) : "memory");
}
#define DAMAGE_DELETE_ADJUSTER(Name, Displacement) \
    __attribute__((naked, noipa)) void* NFS_THISCALL DamageVehicle::Name(void*, unsigned) { \
        asm volatile("sub $%c[offset],%%ecx\n\tjmp %P[target]" \
                     : : [offset] "i"(Displacement), [target] "i"(&DamageVehicle::DeleteEntry) : "memory"); \
    }
DAMAGE_DELETE_ADJUSTER(DeleteFrom08, 0x08)
DAMAGE_DELETE_ADJUSTER(DeleteFrom4C, 0x4c)
DAMAGE_DELETE_ADJUSTER(DeleteFrom58, 0x58)
DAMAGE_DELETE_ADJUSTER(DeleteFrom60, 0x60)
#undef DAMAGE_DELETE_ADJUSTER
}  // namespace nfs::car

NFS_BIND_CODE(0x006b9920, nfs::car::DamageVehicle::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b9920, nfs::car::DamageVehicle::ConstructEntry);
NFS_BIND_CODE(0x006b87d0, nfs::car::DamageVehicle::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b87d0, nfs::car::DamageVehicle::DestroyEntry);
NFS_BIND_CODE(0x006bacc0, nfs::car::DamageVehicle::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006bacc0, nfs::car::DamageVehicle::CreateEntry);
NFS_BIND_CODE(0x006b9af0, nfs::car::DamageVehicle::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b9af0, nfs::car::DamageVehicle::DeleteEntry);
NFS_BIND_CODE(0x006b89c0, nfs::car::DamageVehicle::DeleteFrom08);
NFS_DIAGNOSTIC_CODE(0x006b89c0, nfs::car::DamageVehicle::DeleteFrom08);
NFS_BIND_CODE(0x006b89d0, nfs::car::DamageVehicle::DeleteFrom4C);
NFS_DIAGNOSTIC_CODE(0x006b89d0, nfs::car::DamageVehicle::DeleteFrom4C);
NFS_BIND_CODE(0x006b89e0, nfs::car::DamageVehicle::DeleteFrom58);
NFS_DIAGNOSTIC_CODE(0x006b89e0, nfs::car::DamageVehicle::DeleteFrom58);
NFS_BIND_CODE(0x006b89f0, nfs::car::DamageVehicle::DeleteFrom60);
NFS_DIAGNOSTIC_CODE(0x006b89f0, nfs::car::DamageVehicle::DeleteFrom60);

NFS_BIND_CODE(0x0068cba0, nfs::car::ClearDamageTaskWord);
NFS_DIAGNOSTIC_CODE(0x0068cba0, nfs::car::ClearDamageTaskWord);
