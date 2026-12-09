#include "game/lua/debug/instruction_tracing.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {
namespace {
// The original VM carries the state in EDI and has no stack arguments.
void __attribute__((naked, noipa)) TraceInstructionEntry() {
    asm volatile("push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&InstructionTracing::Trace) : "memory");
}
}  // namespace
}  // namespace nfs::lua

NFS_BIND_CODE(0x00607f20, nfs::lua::TraceInstructionEntry);
NFS_DIAGNOSTIC_CODE(0x00607f20, nfs::lua::TraceInstructionEntry);
