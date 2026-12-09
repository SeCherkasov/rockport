#include "game/frontend/career/rival_career_flow.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
typedef RivalCareerFlow* FlowPointer __attribute__((may_alias));
typedef unsigned Word __attribute__((may_alias));
volatile FlowPointer& SharedFlow() {
    return *reinterpret_cast<volatile FlowPointer*>(NFS_AT(bss_0091CA48));
}
}

RivalCareerFlow* RivalCareerFlow::Current() { return SharedFlow(); }

RivalCareerFlow* RivalCareerFlow::CreateBorrowed(volatile unsigned* allocationSize) {
    *allocationSize = sizeof(RivalCareerFlow);
    auto* const flow = static_cast<RivalCareerFlow*>(memory::runtime::Allocate(8));
    if (flow != nullptr) {
        auto* const fields = static_cast<volatile RivalCareerFlow*>(flow);
        fields->table = NFS_AT(rdata_0089B1DC, 0x10);
        fields->currentStep = -1;
    }
    // Failed allocation publishes null too, without releasing the former slot.
    SharedFlow() = flow;
    return flow;
}

// Capture the full physical reply of the accepted deleting callback. Its
// undocumented nonargument register residues are outside this typed contract.
extern "C" unsigned __attribute__((naked, noipa)) RivalFlowDeleteSlot(
    unsigned, RivalCareerFlow*, unsigned) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\t"
        "andl $-16, %esp\n\tsubl $12, %esp\n\t"
        "movl 12(%ebp), %ecx\n\tpushl 16(%ebp)\n\tcall *8(%ebp)\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}
unsigned RivalCareerFlow::ReleaseBorrowed(unsigned emptyReply, volatile unsigned* deleteFlag) {
    auto* const flow = Current();
    if (flow == nullptr) return emptyReply;
    // Hold the table before publishing the outgoing flag. Resolve its slot
    // afterwards: the table may alias that original argument home.
    const unsigned heldTable = static_cast<volatile RivalCareerFlow*>(flow)->table;
    *deleteFlag = 1;
    const unsigned target = *reinterpret_cast<volatile Word*>(heldTable);
    return RivalFlowDeleteSlot(target, flow, 1);
}
void RivalCareerFlow::ReleaseStorage() {
    volatile unsigned deleteFlag;
    ReleaseBorrowed(0, &deleteFlag);
}
void RivalCareerFlow::ClearShared() { SharedFlow() = nullptr; }

void RivalCareerFlow::DeleteBorrowed(unsigned earlyFlags, volatile unsigned* allocation) {
    static_cast<volatile RivalCareerFlow*>(this)->table = NFS_AT(rdata_0089B1DC, 0x10);
    if ((earlyFlags & 1u) != 0) {
        *allocation = reinterpret_cast<unsigned>(this);
        memory::runtime::Release(this);
    }
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00511a90, nfs::frontend::RivalCareerFlow::Current);
NFS_DIAGNOSTIC_CODE(0x00511a90, nfs::frontend::RivalCareerFlow::Current);
