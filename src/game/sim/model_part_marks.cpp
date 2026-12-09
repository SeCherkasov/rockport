#include "game/sim/legacy/sim_model.h"
#include "core/hook.h"

namespace nfs::sim {
namespace {
using Word = unsigned __attribute__((may_alias));

} // namespace

unsigned Sim_Model::ClearPartMark(const unsigned* key) {
    const int index = FindPartIndex(key);
    if (index < 0) return static_cast<unsigned>(index);
    auto& mask = *reinterpret_cast<volatile Word*>(&markedPartsMask);
    const unsigned previous = mask;
    const unsigned reply = previous & ~(1u << (static_cast<unsigned>(index) & 31u));
    mask = reply;
    return reply;
}

unsigned Sim_Model::SetPartMark(const unsigned* key) {
    const int index = FindPartIndex(key);
    if (index < 0) return static_cast<unsigned>(index);
    auto& mask = *reinterpret_cast<volatile Word*>(&markedPartsMask);
    const unsigned previous = mask;
    const unsigned reply = previous | (1u << (static_cast<unsigned>(index) & 31u));
    mask = reply;
    return reply;
}

unsigned Sim_Model::ClearPartMarkIncoming(void* face, const unsigned* key) {
    auto* const self = reinterpret_cast<Sim_Model*>(static_cast<unsigned char*>(face) - 0x34);
    return self->ClearPartMark(key);
}
unsigned Sim_Model::SetPartMarkIncoming(void* face, const unsigned* key) {
    auto* const self = reinterpret_cast<Sim_Model*>(static_cast<unsigned char*>(face) - 0x34);
    return self->SetPartMark(key);
}

// MOV S4 precedes the native saved-ESI publication. There are no late argument
// reads after the lookup; the key pointer remains a held raw word.
unsigned NFS_THISCALL Sim_Model::ClearPartMarkEntry(void*, const unsigned*) {
    asm volatile("movl 4(%%esp),%%eax\n\tpushl %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\tmovl %%ecx,%%esi\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tpopl %%esi\n\t"
        ".cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&ClearPartMarkIncoming) : "memory");
}
unsigned NFS_THISCALL Sim_Model::SetPartMarkEntry(void*, const unsigned*) {
    asm volatile("movl 4(%%esp),%%eax\n\tpushl %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\tmovl %%ecx,%%esi\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tpopl %%esi\n\t"
        ".cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&SetPartMarkIncoming) : "memory");
}
} // namespace nfs::sim

NFS_BIND_CODE(0x00672760, nfs::sim::Sim_Model::ClearPartMarkEntry);
NFS_DIAGNOSTIC_CODE(0x00672760, nfs::sim::Sim_Model::ClearPartMarkEntry);
NFS_BIND_CODE(0x006727a0, nfs::sim::Sim_Model::SetPartMarkEntry);
NFS_DIAGNOSTIC_CODE(0x006727a0, nfs::sim::Sim_Model::SetPartMarkEntry);
