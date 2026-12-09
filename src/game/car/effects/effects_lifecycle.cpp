#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/sim/physics/collision_events.h"
#include "game/car/effects/effects.h"
#include "game/attrib/legacy/behavior.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/effect.h"
#include "game/sim/registered_interface.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
void RemoveListener_6f8180(unsigned);

namespace {
using Word = unsigned __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
struct __attribute__((may_alias)) EffectsResources {
    attrib::Behavior behavior;
    sim::RegisteredInterface listener;
    attrib::CollectionRef primaryReference;
    unsigned char unknown5c[0x14];
    attrib::CollectionRef secondaryReference;
    unsigned char unknown7c[0x14];
    sim::SimEffect effect;
    unsigned volatile unknownE8;
};
static_assert(offsetof(EffectsResources, listener) == 0x48);
static_assert(offsetof(EffectsResources, primaryReference) == 0x50);
static_assert(offsetof(EffectsResources, secondaryReference) == 0x70);
static_assert(offsetof(EffectsResources, effect) == 0x90);
static_assert(offsetof(EffectsResources, unknownE8) == 0xe8);
static_assert(sizeof(EffectsResources) == sizeof(Effects));

template<class T>
T Read(const void* storage, unsigned offset = 0) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(storage) + offset);
}
void Store(void* storage, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(storage) + offset) = value;
}
template<class Function>
Function* Slot(void* receiver, unsigned offset) {
    void* const table = Read<Pointer>(receiver);
    return Read<Function*>(table, offset);
}
EffectsResources* Resources(Effects* effects) {
    return reinterpret_cast<EffectsResources*>(effects);
}
void PublishTables(Effects* effects) {
    Store(effects, 0, NFS_AT(rdata_008AB3B8));
    Store(effects, 8, NFS_AT(rdata_008AB3A0, 0xcu));
    Store(effects, 0x48, NFS_AT(rdata_008AB3A0, 8u));
}
void ReleaseReference(attrib::CollectionRef& reference) {
    if (Read<Pointer>(&reference, 8) != nullptr) reference.Release();
}
}  // namespace

struct Effects::Construction {
    Effects* effects;
    void* parameters;
    volatile int credit = -1;

    void InitializeStorage() {
        Store(effects, 0x48, NFS_AT(sharedBaseCollisionListenerTable));
        PublishTables(effects);
        Store(effects, 0x4c, 0);
        credit = 0;
        for (unsigned offset = 0x50; offset <= 0x8c; offset += 4) Store(effects, offset, 0);
    }
    void InitializeEffect() {
        void* owner = Read<Pointer>(parameters, 4);
        asm volatile("" : "+r"(owner) : : "memory");
        credit = 2;
        void* const interface = owner != nullptr
            ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner) + 0x2cu) : nullptr;
        using Query = void* NFS_THISCALL(void*);
        void* const description = Slot<Query>(interface, 0x44)(interface);
        const unsigned key = Read<Word>(description, 4);
        void* const source = Slot<Query>(interface, 0x70)(interface);
        sim::SimEffect::Initialize(&Resources(effects)->effect, source, key);
    }
    static void Build(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        attrib::Behavior::ConstructEntry(state.effects, state.parameters, 0);
        state.InitializeStorage();
        state.InitializeEffect();
        void* owner = Read<Pointer>(state.effects, 0x34);
        asm volatile("" : "+r"(owner) : : "memory");
        state.credit = 3;
        Resources(state.effects)->unknownE8 = 0;
        sim::CollisionEvents::AddListener(&Resources(state.effects)->listener, owner,
            reinterpret_cast<const char*>(NFS_AT(rdata_008AB3A0)));
        state.credit = -1;
    }
    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        auto* const resources = Resources(state.effects);
        switch (credit) {
        case 3: resources->effect.Destroy(); break;
        case 2: ReleaseReference(resources->secondaryReference); break;
        case 1: ReleaseReference(resources->primaryReference); break;
        case 0: attrib::Behavior::ReleaseBaseEntry(state.effects); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, &state);
        }
    }
};

struct Effects::Destruction {
    Effects* effects;
    volatile int credit = -1;
    void* reply = nullptr;

    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        auto* const resources = Resources(state.effects);
        PublishTables(state.effects);
        state.credit = 3;
        RemoveListener_6f8180(reinterpret_cast<unsigned>(&resources->listener));
        state.credit = 2;
        resources->effect.Destroy();
        void* held = Read<Pointer>(&resources->secondaryReference, 8);
        asm volatile("" : "+r"(held) : : "memory");
        state.credit = 1;
        if (held != nullptr) resources->secondaryReference.Release();
        held = Read<Pointer>(&resources->primaryReference, 8);
        asm volatile("" : "+r"(held) : : "memory");
        state.credit = 0;
        if (held != nullptr) resources->primaryReference.Release();
        state.credit = -1;
        state.reply = attrib::Behavior::ReleaseBaseEntry(state.effects);
    }
    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        auto* const resources = Resources(state.effects);
        switch (credit) {
        case 3: resources->effect.Destroy(); break;
        case 2: ReleaseReference(resources->secondaryReference); break;
        case 1: ReleaseReference(resources->primaryReference); break;
        case 0: state.reply = attrib::Behavior::ReleaseBaseEntry(state.effects); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, &state);
        }
    }
};

void* NFS_THISCALL Effects::ConstructEntry(void* storage, void* parameters) {
    auto* const effects = static_cast<Effects*>(storage);
    Construction construction{effects, parameters};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::ReleaseRemaining,
                                    &construction);
    return effects;
}
void* NFS_THISCALL Effects::DestroyEntry(void* storage) {
    Destruction destruction{static_cast<Effects*>(storage)};
    platform::RunWithRuntimeCleanup(Destruction::DestroyMembers, Destruction::ReleaseRemaining,
                                    &destruction);
    return destruction.reply;
}
void* Effects::DeleteIncoming(Effects* effects, const volatile unsigned char* originalFlags) {
    DestroyEntry(effects);
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && effects != nullptr) {
        memory::FastMemFree(memory::kFastMem, effects, sizeof(*effects), nullptr);
    }
    return effects;
}
__attribute__((naked, noipa)) void* NFS_THISCALL Effects::DeleteEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&Effects::DeleteIncoming) : "memory");
}
__attribute__((naked, noipa)) void* NFS_THISCALL Effects::DeleteInterfaceEntry(void*, unsigned) {
    asm volatile("sub $8,%%ecx\n\tjmp %P0" :: "i"(&Effects::DeleteEntry) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0069b900, nfs::car::Effects::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0069b900, nfs::car::Effects::ConstructEntry);
NFS_BIND_CODE(0x0069ba10, nfs::car::Effects::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0069ba10, nfs::car::Effects::DestroyEntry);
NFS_BIND_CODE(0x006a79f0, nfs::car::Effects::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006a79f0, nfs::car::Effects::DeleteEntry);
NFS_BIND_CODE(0x0069ba00, nfs::car::Effects::DeleteInterfaceEntry);
NFS_DIAGNOSTIC_CODE(0x0069ba00, nfs::car::Effects::DeleteInterfaceEntry);
NFS_BIND_CODE(0x0069bd70, nfs::car::Effects::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0069bd70, nfs::car::Effects::DestroyEntry);
NFS_BIND_CODE(0x0069be00, nfs::car::Effects::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0069be00, nfs::car::Effects::DestroyEntry);
NFS_BIND_CODE(0x006a82e0, nfs::car::Effects::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006a82e0, nfs::car::Effects::DestroyEntry);
NFS_BIND_CODE(0x006a83a0, nfs::car::Effects::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006a83a0, nfs::car::Effects::DestroyEntry);
NFS_BIND_CODE(0x006a85a0, nfs::car::Effects::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006a85a0, nfs::car::Effects::DestroyEntry);
