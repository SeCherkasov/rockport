#include "game/sim/legacy/sim_model.h"
#include "game/sim/model_gameplay.h"
#include "game/car/damage/smackabletrigger.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> T Read(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
volatile Word& Cell(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(base) + offset);
}
struct Placement {
    Sim_Model* model;
    const volatile unsigned* incoming;
    // Native E-28 is reused for the allocation; E-24..E-16 are the offset.
    volatile unsigned* scratch;
    volatile int state = -1;
    unsigned reply;
};

__attribute__((naked, noipa))
const void* ReadPlacementRecord(void*, unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "movl 8(%%ebp),%%ecx\n\tmovl 12(%%ebp),%%eax\n\tcall *64(%%eax)\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : : "memory");
}

void StoreScaledOffset(const volatile unsigned& integer, volatile float& destination) {
    destination = ModelPlacementOffset(__builtin_bit_cast(int, unsigned(integer)));
}
void ReleasePlacement(void* payload) {
    auto& work = *static_cast<Placement*>(payload);
    if (work.state == 0) {
        work.state = -1;
        memory::FastMem::ReleaseBlock(reinterpret_cast<void*>(work.scratch[0]), 8u);
    }
}

void StorePlacementBounds(Placement& work, const float* matrix) {
    auto* const self = work.model;
    const auto* const offset = reinterpret_cast<const float*>(
        const_cast<const unsigned*>(work.scratch + 1));
    auto* const centerRadius = reinterpret_cast<float*>(
        reinterpret_cast<unsigned char*>(self) + 0xb8u);
    ModelTriggerBounds(matrix, offset, centerRadius);
    work.reply = reinterpret_cast<unsigned>(self) + 0xb8u;
}

} // namespace

void Sim_Model::RunTriggerPlacement(void* payload) {
    auto& work = *static_cast<Placement*>(payload);
    auto* const self = work.model;
    void* const part = reinterpret_cast<unsigned char*>(self) + 0x34;
    const unsigned table = Read<Word>(part);
    auto* const record = ReadPlacementRecord(part, table);
    const int x = Read<short>(record, 0x10);
    work.scratch[0] = static_cast<unsigned>(x);
    auto* const heldTrigger = reinterpret_cast<car::SmackableTrigger*>(Read<Word>(&self->trigger));
    auto* const offset = reinterpret_cast<volatile float*>(work.scratch + 1);
    StoreScaledOffset(work.scratch[0], offset[0]);
    work.scratch[0] = static_cast<unsigned>(static_cast<int>(Read<short>(record, 0x12)));
    StoreScaledOffset(work.scratch[0], offset[1]);
    work.scratch[0] = static_cast<unsigned>(static_cast<int>(Read<short>(record, 0x14)));
    StoreScaledOffset(work.scratch[0], offset[2]);
    const float* const vector = const_cast<const float*>(offset);
    const float* matrix;
    if (heldTrigger == nullptr) {
        auto* const block = static_cast<car::SmackableTrigger*>(memory::PoolAlloc(8u, nullptr));
        work.scratch[0] = reinterpret_cast<unsigned>(block);
        matrix = reinterpret_cast<const float*>(work.incoming[0]);
        work.state = 0;
        if (block != nullptr) {
            const unsigned owner = Read<Word>(&self->triggerOwner);
            const unsigned mode = work.incoming[1];
            auto* const result = car::SmackableTrigger::ConstructEntry(block, owner, mode, matrix, vector, 0u);
            Cell(self, 0xd0) = reinterpret_cast<unsigned>(result);
        } else {
            Cell(self, 0xd0) = 0;
        }
    } else {
        const unsigned mode = work.incoming[1];
        matrix = reinterpret_cast<const float*>(work.incoming[0]);
        heldTrigger->Move(matrix, vector, mode);
        void* const freshTrigger = reinterpret_cast<void*>(Read<Word>(self, 0xd0));
        void* const body = reinterpret_cast<void*>(Read<Word>(freshTrigger));
        Cell(body, 0x10) = Read<Word>(body, 0x10) | 0x100u;
    }
    StorePlacementBounds(work, matrix);
    // The native normal return unregisters without executing its unwind action.
    work.state = -1;
}

unsigned Sim_Model::PlaceTriggerIncoming(Sim_Model* self, const volatile unsigned* incoming,
                                          volatile unsigned* scratch) {
    Placement work{self, incoming, scratch};
    platform::RunWithRuntimeCleanup(RunTriggerPlacement, ReleasePlacement, &work);
    return work.reply;
}
unsigned Sim_Model::PlaceTrigger(const float* matrix, unsigned mode) {
    volatile unsigned incoming[2] = {reinterpret_cast<unsigned>(matrix), mode};
    volatile unsigned scratch[4];
    return PlaceTriggerIncoming(this, incoming, scratch);
}
unsigned Sim_Model::PlaceTriggerEnabledIncoming(void* face, const volatile unsigned* incoming) {
    auto* const self = reinterpret_cast<Sim_Model*>(static_cast<unsigned char*>(face) - 0x9c);
    const auto* const matrix = reinterpret_cast<const float*>(incoming[0]);
    const unsigned reply = self->PlaceTrigger(matrix, 0u);
    const unsigned enabled = *reinterpret_cast<const volatile unsigned char*>(incoming + 1);
    if (enabled == 0) {
        void* const trigger = reinterpret_cast<void*>(Read<Word>(self, 0xd0));
        if (trigger != nullptr) {
            void* const body = reinterpret_cast<void*>(Read<Word>(trigger));
            Cell(body, 0x10) = Read<Word>(body, 0x10) & 0xfffffeffu;
        }
    }
    return (reply & 0xffffff00u) | enabled;
}
unsigned Sim_Model::PlaceTriggerEnabled(const float* matrix, unsigned enabled) {
    volatile unsigned incoming[2] = {reinterpret_cast<unsigned>(matrix), enabled};
    return PlaceTriggerEnabledIncoming(reinterpret_cast<unsigned char*>(this) + 0x9c, incoming);
}

unsigned NFS_THISCALL Sim_Model::PlaceTriggerEntry(Sim_Model*, const float*, unsigned) {
    asm volatile("subl $28,%%esp\n\t.cfi_adjust_cfa_offset 28\n\t"
        "movl %%esp,%%eax\n\tleal 32(%%esp),%%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $40,%%esp\n\t.cfi_adjust_cfa_offset -40\n\tret $8"
        : : [body] "i"(&PlaceTriggerIncoming) : "memory");
}
unsigned NFS_THISCALL Sim_Model::PlaceTriggerEnabledEntry(void*, const float*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&PlaceTriggerEnabledIncoming) : "memory");
}
} // namespace nfs::sim

NFS_BIND_CODE(0x00672840, nfs::sim::Sim_Model::PlaceTriggerEntry);
NFS_DIAGNOSTIC_CODE(0x00672840, nfs::sim::Sim_Model::PlaceTriggerEntry);
NFS_BIND_CODE(0x006729b0, nfs::sim::Sim_Model::PlaceTriggerEnabledEntry);
NFS_DIAGNOSTIC_CODE(0x006729b0, nfs::sim::Sim_Model::PlaceTriggerEnabledEntry);
