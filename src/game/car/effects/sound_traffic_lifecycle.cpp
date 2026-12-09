#include "game/car/effects/soundtraffic.h"
#include "game/car/effects/soundcar.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::car {
namespace {
struct __attribute__((may_alias)) BehaviorOwner {
    unsigned unk_00;
    void* volatile bindings;
};
struct __attribute__((may_alias)) TrafficSourceTable {
    unsigned unk_00;
    void* NFS_THISCALL (*Next)(void*);
    unsigned char unk_08[0x68];
    void* NFS_THISCALL (*Source)(void*);
};
struct __attribute__((may_alias)) TrafficSource {
    const TrafficSourceTable* volatile table;
};
struct __attribute__((may_alias)) CreationParameters {
    unsigned unk_00;
    void* volatile parent;
};
struct __attribute__((may_alias)) DescriptionTable {
    unsigned char unk_00[0x44];
    void* NFS_THISCALL (*Description)(void*);
};
struct __attribute__((may_alias)) DescriptionSource {
    const DescriptionTable* volatile table;
};
static_assert(offsetof(BehaviorOwner, bindings) == 4);
static_assert(offsetof(TrafficSourceTable, Next) == 4);
static_assert(offsetof(TrafficSourceTable, Source) == 0x70);
static_assert(offsetof(CreationParameters, parent) == 4);
static_assert(offsetof(DescriptionTable, Description) == 0x44);

struct SoundTrafficConstruction {
    SoundTraffic* const traffic;
    void* const parameters;
    void* const mode;
    volatile bool baseCredit = false;

    static void Initialize(void* payload) {
        auto& state = *static_cast<SoundTrafficConstruction*>(payload);
        SoundCar::ConstructEntry(state.traffic, state.parameters, state.mode);
        auto& traffic = *state.traffic;
        void* owner = traffic.behaviorOwner;
        // Native6B47EE holds this owner before the derived table stores.
        asm volatile("" : "+r"(owner) :: "memory");
        traffic.primaryTable = NFS_AT(rdata_008ABF34, 0x138);
        traffic.secondaryTable = NFS_AT(rdata_008ABF34, 0x130);
        traffic.listenerTable = NFS_AT(rdata_008ABF34, 0x128);
        traffic.taskListenerTable = NFS_AT(rdata_008ABF34, 0x120);
        traffic.trafficSource = nullptr;
        void* bindings = static_cast<BehaviorOwner*>(owner)->bindings;
        // Native6B4816 observes the map before arming its sole base credit.
        asm volatile("" : "+r"(bindings) :: "memory");
        state.baseCredit = true;
        traffic.ResolveTrafficSource(bindings);
        state.baseCredit = false;
    }
    static void ReleaseBase(void* payload) {
        auto& state = *static_cast<SoundTrafficConstruction*>(payload);
        if (state.baseCredit) {
            state.baseCredit = false;
            SoundCar::DestroyEntry(state.traffic);
        }
    }
};

struct SoundTrafficCreation {
    volatile unsigned* const originalWord;
    void* result = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<SoundTrafficCreation*>(payload);
        // Native6B48F7 holds this input independently of its later overwrite.
        auto* parameters = reinterpret_cast<CreationParameters*>(*state.originalWord);
        asm volatile("" : "+r"(parameters) :: "memory");
        void* const parent = parameters->parent;
        const unsigned face = parent != nullptr
            ? reinterpret_cast<unsigned>(parent) + 0x2cu : 0u;
        // Native6B4909 still reads address +4 on its null-parent branch.
        void* const bindings = *reinterpret_cast<void* volatile*>(face + 4u);
        auto* const source = static_cast<DescriptionSource*>(
            stl::SortedFindValue8(bindings, CodeAddress(0x4040e0)));
        if (source == nullptr) {
            return;
        }
        auto* const table = source->table;
        void* const record = table->Description(source);
        unsigned name = *static_cast<const volatile unsigned*>(record);
        // Native6B4926 loads the record before either global comparison.
        asm volatile("" : "+r"(name) :: "memory");
        unsigned mode = 3;
        if (name == *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0092C4F0, 0))) {
            mode = 5;
        } else if (name == *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0092C504, 0))) {
            mode = 6;
        }
        void* const allocation = memory::FastMemAlloc(memory::kFastMem,
                                                      sizeof(SoundTraffic), nullptr);
        *state.originalWord = reinterpret_cast<unsigned>(allocation);
        // Native6B4955 publishes the physical input word before credit0.
        asm volatile("" ::: "memory");
        state.allocationCredit = true;
        if (allocation != nullptr) {
            state.result = SoundTraffic::ConstructEntry(allocation, parameters,
                                                        reinterpret_cast<void*>(mode));
        }
        state.allocationCredit = false;
    }
    static void ReleaseAllocation(void* payload) {
        auto& state = *static_cast<SoundTrafficCreation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            // Native87D5F5 reloads the actual overwritten caller word on unwind.
            void* const allocation = reinterpret_cast<void*>(*state.originalWord);
            memory::FastMem::ReleaseBlock(allocation, sizeof(SoundTraffic));
        }
    }
};
}  // namespace

void SoundTraffic::ResolveTrafficSource(void* bindings) {
    auto* const first = static_cast<TrafficSource*>(
        stl::SortedFindValue8(bindings, CodeAddress(0x4040d0)));
    if (first != nullptr) {
        auto* const second = static_cast<TrafficSource*>(first->table->Next(first));
        if (second != nullptr) {
            auto* const third = static_cast<TrafficSource*>(second->table->Next(second));
            // Native6A4108/6B4841 dereference the third reply without a null test.
            trafficSource = third->table->Source(third);
        }
    }
}
void* NFS_THISCALL SoundTraffic::ConstructEntry(void* self, void* parameters, void* mode) {
    SoundTrafficConstruction construction{static_cast<SoundTraffic*>(self), parameters, mode};
    platform::RunWithRuntimeCleanup(&SoundTrafficConstruction::Initialize,
                                   &SoundTrafficConstruction::ReleaseBase, &construction);
    return self;
}
void SoundTraffic::OnBehaviorChanged(const void* message) {
    // Native6A40C2 holds the original pointer before the base callback.
    asm volatile("" : "+r"(message) :: "memory");
    SoundCar::BehaviorChangedEntry(this, message);
    unsigned id = *static_cast<const volatile unsigned*>(message);
    asm volatile("" : "+r"(id) :: "memory");
    const unsigned trafficId = *reinterpret_cast<const volatile unsigned*>(
        NFS_AT(bss_0092C5E0, 0));
    if (id == trafficId) {
        void* owner = behaviorOwner;
        // Native6A40D8 reads the owner before clearing the derived source.
        asm volatile("" : "+r"(owner) :: "memory");
        trafficSource = nullptr;
        void* const bindings = static_cast<BehaviorOwner*>(owner)->bindings;
        ResolveTrafficSource(bindings);
    }
}
void NFS_THISCALL SoundTraffic::BehaviorChangedEntry(void* self, const void* message) {
    static_cast<SoundTraffic*>(self)->OnBehaviorChanged(message);
}
__attribute__((naked, noipa)) void NFS_THISCALL SoundTraffic::DestroyEntry(void*) {
    // Native6B48D0 preserves the caller frame in its direct SoundCar tail.
    asm volatile("jmp %P0" :: "i"(&SoundCar::DestroyEntry));
}
void* SoundTraffic::DeleteIncoming(SoundTraffic* traffic,
                                  const volatile unsigned char* originalFlags) {
    DestroyEntry(traffic);
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && traffic != nullptr) {
        memory::FastMemFree(memory::kFastMem, traffic, sizeof(*traffic), nullptr);
    }
    return traffic;
}
__attribute__((naked, noipa)) void* NFS_THISCALL SoundTraffic::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SoundTraffic::DeleteIncoming) : "memory");
}
void* SoundTraffic::CreateIncoming(volatile unsigned* originalWord) {
    SoundTrafficCreation creation{originalWord};
    platform::RunWithRuntimeCleanup(&SoundTrafficCreation::Build,
                                   &SoundTrafficCreation::ReleaseAllocation, &creation);
    return creation.result;
}
__attribute__((naked, noipa)) void* SoundTraffic::CreateEntry(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SoundTraffic::CreateIncoming) : "memory");
}

namespace {
#define SOUND_TRAFFIC_DELETE_TAIL(Name, Offset) \
    __attribute__((naked, noipa)) void* NFS_THISCALL Name(void*, unsigned) { \
        asm volatile("subl %0,%%ecx\n\tjmp %P1" \
                     :: "i"(Offset), "i"(&SoundTraffic::DeleteEntry) : "memory"); \
    }
SOUND_TRAFFIC_DELETE_TAIL(DeleteFromSecondary, 0x08)
SOUND_TRAFFIC_DELETE_TAIL(DeleteFromListener, 0x4c)
SOUND_TRAFFIC_DELETE_TAIL(DeleteFromTaskListener, 0x54)
#undef SOUND_TRAFFIC_DELETE_TAIL
}  // namespace
}  // namespace nfs::car

NFS_BIND_CODE(0x006b47c0, nfs::car::SoundTraffic::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b47c0, nfs::car::SoundTraffic::ConstructEntry);
NFS_BIND_CODE(0x006a40c0, nfs::car::SoundTraffic::BehaviorChangedEntry);
NFS_DIAGNOSTIC_CODE(0x006a40c0, nfs::car::SoundTraffic::BehaviorChangedEntry);
NFS_BIND_CODE(0x006b48d0, nfs::car::SoundTraffic::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b48d0, nfs::car::SoundTraffic::DestroyEntry);
NFS_BIND_CODE(0x006b48a0, nfs::car::SoundTraffic::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b48a0, nfs::car::SoundTraffic::DeleteEntry);
NFS_BIND_CODE(0x006b48e0, nfs::car::SoundTraffic::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b48e0, nfs::car::SoundTraffic::CreateEntry);
NFS_BIND_CODE(0x006b4870, nfs::car::DeleteFromSecondary);
NFS_DIAGNOSTIC_CODE(0x006b4870, nfs::car::DeleteFromSecondary);
NFS_BIND_CODE(0x006b4880, nfs::car::DeleteFromListener);
NFS_DIAGNOSTIC_CODE(0x006b4880, nfs::car::DeleteFromListener);
NFS_BIND_CODE(0x006b4890, nfs::car::DeleteFromTaskListener);
NFS_DIAGNOSTIC_CODE(0x006b4890, nfs::car::DeleteFromTaskListener);
