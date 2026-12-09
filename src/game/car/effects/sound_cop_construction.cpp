#include "game/audio/legacy/soundcop.h"
#include "game/car/effects/soundcar.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::audio {
namespace {
struct __attribute__((may_alias)) SoundCopResources {
    volatile unsigned primaryTable;
    unsigned char unk_04[4];
    volatile unsigned secondaryTable;
    unsigned char unk_0c[0x28];
    void* volatile behaviorOwner;
    unsigned char unk_38[0x14];
    volatile unsigned listenerTable;
    unsigned char unk_50[4];
    volatile unsigned taskListenerTable;
    unsigned char unk_58[0x40];
    void* volatile firstInterface;
    void* volatile secondInterface;
};
struct __attribute__((may_alias)) BehaviorOwner {
    unsigned unk_00;
    void* volatile bindings;
};
static_assert(offsetof(BehaviorOwner, bindings) == 4);
static_assert(offsetof(SoundCopResources, behaviorOwner) == 0x34);
static_assert(offsetof(SoundCopResources, listenerTable) == 0x4c);
static_assert(offsetof(SoundCopResources, taskListenerTable) == 0x54);
static_assert(offsetof(SoundCopResources, firstInterface) == 0x98);
static_assert(offsetof(SoundCopResources, secondInterface) == 0x9c);
static_assert(sizeof(SoundCopResources) == sizeof(SoundCop));

struct SoundCopConstruction {
    SoundCop* const cop;
    void* const parameters;
    volatile bool baseCredit = false;

    static void Initialize(void* payload) {
        auto& state = *static_cast<SoundCopConstruction*>(payload);
        car::SoundCar::ConstructEntry(state.cop, state.parameters, reinterpret_cast<void*>(2u));
        auto& resources = *reinterpret_cast<SoundCopResources*>(state.cop);
        void* owner = resources.behaviorOwner;
        // Native6B49C9 holds this owner before the four derived table stores.
        asm volatile("" : "+r"(owner) :: "memory");
        resources.primaryTable = NFS_AT(rdata_008ABF34, 0x180);
        resources.secondaryTable = NFS_AT(rdata_008ABF34, 0x178);
        resources.listenerTable = NFS_AT(rdata_008ABF34, 0x170);
        resources.taskListenerTable = NFS_AT(rdata_008ABF34, 0x168);
        void* bindings = static_cast<BehaviorOwner*>(owner)->bindings;
        // Native6B49E7 observes bindings before arming the sole base credit.
        asm volatile("" : "+r"(bindings) :: "memory");
        state.baseCredit = true;
        resources.firstInterface = stl::SortedFindValue8(bindings, CodeAddress(0x4038e0));
        owner = resources.behaviorOwner;
        bindings = static_cast<BehaviorOwner*>(owner)->bindings;
        resources.secondInterface = stl::SortedFindValue8(bindings, CodeAddress(0x620fd0));
        state.baseCredit = false;
    }
    static void ReleaseBase(void* payload) {
        auto& state = *static_cast<SoundCopConstruction*>(payload);
        if (state.baseCredit) {
            state.baseCredit = false;
            car::SoundCar::DestroyEntry(state.cop);
        }
    }
};

struct SoundCopCreation {
    const volatile unsigned* const originalWord;
    void* result = nullptr;
    void* allocation = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<SoundCopCreation*>(payload);
        state.allocation = memory::FastMemAlloc(memory::kFastMem, sizeof(SoundCop), nullptr);
        // Native6B4AC7 publishes the allocation before arming cleanup6B4ACC.
        asm volatile("" ::: "memory");
        state.allocationCredit = true;
        if (state.allocation != nullptr) {
            // Native6B4AD6 reads the actual argument only after allocation.
            void* const parameters = reinterpret_cast<void*>(*state.originalWord);
            state.result = SoundCop::ConstructEntry(state.allocation, parameters);
        }
        state.allocationCredit = false;
    }
    static void ReleaseAllocation(void* payload) {
        auto& state = *static_cast<SoundCopCreation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            memory::FastMem::ReleaseBlock(state.allocation, sizeof(SoundCop));
        }
    }
};
}  // namespace

void* NFS_THISCALL SoundCop::ConstructEntry(void* self, void* parameters) {
    SoundCopConstruction construction{static_cast<SoundCop*>(self), parameters};
    platform::RunWithRuntimeCleanup(&SoundCopConstruction::Initialize,
                                   &SoundCopConstruction::ReleaseBase, &construction);
    return self;
}
void* SoundCop::CreateIncoming(const volatile unsigned* originalWord) {
    SoundCopCreation creation{originalWord};
    platform::RunWithRuntimeCleanup(&SoundCopCreation::Build,
                                   &SoundCopCreation::ReleaseAllocation, &creation);
    return creation.result;
}
__attribute__((naked, noipa)) void* SoundCop::CreateEntry(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SoundCop::CreateIncoming) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x006b49a0, nfs::audio::SoundCop::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b49a0, nfs::audio::SoundCop::ConstructEntry);
NFS_BIND_CODE(0x006b4aa0, nfs::audio::SoundCop::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b4aa0, nfs::audio::SoundCop::CreateEntry);
