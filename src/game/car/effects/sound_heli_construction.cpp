#include "game/car/parts/draw_vehicle_interface_tables.h"
#include "game/attrib/behavior_component.h"
#include "game/sim/packet_dispatch.h"
#include "game/car/effects/soundheli.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/registered_interface.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
void* NFS_THISCALL PostCounted_6f4400(void*, unsigned, const void*);

namespace {
struct __attribute__((may_alias)) SoundHeliParameters {
    unsigned unk_00;
    void* volatile owner;
};
struct __attribute__((may_alias)) SoundHeliOwnerTable {
    unsigned char unk_00[0x44];
    void* NFS_THISCALL (*Description)(void*);
    unsigned char unk_48[0x28];
    unsigned NFS_THISCALL (*Identifier)(void*);
};
struct __attribute__((may_alias)) SoundHeliOwner {
    const SoundHeliOwnerTable* volatile table;
    void* volatile bindings;
};
struct __attribute__((may_alias)) SoundHeliResources {
    volatile unsigned primaryTable;
    unsigned char unk_04[4];
    volatile unsigned secondaryTable;
    unsigned char unk_0c[0x28];
    void* volatile behaviorOwner;
    unsigned char unk_38[0x14];
    sim::RegisteredInterface listener;
    void* volatile service;
    unsigned char unk_58[4];
    void* volatile soundSource;
};
struct SoundHeliServiceDescription {
    volatile unsigned table;
    unsigned first;
    unsigned second;
};
static_assert(offsetof(SoundHeliParameters, owner) == 4);
static_assert(offsetof(SoundHeliOwner, bindings) == 4);
static_assert(offsetof(SoundHeliOwnerTable, Description) == 0x44);
static_assert(offsetof(SoundHeliOwnerTable, Identifier) == 0x70);
static_assert(offsetof(SoundHeliResources, behaviorOwner) == 0x34);
static_assert(offsetof(SoundHeliResources, listener) == 0x4c);
static_assert(offsetof(SoundHeliResources, service) == 0x54);
static_assert(offsetof(SoundHeliResources, soundSource) == 0x5c);
static_assert(sizeof(SoundHeliResources) == sizeof(SoundHeli));
static_assert(sizeof(SoundHeliServiceDescription) == 12);

// Native6A4A73..88 publishes the address of the actual outgoing hash word
// into the original constructor argument, then writes the hash in that word.
__attribute__((naked, noipa)) void* PublishSoundHeliService(
    void*, volatile unsigned*, const SoundHeliServiceDescription*, volatile int*) {
    asm volatile("movl 4(%%esp),%%ecx\n\tmovl 8(%%esp),%%edx\n\t"
                 "movl 12(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movl 24(%%esp),%%eax\n\tmovl $2,(%%eax)\n\t"
                 "movl %%esp,(%%edx)\n\tmovl $0xa3f44e2e,(%%esp)\n\t"
                 "call %P0\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&PostCounted_6f4400) : "memory");
}

struct SoundHeliConstruction {
    SoundHeli* const helicopter;
    volatile unsigned* const originalWord;
    SoundHeliParameters* const parameters;
    SoundHeliServiceDescription description{};
    volatile int credit = -1;

    SoundHeliResources& Resources() const {
        return *reinterpret_cast<SoundHeliResources*>(helicopter);
    }
    static void Initialize(void* payload) {
        auto& state = *static_cast<SoundHeliConstruction*>(payload);
        ::nfs::attrib::BehaviorComponent::ConstructEntry(state.helicopter, state.parameters, nullptr);
        void* owner = state.parameters->owner;
        // Native6A49EE observes the held parameter before arming base cleanup.
        asm volatile("" : "+r"(owner) :: "memory");
        state.credit = 0;
        auto& resources = state.Resources();
        void* const registry = owner != nullptr
            ? static_cast<unsigned char*>(owner) + 0x10 : nullptr;
        resources.listener.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        resources.listener.registry = registry;
        stl::SortedInsert8(registry, CodeAddress(0x5dbd40), &resources.listener);
        resources.listener.table = ::nfs::car::kSoundSecondaryListener.Address();
        void* behaviorOwner = resources.behaviorOwner;
        // Native6A4A1D holds this owner before planting final tables.
        asm volatile("" : "+r"(behaviorOwner) :: "memory");
        resources.primaryTable = NFS_AT(rdata_008ABA10, 0x54);
        resources.secondaryTable = NFS_AT(rdata_008ABA10, 0x4c);
        resources.listener.table = NFS_AT(rdata_008ABA10, 0x44);
        resources.service = nullptr;
        void* bindings = static_cast<SoundHeliOwner*>(behaviorOwner)->bindings;
        // Native6A4A36 reads bindings before the listener credit is armed.
        asm volatile("" : "+r"(bindings) :: "memory");
        state.credit = 1;
        resources.soundSource = stl::SortedFindValue8(bindings, CodeAddress(0x4040e0));
        void* const heldOwner = resources.behaviorOwner;
        const auto* table = static_cast<SoundHeliOwner*>(heldOwner)->table;
        void* const reading = table->Description(heldOwner);
        table = static_cast<SoundHeliOwner*>(heldOwner)->table;
        // Native6A4A55 reads the refreshed table before the description word.
        asm volatile("" : "+r"(table) :: "memory");
        unsigned first = *reinterpret_cast<const volatile unsigned*>(
            static_cast<const unsigned char*>(reading) + 4);
        asm volatile("" : "+r"(first) :: "memory");
        const unsigned second = table->Identifier(heldOwner);
        state.description.table = ::nfs::car::kSoundHeliServicePacket.Address();
        state.description.first = first;
        state.description.second = second;
        resources.service = PublishSoundHeliService(
            state.helicopter, state.originalWord, &state.description, &state.credit);
        // Native returns without executing the unwind-only packet/listener/base actions.
        state.credit = -1;
    }
    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<SoundHeliConstruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 2: ::nfs::sim::PacketDispatch::RestoreBaseTable(state.description.table); break;
        case 1: sim::RegisteredInterface::ReleaseStorage(&state.Resources().listener); break;
        case 0: ::nfs::attrib::Behavior::ReleaseBaseEntry(state.helicopter); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<SoundHeliConstruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};

struct SoundHeliCreation {
    const volatile unsigned* const originalWord;
    void* result = nullptr;
    void* allocation = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<SoundHeliCreation*>(payload);
        state.allocation = memory::FastMemAlloc(memory::kFastMem, sizeof(SoundHeli), nullptr);
        asm volatile("" ::: "memory");
        state.allocationCredit = true;
        if (state.allocation != nullptr) {
            // Native6B09F3 reloads the actual argument after the allocator callback.
            void* const parameters = reinterpret_cast<void*>(*state.originalWord);
            state.result = SoundHeli::ConstructEntry(state.allocation, parameters);
        }
        state.allocationCredit = false;
    }
    static void ReleaseAllocation(void* payload) {
        auto& state = *static_cast<SoundHeliCreation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            memory::FastMem::ReleaseBlock(state.allocation, sizeof(SoundHeli));
        }
    }
};
}  // namespace

void* SoundHeli::ConstructIncoming(SoundHeli* helicopter, volatile unsigned* originalWord) {
    auto* const parameters = reinterpret_cast<SoundHeliParameters*>(*originalWord);
    SoundHeliConstruction construction{helicopter, originalWord, parameters};
    platform::RunWithRuntimeCleanup(&SoundHeliConstruction::Initialize,
                                   &SoundHeliConstruction::ReleaseRemaining, &construction);
    return helicopter;
}
__attribute__((naked, noipa)) void* NFS_THISCALL SoundHeli::ConstructEntry(void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SoundHeli::ConstructIncoming) : "memory");
}
void* SoundHeli::CreateIncoming(const volatile unsigned* originalWord) {
    SoundHeliCreation creation{originalWord};
    platform::RunWithRuntimeCleanup(&SoundHeliCreation::Build,
                                   &SoundHeliCreation::ReleaseAllocation, &creation);
    return creation.result;
}
__attribute__((naked, noipa)) void* SoundHeli::CreateEntry(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SoundHeli::CreateIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a49c0, nfs::car::SoundHeli::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006a49c0, nfs::car::SoundHeli::ConstructEntry);
NFS_BIND_CODE(0x006b09c0, nfs::car::SoundHeli::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b09c0, nfs::car::SoundHeli::CreateEntry);
