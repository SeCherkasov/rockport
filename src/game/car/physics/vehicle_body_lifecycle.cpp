#include "game/attrib/database/attribute_entries.h"
#include "game/math/vectors/vector_constants.h"
#include "game/car/physics/rbvehicle.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/car/physics/body_creation.h"
#include "game/sim/registered_interface.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "platform/win32/collidewatch.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
void* NFS_THISCALL Construct_6b59f0(void*, void*, void*);
void NFS_THISCALL Destruct_6b7720(void*);

namespace {
using Word = unsigned __attribute__((may_alias));
using Open = void* NFS_THISCALL(void*, void*, void*);
using Adopt = void NFS_THISCALL(void*, void*);
using Initialize = void NFS_THISCALL(void*, void*, void*, void*);

void* Offset(void* object, unsigned displacement) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(object) + displacement);
}
template <class T>
T Read(const void* object, unsigned displacement) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(object) + displacement);
}
void Write(void* object, unsigned displacement, unsigned word) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(object) + displacement) = word;
}
}  // namespace

// The normal destructor and constructor unwind have different top credits.
// A nested boundary retains every remaining action if an action itself unwinds.
struct RBVehicle::Lifetime {
    RBVehicle* const owner;
    const bool nullableListener;
    volatile int credit = -1;

    struct Stage {
        Lifetime& lifetime;
        const int credit;
        static void Run(void* payload) {
            auto& stage = *static_cast<Stage*>(payload);
            auto& state = stage.lifetime;
            if (stage.credit == 3) {
                ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(Offset(state.owner, 0x180)));
            } else if (stage.credit == 2) {
                ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(Offset(state.owner, 0x140)));
            } else if (stage.credit == 1) {
                void* listener = state.nullableListener && state.owner == nullptr
                    ? nullptr : Offset(state.owner, 0x130);
                sim::RegisteredInterface::ReleaseStorage(listener);
            } else {
                Destruct_6b7720(state.owner);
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

void RBVehicle::InstallInterfaceTables() {
    primaryTable = NFS_AT(rdata_008AC938);
    interfaceTable_08 = NFS_AT(rdata_008AC788, 0x1a4);
    interfaceTable_48 = NFS_AT(rdata_008AC788, 0xf8);
    interfaceTable_50 = NFS_AT(rdata_008AC788, 0x50);
    interfaceTable_58 = NFS_AT(rdata_008AC788, 0x4c);
    interfaceTable_60 = NFS_AT(rdata_008AC788, 0x14);
    interfaceTable_64 = NFS_AT(rdata_008AC788, 0x10);
    interfaceTable_68 = NFS_AT(rdata_008AC788);
}

void RBVehicle::InitializeMotionState() {
    Write(this, 0x16c, 0);
    *reinterpret_cast<volatile unsigned char*>(Offset(this, 0x170)) = 1;
    Write(this, 0x174, 0);
    Write(this, 0x178, 0);
    Write(this, 0x17c, 0);
    CodeAt<Initialize>(0x00407d50u)(Offset(this, 0x180), nullptr, nullptr, nullptr);
}

void RBVehicle::ResolveInterfaces(void* heldRegistry, const void* heldSettings) {
    void* first = stl::SortedFindValue8(heldRegistry, CodeAddress<unsigned>(0x004040e0u));
    Write(this, 0x138, reinterpret_cast<unsigned>(first));
    void* secondRegistry = Read<void*>(Read<void*>(this, 0x34), 4);
    void* second = stl::SortedFindValue8(secondRegistry, CodeAddress<unsigned>(0x00404040u));
    Write(this, 0x13c, reinterpret_cast<unsigned>(second));
    const void* carried = Read<void*>(heldSettings, 0x30);
    Write(this, 0x158, carried != nullptr ? Read<Word>(carried, 0x2c) : 0u);
}

struct RBVehicle::Construction {
    Lifetime lifetime;
    void* const heldOwner;
    void* const heldSettings;

    static void Build(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        RBVehicle* const owner = state.lifetime.owner;
        Construct_6b59f0(owner, state.heldOwner, state.heldSettings);
        void* holder = Read<void*>(state.heldOwner, 4);
        // Native 6B7AFF observes the holder before arming base credit 0.
        asm volatile("" : "+r"(holder) : : "memory");
        state.lifetime.credit = 0;
        void* container = holder != nullptr ? Offset(holder, 0x10) : nullptr;
        owner->listenerTable = NFS_AT(sharedUnitAndBaseInterface, 4);
        owner->listenerRegistry = container;
        stl::SortedInsert8(container, CodeAddress<unsigned>(0x004039e0u), Offset(owner, 0x130));
        owner->listenerTable = NFS_AT(rdata_008AAF88, 0xb8);
        void* handle = Read<void*>(owner, 0x34);
        // The held handle is read before the final listener table publication.
        asm volatile("" : "+r"(handle) : : "memory");
        owner->listenerTable = NFS_AT(rdata_008AC938, 0x58);
        state.lifetime.credit = 1;
        owner->InstallInterfaceTables();
        Write(owner, 0x138, 0);
        Write(owner, 0x13c, 0);
        void* stream = Offset(owner, 0x140);
        void* opened = CodeAt<Open>(0x00674c40u)(stream, handle, nullptr);
        CodeAt<Adopt>(0x00674d20u)(stream, opened);
        Write(owner, 0x154, 0);
        Write(owner, 0x15c, 0);
        Write(owner, 0x160, ::nfs::math::vectorConstants.ReadZeroVectorBits(0));
        Write(owner, 0x164, ::nfs::math::vectorConstants.ReadZeroVectorBits(1));
        Write(owner, 0x168, ::nfs::math::vectorConstants.ReadZeroVectorBits(2));
        state.lifetime.credit = 2;
        owner->InitializeMotionState();
        void* registry = Read<void*>(Read<void*>(owner, 0x34), 4);
        // The first lookup's registry is held before the instance credit is armed.
        asm volatile("" : "+r"(registry) : : "memory");
        state.lifetime.credit = 3;
        owner->ResolveInterfaces(registry, state.heldSettings);
        state.lifetime.credit = -1;
    }
    static void Release(void* payload) {
        Lifetime::Release(&static_cast<Construction*>(payload)->lifetime);
    }
};

struct RBVehicle::Destruction {
    Lifetime lifetime;
    static void Run(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        RBVehicle* const owner = state.lifetime.owner;
        ::nfs::attrib::HandleRelease(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(Offset(owner, 0x180)));
        state.lifetime.credit = 1;
        ::nfs::attrib::HandleRelease(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(Offset(owner, 0x140)));
        state.lifetime.credit = 0;
        void* listener = owner != nullptr ? Offset(owner, 0x130) : nullptr;
        Write(listener, 0, NFS_AT(sharedUnitAndBaseInterface, 4));
        void* registry = Read<void*>(listener, 4);
        stl::SortedRemoveValue8(registry, listener);
        state.lifetime.credit = -1;
        Destruct_6b7720(owner);
    }
    static void Release(void* payload) {
        Lifetime::Release(&static_cast<Destruction*>(payload)->lifetime);
    }
};

void* RBVehicle::ConstructIncoming(void* self, volatile unsigned* originalWords) {
    void* second = reinterpret_cast<void*>(originalWords[1]);
    asm volatile("" : "+r"(second) : : "memory");
    void* const first = reinterpret_cast<void*>(originalWords[0]);
    NoteCarBorn();
    Construction state{{static_cast<RBVehicle*>(self), false}, first, second};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::Release, &state);
    return self;
}

__attribute__((naked, noipa)) void* NFS_THISCALL RBVehicle::ConstructEntry(void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : [run] "i"(&RBVehicle::ConstructIncoming) : "memory");
}

void NFS_THISCALL RBVehicle::DestroyEntry(void* self) {
    Destruction state{{static_cast<RBVehicle*>(self), true, 2}};
    platform::RunWithRuntimeCleanup(Destruction::Run, Destruction::Release, &state);
}
void* RBVehicle::CreateIncoming(volatile unsigned* originalWord) {
    return body_creation::Create<RBVehicle>(originalWord);
}
__attribute__((naked, noipa)) void* RBVehicle::CreateEntry(void**) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[run]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [run] "i"(&RBVehicle::CreateIncoming) : "memory");
}
void* RBVehicle::DeleteIncoming(void* self, const volatile unsigned char* flags) {
    NoteCarGone();
    DestroyEntry(self);
    if ((*flags & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, sizeof(RBVehicle), nullptr);
    }
    return self;
}
__attribute__((naked, noipa)) void* NFS_THISCALL RBVehicle::DeleteEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [run] "i"(&RBVehicle::DeleteIncoming) : "memory");
}

#define VEHICLE_DELETE_ADJUSTER(Name, Offset) \
    __attribute__((naked, noipa)) void* NFS_THISCALL RBVehicle::Name(void*, unsigned) { \
        asm volatile("sub $%c[offset],%%ecx\n\tjmp %P[target]" \
                     : : [offset] "i"(Offset), [target] "i"(&RBVehicle::DeleteEntry) : "memory"); \
    }
VEHICLE_DELETE_ADJUSTER(DeleteFrom08, 0x08)
VEHICLE_DELETE_ADJUSTER(DeleteFrom48, 0x48)
VEHICLE_DELETE_ADJUSTER(DeleteFrom50, 0x50)
VEHICLE_DELETE_ADJUSTER(DeleteFrom58, 0x58)
VEHICLE_DELETE_ADJUSTER(DeleteFrom68, 0x68)
VEHICLE_DELETE_ADJUSTER(DeleteFrom130, 0x130)
#undef VEHICLE_DELETE_ADJUSTER

}  // namespace nfs::car

NFS_BIND_CODE(0x006b7ad0, nfs::car::RBVehicle::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b7ad0, nfs::car::RBVehicle::ConstructEntry);
NFS_BIND_CODE(0x006b7d80, nfs::car::RBVehicle::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b7d80, nfs::car::RBVehicle::DestroyEntry);
NFS_BIND_CODE(0x006b9490, nfs::car::RBVehicle::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b9490, nfs::car::RBVehicle::CreateEntry);
NFS_BIND_CODE(0x006b9590, nfs::car::RBVehicle::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b9590, nfs::car::RBVehicle::DeleteEntry);
NFS_BIND_CODE(0x006b7d10, nfs::car::RBVehicle::DeleteFrom08);
NFS_DIAGNOSTIC_CODE(0x006b7d10, nfs::car::RBVehicle::DeleteFrom08);
NFS_BIND_CODE(0x006b7d20, nfs::car::RBVehicle::DeleteFrom48);
NFS_DIAGNOSTIC_CODE(0x006b7d20, nfs::car::RBVehicle::DeleteFrom48);
NFS_BIND_CODE(0x006b7d30, nfs::car::RBVehicle::DeleteFrom50);
NFS_DIAGNOSTIC_CODE(0x006b7d30, nfs::car::RBVehicle::DeleteFrom50);
NFS_BIND_CODE(0x006b7d40, nfs::car::RBVehicle::DeleteFrom58);
NFS_DIAGNOSTIC_CODE(0x006b7d40, nfs::car::RBVehicle::DeleteFrom58);
NFS_BIND_CODE(0x006b7d50, nfs::car::RBVehicle::DeleteFrom68);
NFS_DIAGNOSTIC_CODE(0x006b7d50, nfs::car::RBVehicle::DeleteFrom68);
NFS_BIND_CODE(0x006b7d60, nfs::car::RBVehicle::DeleteFrom130);
NFS_DIAGNOSTIC_CODE(0x006b7d60, nfs::car::RBVehicle::DeleteFrom130);
