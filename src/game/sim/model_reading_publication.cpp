#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/sim/legacy/sim_model.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Accepted TC2/RET8 publication provider; capture its physical full EAX.
namespace nfs::sim { void NFS_THISCALL PostOnce_6f4620(void*, unsigned, const void*); }

namespace nfs::sim {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
using Half = unsigned short __attribute__((may_alias, aligned(1)));
unsigned Address(const volatile void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void Write(unsigned address, unsigned value) { *reinterpret_cast<volatile Word*>(address) = value; }

struct __attribute__((may_alias)) ModelReadingRecord {
    unsigned table;
    unsigned tag;
    unsigned name;
    unsigned measure;
    unsigned owner;
    unsigned kind;
};
static_assert(sizeof(ModelReadingRecord) == 0x18);

// Native origin E-2C. The second held word becomes the actual outgoing
// packet pointer. Only state is used from the old exception-record window.
struct __attribute__((may_alias)) ReadingFrame {
    unsigned heldMeasure;
    unsigned ownerOrPacket;
    ModelReadingRecord record;
    unsigned unused20;
    unsigned unused24;
    unsigned state;
};
static_assert(sizeof(ReadingFrame) == 0x2c);
static_assert(offsetof(ReadingFrame, ownerOrPacket) == 4);
static_assert(offsetof(ReadingFrame, record) == 8);
static_assert(offsetof(ReadingFrame, state) == 0x28);

struct ReadingPublication {
    Sim_Model* model;
    unsigned initialTrigger;
    volatile ReadingFrame* frame;
    unsigned reply;
    bool completed;
};

// Each queried slot is TC0 and returns its complete physical EAX.
__attribute__((naked, noipa)) unsigned ReadReadingSlot(unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%eax\n\tmov 16(%%ebp),%%edx\n\t"
        "call *(%%eax,%%edx)\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : : "memory");
}

// Preserve both pending outgoing words before arming native state 0. The
// reused E-28 cell holds this generated packet's real address, not a copy.
__attribute__((naked, noipa)) unsigned PostReadingRecord(unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "mov 12(%%ebp),%%edx\n\tlea 8(%%edx),%%ecx\n\tpush %%ecx\n\tpush 16(%%ebp)\n\t"
        "mov %%esp,%%eax\n\tmov 8(%%ebp),%%ecx\n\tmovl $0,0x28(%%edx)\n\t"
        "mov %%esp,4(%%edx)\n\tmovl $0x804c146e,(%%eax)\n\tcall %c[post]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [post] "i"(&PostOnce_6f4620) : "memory");
}
} // namespace

void Sim_Model::ReleaseReadingPublication(void* payload) {
    auto& operation = *static_cast<ReadingPublication*>(payload);
    // The runtime boundary invokes cleanup after both normal completion and
    // unwind. Native leaves state 0 and the record table intact on success.
    if (operation.completed) return;
    auto& frame = *operation.frame;
    if (frame.state == 0u) {
        // 87A670: state 0 -> -1, then the accepted 66ADA0 record action.
        frame.state = 0xffffffffu;
        frame.record.table = NFS_AT(simulationPacketBaseDispatch);
    }
}

void Sim_Model::RunReadingPublication(void* payload) {
    auto& operation = *static_cast<ReadingPublication*>(payload);
    const unsigned self = Address(operation.model);
    auto& frame = *operation.frame;
    const unsigned trigger = operation.initialTrigger;
    if (trigger != 0u) {
        const unsigned triggerClass = Read(trigger);
        const unsigned flags = Read(triggerClass + 0x10u);
        Write(triggerClass + 0x10u, flags & 0xfffffeffu);
    }
    const unsigned face = self + 0x34u;
    if (Read(self + 0xe0u) != 0u) {
        const unsigned table = Read(face);
        const unsigned answer = ReadReadingSlot(face, table, 0x20u);
        const unsigned freshHolder = Read(self + 0xe0u);
        Write(freshHolder + 0x14u, answer);
    }

    const unsigned owner = Read(self + 0xc8u);
    const unsigned measureTable = Read(face);
    const unsigned tag = Read(self + 0xccu);
    const unsigned kind = *reinterpret_cast<const volatile Half*>(self + 0xd8u);
    frame.ownerOrPacket = owner;
    frame.heldMeasure = ReadReadingSlot(face, measureTable, 0x40u);
    const unsigned nameTable = Read(face);
    const unsigned name = ReadReadingSlot(face, nameTable, 0x0cu);
    const unsigned measure = frame.heldMeasure;
    const unsigned heldOwner = frame.ownerOrPacket;
    frame.record.table = NFS_AT(rdata_008A94B8);
    frame.record.tag = tag;
    frame.record.name = name;
    frame.record.measure = measure;
    frame.record.owner = heldOwner;
    frame.record.kind = kind;
    operation.reply = PostReadingRecord(self, Address(&frame), measure);
    operation.completed = true;
    // There is no normal destructor/disarm in the native body.
}

unsigned Sim_Model::PublishReadingIncoming(Sim_Model* model, unsigned initialTrigger,
                                           volatile unsigned* scratch) {
    ReadingPublication operation{model, initialTrigger,
        reinterpret_cast<volatile ReadingFrame*>(scratch), 0u, false};
    platform::RunWithRuntimeCleanup(RunReadingPublication, ReleaseReadingPublication, &operation);
    return operation.reply;
}

unsigned Sim_Model::PublishReading() {
    volatile ReadingFrame frame;
    frame.state = 0xffffffffu;
    const unsigned trigger = Read(Address(this) + 0xd0u);
    return PublishReadingIncoming(this, trigger, reinterpret_cast<volatile unsigned*>(&frame));
}

unsigned NFS_THISCALL Sim_Model::PublishReadingEntry(Sim_Model*) {
    // Actual E-2C..E-1 reservation and E-30/34/38/3C saved cells. The first
    // trigger read precedes PUSH EDI, as in 66B2BD; no FS chain is fabricated.
    asm volatile("push $-1\n\t.cfi_adjust_cfa_offset 4\n\tsub $0x28,%%esp\n\t.cfi_adjust_cfa_offset 40\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-52\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-56\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-60\n\t"
        "mov %%ecx,%%esi\n\tmov 0xd0(%%esi),%%eax\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-64\n\t"
        "lea 0x10(%%esp),%%edx\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "add $0x2c,%%esp\n\t.cfi_adjust_cfa_offset -44\n\tret"
        : : [body] "i"(&PublishReadingIncoming) : "memory");
}
} // namespace nfs::sim

NFS_BIND_CODE(0x0066b2a0, nfs::sim::Sim_Model::PublishReadingEntry);
NFS_DIAGNOSTIC_CODE(0x0066b2a0, nfs::sim::Sim_Model::PublishReadingEntry);
