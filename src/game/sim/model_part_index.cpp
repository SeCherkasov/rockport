#include "game/sim/legacy/sim_model.h"
#include "core/hook.h"

namespace nfs::sim {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
unsigned ReadHalf(unsigned address) { return *reinterpret_cast<const volatile Half*>(address); }
unsigned ReadByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
}  // namespace

int Sim_Model::FindPartIndexIncoming(Sim_Model* self,
                                     const volatile unsigned* actualKey) {
    const unsigned table = Read(Address(self) + 0xc8u);
    if (table == 0u) return -1;
    const unsigned selected = ReadHalf(Address(self) + 0xd8u);
    const unsigned group = table + (selected << 4u) + 8u;
    const unsigned count = ReadByte(group + 0xeu);
    if (count == 0u) return -1;
    // Native66B04F/54 read the true pointer home and its DWORD before the
    // group's first-index byte. Neither input is read on the two refusals.
    const unsigned keyPointer = *actualKey;
    const unsigned key = Read(keyPointer);
    const unsigned first = ReadByte(group + 0xfu);
    unsigned walk = table + (first << 4u) + 8u;
    for (unsigned step = 0; step != count; ++step) {
        if (Read(walk) == key) return static_cast<int>(first + step);
        walk += 0x10u;
    }
    return -1;
}

int Sim_Model::FindPartIndex(const unsigned* key) {
    volatile unsigned keyHome = Address(key);
    return FindPartIndexIncoming(this, &keyHome);
}
int NFS_THISCALL Sim_Model::FindPartIndexEntry(Sim_Model*, const unsigned*) {
    // Native66B020 overwrites incoming EAX on every path before using it.
    // Retain the original S4 home until the guarded pointer read instead.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [body] "i"(&FindPartIndexIncoming) : "memory");
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x0066b020, nfs::sim::Sim_Model::FindPartIndexEntry);
NFS_DIAGNOSTIC_CODE(0x0066b020, nfs::sim::Sim_Model::FindPartIndexEntry);
