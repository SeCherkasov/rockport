#include "game/attrib/database/attribute_entries.h"
#include "game/car/damage/smackabletrigger.h"
#include "game/sim/packet_dispatch.h"
#include "game/car/parts/drawvehicle_part.h"
#include "game/sim/model_object.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
}
namespace nfs::sim {
void NFS_THISCALL PostOnce_6f4620(void*, unsigned, const void*);
}
namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using PartRecordFn = void* NFS_THISCALL(void*);
using PartWordFn = void NFS_THISCALL(void*, unsigned*);
using PartKindFn = unsigned NFS_THISCALL(void*);

template<class Fn>
Fn* PartSlot(void* part, unsigned slot) {
    auto* table = *static_cast<void* volatile*>(part);
    return *reinterpret_cast<Fn**>(static_cast<unsigned char*>(table) + slot);
}
}

struct DrawVehicle_Part::SimulationDescription {
    unsigned table;
    unsigned owner;
    unsigned kind;
    unsigned attachedWord;
    unsigned recordWord;
};

void DrawVehicle_Part::DisableSimulationTrigger() {
    void* const trigger = *reinterpret_cast<void* volatile*>(&pooledRecord);
    if (trigger != nullptr) static_cast<SmackableTrigger*>(trigger)->Disable();
}

void DrawVehicle_Part::GatherSimulationDescription(SimulationDescription& description) {
    void* const attached = reinterpret_cast<unsigned char*>(this) + 0x34;
    void* const record = PartSlot<PartRecordFn>(attached, 0x40)(attached);
    unsigned recordWord = *reinterpret_cast<volatile Word*>(
        static_cast<unsigned char*>(record) + 0x28);
    asm volatile("" : "+r"(recordWord) :: "memory");

    // The next callback may retain this output pointer. Read the word only
    // after the kind callback, as the native private stack word is read.
    volatile unsigned attachedWord;
    PartSlot<PartWordFn>(attached, 0x08)(attached,
                                     const_cast<unsigned*>(&attachedWord));
    PartKindFn* kind = PartSlot<PartKindFn>(attached, 0x0c);
    asm volatile("" : "+r"(kind) :: "memory");
    unsigned owner = *reinterpret_cast<volatile Word*>(&simulationOwnerWord);
    asm volatile("" : "+r"(owner) :: "memory");
    description.kind = kind(attached);
    const unsigned word = attachedWord;
    description.table = NFS_AT(rdata_008AB180);
    description.owner = owner;
    description.attachedWord = word;
    description.recordWord = recordWord;
}

void DrawVehicle_Part::InitializeSimulationResourceFlag() {
    if (*reinterpret_cast<volatile unsigned char*>(&resourceFlag) != 0) return;
    void* const instance = reinterpret_cast<unsigned char*>(this) + 0xa4;
    const void* value = ::nfs::attrib::GetValuePtr(
        instance, 0xc141f7f8u, 0u);
    if (value == nullptr) value = attrib::DefaultValuePtr(4u);

    // Native FCOMP/mask41 accepts strictly positive values only. Equal,
    // negative and unordered values leave both publications untouched.
    unsigned char positive;
    const auto& input = *static_cast<const volatile float*>(value);
    const auto& zero = *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
    asm volatile("flds %1\n\t"
                 "fcomps %2\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\t"
                 "sete %0"
                 : "=qm"(positive)
                 : "m"(input), "m"(zero)
                 : "ax", "st", "cc", "memory");
    if (positive != 0) {
        *reinterpret_cast<volatile unsigned char*>(&resourceFlag) = 1;
        *reinterpret_cast<volatile Word*>(&field_bc) = 0;
    }
}

void DrawVehicle_Part::BuildSimulationHandle() {
    void* const holder = *reinterpret_cast<void* volatile*>(&simulationHolder);
    void* word = *reinterpret_cast<void* volatile*>(
        static_cast<unsigned char*>(holder) + 0x08);
    asm volatile("" : "+r"(word) :: "memory");
    sim::ModelObject::EnsureServiceHandle(
        reinterpret_cast<sim::ModelObject*>(this), word);
}

struct DrawVehicle_Part::SimulationStart {
    DrawVehicle_Part& part;
    SimulationDescription description;
    volatile int descriptionCredit = -1;

    static void Continue(void* payload) {
        auto& start = *static_cast<SimulationStart*>(payload);
        DrawVehicle_Part* part = &start.part;
        asm volatile("" : "+r"(part) :: "memory");
        start.descriptionCredit = 0;
        asm volatile("" ::: "memory");
        sim::PostOnce_6f4620(part, 0x804c146eu, &start.description);
        part->InitializeSimulationResourceFlag();
        part->BuildSimulationHandle();
        // The original only unlinks its EH frame on normal completion.
        asm volatile("" ::: "memory");
        start.descriptionCredit = -1;
    }

    static void Unwind(void* payload) {
        auto& start = *static_cast<SimulationStart*>(payload);
        if (start.descriptionCredit != 0) return;
        start.descriptionCredit = -1;
        asm volatile("" ::: "memory");
        // Own map 8DF4D8/action 87BF50: restore the base dispatch at native EBP-20.
        ::nfs::sim::PacketDispatch::RestoreBaseTable(start.description.table);
    }
};

void DrawVehicle_Part::BeginSimulation() {
    static_assert(sizeof(SimulationDescription) == 20);
    static_assert(offsetof(SimulationDescription, owner) == 4);
    static_assert(offsetof(SimulationDescription, recordWord) == 16);
    DisableSimulationTrigger();
    SimulationStart start{*this, {}};
    GatherSimulationDescription(start.description);
    platform::RunWithRuntimeCleanup(&SimulationStart::Continue,
                                    &SimulationStart::Unwind, &start);
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DrawVehicle_Part::BeginSimulationEntry(DrawVehicle_Part* part) {
    part->BeginSimulation();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006937c0, nfs::car::DrawVehicle_Part::BeginSimulationEntry);
NFS_DIAGNOSTIC_CODE(0x006937c0, nfs::car::DrawVehicle_Part::BeginSimulationEntry);
