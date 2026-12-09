#include "game/car/effects/soundracer.h"
#include "game/car/effects/soundcar.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::car {
namespace {
struct __attribute__((may_alias)) BehaviorOwner {
    unsigned char unk_00[4];
    void* volatile bindings;
};
static_assert(offsetof(BehaviorOwner, bindings) == 4);

struct __attribute__((may_alias)) ServiceModeTable {
    unsigned unk_00;
    unsigned char NFS_THISCALL (*TestModeOne)(void*);
    unsigned unk_08[2];
    unsigned char NFS_THISCALL (*TestModeTwo)(void*);
};
static_assert(offsetof(ServiceModeTable, TestModeOne) == 4);
static_assert(offsetof(ServiceModeTable, TestModeTwo) == 0x10);
struct __attribute__((may_alias)) ServiceModeSource {
    const ServiceModeTable* volatile table;
};
struct __attribute__((may_alias)) TireTable {
    unsigned unk_00;
    unsigned char NFS_THISCALL (*Query)(void*, unsigned);
};
static_assert(offsetof(TireTable, Query) == 4);
struct __attribute__((may_alias)) TireSource {
    const TireTable* volatile table;
};
struct __attribute__((may_alias)) ServiceOutput {
    unsigned char unk_00[0xdc];
    volatile unsigned serviceMode;
};
static_assert(offsetof(ServiceOutput, serviceMode) == 0xdc);

void* Bind(void* owner, unsigned key) {
    void* const bindings = static_cast<BehaviorOwner*>(owner)->bindings;
    return stl::SortedFindValue8(bindings, key);
}

struct SoundRacerConstruction {
    SoundRacer* const racer;
    void* const source;
    void* const extra;
    volatile bool baseCredit = false;

    static void Initialize(void* payload) {
        auto& state = *static_cast<SoundRacerConstruction*>(payload);
        auto& racer = *state.racer;
        SoundCar::ConstructEntry(state.racer, state.source, state.extra);
        void* owner = racer.behaviorOwner;
        // Native6B4B3E holds this owner before the four derived table stores.
        asm volatile("" : "+r"(owner) :: "memory");
        racer.primaryTable = NFS_AT(rdata_008ABF34, 0x1c8);
        racer.secondaryTable = NFS_AT(rdata_008ABF34, 0x1c0);
        racer.listenerTable = NFS_AT(rdata_008ABF34, 0x1b8);
        racer.taskListenerTable = NFS_AT(rdata_008ABF34, 0x1b0);
        void* bindings = static_cast<BehaviorOwner*>(owner)->bindings;
        // Native6B4B5C reads the map before arming the sole base credit.
        asm volatile("" : "+r"(bindings) :: "memory");
        state.baseCredit = true;
        racer.serviceSource = stl::SortedFindValue8(bindings, CodeAddress(0x604250));
        racer.tireSource = Bind(racer.behaviorOwner, CodeAddress(0x68cc70));
        state.baseCredit = false;
    }
    static void ReleaseBase(void* payload) {
        auto& state = *static_cast<SoundRacerConstruction*>(payload);
        if (state.baseCredit) {
            state.baseCredit = false;
            SoundCar::DestroyEntry(state.racer);
        }
    }
};
}  // namespace

void* NFS_THISCALL SoundRacer::ConstructEntry(void* self, void* source, void* extra) {
    SoundRacerConstruction construction{static_cast<SoundRacer*>(self), source, extra};
    platform::RunWithRuntimeCleanup(&SoundRacerConstruction::Initialize,
                                   &SoundRacerConstruction::ReleaseBase, &construction);
    return self;
}

void SoundRacer::OnBehaviorChanged(const void* message) {
    // Hold the native EDI value independently of the original caller word.
    asm volatile("" : "+r"(message) :: "memory");
    // The original message pointer is held across the base callback.
    SoundCar::BehaviorChangedEntry(this, message);
    unsigned id = *static_cast<const volatile unsigned*>(message);
    asm volatile("" : "+r"(id) :: "memory");
    const unsigned serviceId = *reinterpret_cast<const volatile unsigned*>(
        NFS_AT(bss_0092C5A0, 0));
    if (id == serviceId) {
        serviceSource = Bind(behaviorOwner, CodeAddress(0x604250));
    } else {
        const unsigned tireId = *reinterpret_cast<const volatile unsigned*>(
            NFS_AT(bss_0092C618, 0));
        if (id == tireId) {
            tireSource = Bind(behaviorOwner, CodeAddress(0x68cc70));
        }
    }
}
void NFS_THISCALL SoundRacer::BehaviorChangedEntry(void* self, const void* message) {
    static_cast<SoundRacer*>(self)->OnBehaviorChanged(message);
}

void SoundRacer::OnService(void* output) {
    // Hold the native EDI value independently of the original caller word.
    asm volatile("" : "+r"(output) :: "memory");
    SoundCar::ServiceEntry(this, output);
    void* const heldSource = serviceSource;
    if (heldSource == nullptr) {
        return;
    }
    auto& state = *static_cast<ServiceOutput*>(output);
    const ServiceModeTable* const firstTable = static_cast<ServiceModeSource*>(heldSource)->table;
    if (firstTable->TestModeOne(heldSource) != 0) {
        state.serviceMode = 1;
    }
    // Native69472D observes the source again, without a second null test.
    void* const freshSource = serviceSource;
    const ServiceModeTable* const secondTable = static_cast<ServiceModeSource*>(freshSource)->table;
    if (secondTable->TestModeTwo(freshSource) != 0) {
        state.serviceMode = 2;
    }
}
void NFS_THISCALL SoundRacer::ServiceEntry(void* self, void* output) {
    static_cast<SoundRacer*>(self)->OnService(output);
}

void SoundRacer::ServiceTireIncoming(SoundRacer* racer,
                                    const volatile unsigned* arguments) {
    void* const source = racer->tireSource;
    if (source == nullptr) {
        return;
    }
    unsigned tire = arguments[1];
    asm volatile("" : "+r"(tire) :: "memory");
    const TireTable* const table = static_cast<TireSource*>(source)->table;
    const unsigned char answer = table->Query(source, tire);
    unsigned index = arguments[2];
    // Native6946E6 reads the index before the fresh first-formal output pointer.
    asm volatile("" : "+r"(index) :: "memory");
    const unsigned output = arguments[0];
    *reinterpret_cast<volatile unsigned char*>(output + 0xecu + index) = answer;
}
__attribute__((naked, noipa)) void NFS_THISCALL SoundRacer::ServiceTireEntry(
    void*, void*, unsigned, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 :: "i"(&SoundRacer::ServiceTireIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b4b10, nfs::car::SoundRacer::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b4b10, nfs::car::SoundRacer::ConstructEntry);
NFS_BIND_CODE(0x006a4180, nfs::car::SoundRacer::BehaviorChangedEntry);
NFS_DIAGNOSTIC_CODE(0x006a4180, nfs::car::SoundRacer::BehaviorChangedEntry);
NFS_BIND_CODE(0x006946d0, nfs::car::SoundRacer::ServiceTireEntry);
NFS_DIAGNOSTIC_CODE(0x006946d0, nfs::car::SoundRacer::ServiceTireEntry);
NFS_BIND_CODE(0x00694700, nfs::car::SoundRacer::ServiceEntry);
NFS_DIAGNOSTIC_CODE(0x00694700, nfs::car::SoundRacer::ServiceEntry);
