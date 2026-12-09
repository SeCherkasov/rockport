#include "game/sim/legacy/sim_model.h"
#include "core/hook.h"

namespace nfs::sim {
namespace {
using Word = unsigned __attribute__((may_alias));
} // namespace

unsigned Sim_Model::TestPartMark(const unsigned* key) {
    const int index = FindPartIndex(key);
    if (index < 0) return static_cast<unsigned>(index) & 0xffffff00u;
    const unsigned mask = *reinterpret_cast<const volatile Word*>(&markedPartsMask);
    const unsigned bit = 1u << (static_cast<unsigned>(index) & 31u);
    // Native XOR AL/SETNE AL preserve the upper three bytes of their EAX source.
    return (mask & 0xffffff00u) | static_cast<unsigned>((mask & bit) != 0u);
}

unsigned Sim_Model::TestPartMarkIncoming(void* face, const unsigned* key) {
    auto* const self = reinterpret_cast<Sim_Model*>(static_cast<unsigned char*>(face) - 0x34);
    return self->TestPartMark(key);
}

unsigned NFS_THISCALL Sim_Model::TestPartMarkEntry(void*, const unsigned*) {
    // Hold original S4 before publishing saved ESI at original ESP-4.
    asm volatile("movl 4(%%esp),%%eax\n\tpushl %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\tmovl %%ecx,%%esi\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tpopl %%esi\n\t"
        ".cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&TestPartMarkIncoming) : "memory");
}
} // namespace nfs::sim

NFS_BIND_CODE(0x006727d0, nfs::sim::Sim_Model::TestPartMarkEntry);
NFS_DIAGNOSTIC_CODE(0x006727d0, nfs::sim::Sim_Model::TestPartMarkEntry);
