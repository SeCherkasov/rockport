#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/car/damage/smackabletrigger.h"
#include "game/car/parts/drawvehicle_part.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"

namespace nfs::car {
}

namespace nfs::car {
namespace {
struct TriggerRecordInterface;
struct __attribute__((may_alias)) TriggerGeometryRecord {
    unsigned char unk_00[0x10];
    short x;
    short y;
    short z;
};
using ReadTriggerRecord = const TriggerGeometryRecord* NFS_THISCALL(TriggerRecordInterface*);
struct TriggerRecordTable {
    void* unk_00[0x10];
    ReadTriggerRecord* geometry;
};
struct __attribute__((may_alias)) TriggerRecordInterface {
    TriggerRecordTable* table;
};
static_assert(offsetof(TriggerRecordTable, geometry) == 0x40);
static_assert(offsetof(TriggerGeometryRecord, x) == 0x10);
static_assert(offsetof(TriggerGeometryRecord, y) == 0x12);
static_assert(offsetof(TriggerGeometryRecord, z) == 0x14);


struct TriggerCreation {
    DrawVehicle_Part& part;
    volatile unsigned* originalArgument;
    const float* offset;
    void* volatile allocation = nullptr;
    volatile int allocationCredit = -1;

    static void Build(void* payload) {
        auto& state = *static_cast<TriggerCreation*>(payload);
        state.allocation = memory::PoolAlloc(8u, nullptr);
        // 6A3A81 allocation publication precedes state 0 at 6A3A87.
        asm volatile("" ::: "memory");
        state.allocationCredit = 0;
        void* const block = state.allocation;
        if (block == nullptr) {
            *reinterpret_cast<void* volatile*>(&state.part.pooledRecord) = nullptr;
        } else {
            void* owner = *reinterpret_cast<void* volatile*>(&state.part.triggerOwner);
            // 6A3A91 owner read precedes the late original S+4 at 6A3A9B.
            asm volatile("" : "+r"(owner) :: "memory");
            void* const argument = reinterpret_cast<void*>(*state.originalArgument);
            void* const built = SmackableTrigger::ConstructEntry(
                static_cast<SmackableTrigger*>(block), reinterpret_cast<unsigned>(owner),
                0u, static_cast<const float*>(argument), state.offset, 0u);
            *reinterpret_cast<void* volatile*>(&state.part.pooledRecord) = built;
        }
        // Native success unlinks the frame with state 0 still armed.
        // RuntimeCleanup also runs normally, so disarm only after publication.
        asm volatile("" ::: "memory");
        state.allocationCredit = -1;
    }

    static void ReleaseAllocation(void* payload) {
        auto& state = *static_cast<TriggerCreation*>(payload);
        if (state.allocationCredit == 0) {
            state.allocationCredit = -1;
            // Own funclet 87C8B0 reads the saved allocation, even when null.
            memory::FastMem::ReleaseBlock(state.allocation, 8u);
        }
    }
};
}  // namespace

struct DrawVehicle_Part::TriggerOffset {
    float value[3];
};

bool DrawVehicle_Part::ReadTriggerOffset(TriggerOffset& offset) {
    auto* const attached = reinterpret_cast<TriggerRecordInterface*>(
        reinterpret_cast<unsigned char*>(this) + 0x34);
    const TriggerGeometryRecord* const record = attached->table->geometry(attached);
    const float& scale = *reinterpret_cast<const float*>(NFS_AT(earlySharedFloat0p001));
    const float& zero = *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
    unsigned char active;
    int scratch;
    // Keep Z wide through its product with the published F32 Z. 41/JP takes
    // strictly above and unordered to creation, including the native NaN case.
    asm volatile(
        "movswl 0x10(%[record]), %%eax\n\t"
        "movl %%eax, %[scratch]\n\t"
        "fildl %[scratch]\n\t"
        "fmuls %[scale]\n\t"
        "fstps 0(%[offset])\n\t"
        "movswl 0x12(%[record]), %%eax\n\t"
        "movl %%eax, %[scratch]\n\t"
        "fildl %[scratch]\n\t"
        "fmuls %[scale]\n\t"
        "fstps 4(%[offset])\n\t"
        "movswl 0x14(%[record]), %%eax\n\t"
        "movl %%eax, %[scratch]\n\t"
        "fildl %[scratch]\n\t"
        "fmuls %[scale]\n\t"
        "fsts 8(%[offset])\n\t"
        "fmuls 8(%[offset])\n\t"
        "flds 4(%[offset])\n\t"
        "fmuls 4(%[offset])\n\t"
        "faddp\n\t"
        "flds 0(%[offset])\n\t"
        "fmuls 0(%[offset])\n\t"
        "faddp\n\t"
        "fcomps %[zero]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "setp %[active]\n\t"
        : [active] "=q"(active), [scratch] "=m"(scratch),
          [published] "=m"(offset.value)
        : [record] "r"(record), [offset] "r"(offset.value),
          [scale] "m"(scale), [zero] "m"(zero)
        : "eax", "cc", "memory", "st", "st(1)");
    return active != 0;
}

void DrawVehicle_Part::CreateTriggerIncoming(volatile unsigned* originalArgument,
                                            const TriggerOffset& offset) {
    TriggerCreation state{*this, originalArgument, offset.value};
    platform::RunWithRuntimeCleanup(&TriggerCreation::Build,
                                    &TriggerCreation::ReleaseAllocation, &state);
}

void DrawVehicle_Part::MoveTriggerIncoming(
    void* trigger, volatile unsigned* originalArgument, const TriggerOffset& offset) {
    asm volatile("" : "+r"(trigger) :: "memory");
    void* const argument = reinterpret_cast<void*>(*originalArgument);
    static_cast<SmackableTrigger*>(trigger)->Move(
        static_cast<const float*>(argument), offset.value, 0u);
    // The move callback can replace the trigger in the owner slot.
    static_cast<SmackableTrigger*>(*reinterpret_cast<void* volatile*>(&pooledRecord))->Enable();
}

void DrawVehicle_Part::UpdateTriggerIncoming(volatile unsigned* originalArgument) {
    TriggerOffset offset;
    if (!ReadTriggerOffset(offset)) {
        ReleasePooledRecord();
        return;
    }
    void* const heldTrigger = *reinterpret_cast<void* volatile*>(&pooledRecord);
    if (heldTrigger == nullptr) {
        CreateTriggerIncoming(originalArgument, offset);
    } else {
        MoveTriggerIncoming(heldTrigger, originalArgument, offset);
    }
}

struct DrawVehicleTriggerEntries {
    __attribute__((used, noipa, force_align_arg_pointer))
    static void Run(DrawVehicle_Part* part, volatile unsigned* originalArgument) {
        part->UpdateTriggerIncoming(originalArgument);
    }
};

void DrawVehicle_Part::UpdateTrigger(void* argument) {
    UpdateTriggerEntry(this, argument);
}

__attribute__((naked)) void NFS_THISCALL
DrawVehicle_Part::UpdateTriggerEntry(DrawVehicle_Part*, void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[run]\n\t"
        "addl $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret $4\n\t"
        : : [run] "i"(&DrawVehicleTriggerEntries::Run) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a39a0, nfs::car::DrawVehicle_Part::UpdateTriggerEntry);
NFS_DIAGNOSTIC_CODE(0x006a39a0, nfs::car::DrawVehicle_Part::UpdateTriggerEntry);
