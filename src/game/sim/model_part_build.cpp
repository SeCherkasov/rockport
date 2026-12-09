#include "game/car/physics/vehicle_registries.h"
#include "game/sim/legacy/sim_model.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

// Accepted providers; retain their existing physical signatures.
namespace nfs::car { void* GetCollection_66b670(unsigned); }
namespace nfs::attrib {
void* NFS_THISCALL Construct_6722c0(void*, void*, void*, void*, void*, unsigned,
                                  void*, unsigned short, unsigned char);
}

namespace nfs::sim {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
unsigned ReadByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
struct PartBuild {
    Sim_Model* model;
    volatile unsigned* incoming;
    // Original E-20..E-4. Word4 holds complete self; word7 is unwind credit.
    volatile unsigned* frame;
    unsigned reply = 0;
};

__attribute__((naked, noipa))
unsigned ReadDescriptor(void*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
                 "mov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%eax\n\tmov (%%ecx),%%edx\n\t"
                 "call *0x40(%%edx)\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
                 ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret" : : : "memory");
}

// The collection argument is a real outgoing cell whose address replaces S8.
__attribute__((naked, noipa))
unsigned ReadCollection(volatile unsigned*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
                 "sub $16,%%esp\n\tmov 8(%%ebp),%%edx\n\tmov 8(%%edx),%%ecx\n\t"
                 "mov %%esp,%%eax\n\tmov %%eax,4(%%edx)\n\tmov %%ecx,(%%eax)\n\t"
                 "call %c[collection]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
                 ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [collection] "i"(&car::GetCollection_66b670) : "memory");
}

// This ABI boundary builds the eight-word constructor packet. The reused
// caller homes receive the real outgoing key/owner slot addresses in order.
__attribute__((naked, noipa))
unsigned ConstructPart(unsigned, volatile unsigned*, volatile unsigned*,
                        unsigned, unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "push %%ebx\n\t.cfi_offset 3,-12\n\tpush %%esi\n\t.cfi_offset 6,-16\n\t"
                 "push %%edi\n\t.cfi_offset 7,-20\n\tand $-16,%%esp\n\t"
                 "mov 20(%%ebp),%%ebx\n\tmov 28(%%ebp),%%edi\n\t"
                 "push $1\n\tpush %%ebx\n\tpush 32(%%ebp)\n\t"
                 "mov 16(%%ebp),%%edx\n\tmov 0x10(%%edx),%%ecx\n\t"
                 "mov 12(%%ebp),%%edx\n\tpush 4(%%edx)\n\tpush %%ecx\n\tpush %%ecx\n\t"
                 "mov (%%edx),%%ecx\n\tmov %%esp,4(%%edx)\n\t"
                 "push 24(%%ebp)\n\tpush %%ecx\n\tmov %%ecx,8(%%esp)\n\t"
                 "mov 8(%%edi),%%edx\n\tmov %%esp,%%esi\n\t"
                 "mov 12(%%ebp),%%eax\n\tmov %%esi,(%%eax)\n\tmov %%edx,(%%esi)\n\t"
                 "mov 8(%%ebp),%%eax\n\tmov %%eax,%%ecx\n\tcall %c[construct]\n\t"
                 "lea -12(%%ebp),%%esp\n\tpop %%edi\n\t.cfi_restore 7\n\t"
                 "pop %%esi\n\t.cfi_restore 6\n\tpop %%ebx\n\t.cfi_restore 3\n\t"
                 "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [construct] "i"(&attrib::Construct_6722c0) : "memory");
}

void ReleaseFailedPart(void* payload) {
    auto& work = *static_cast<PartBuild*>(payload);
    if (work.frame[7] == 0u) {
        work.frame[7] = ~0u;
        // Native87AAB0 obtains the allocation from actual reused S12 late.
        memory::FastMem::ReleaseBlock(Pointer(work.incoming[2]), 0xe4u);
    }
}
unsigned BuildPartAlgorithm(PartBuild& work) {
    const unsigned full = Address(work.model);
    const unsigned face = full + 0x34u;
    if (Read(full + 0xc8u) == 0u || ReadByte(full + 0x48u) != 0u ||
        Read(NFS_AT_INT(worldModelRegistry) + 0xcu) > 0x8f8u) return 0;
    work.frame[4] = full;
    const int index = work.model->FindPartIndex(const_cast<const unsigned*>(work.incoming));
    if (index < 0) return 0;
    const unsigned descriptor = ReadDescriptor(Pointer(face), static_cast<unsigned>(index));
    const unsigned entry = work.incoming[1];
    using FindEntry = unsigned NFS_THISCALL(void*, const void*, unsigned);
    const unsigned found = CodeAt<FindEntry>(0x0066a6a0u)(
        Pointer(Read(descriptor + 0x2cu)), Pointer(descriptor), entry);
    if (found == 0u) return 0;
    const unsigned collection = ReadCollection(work.incoming);
    work.incoming[1] = collection;
    if (collection == 0u) return 0;
    const unsigned holder = Read(face + 0x94u);
    const unsigned record = Read(holder + ((static_cast<unsigned>(index) + 1u) << 4u));
    if (record == 0u) return 0;
    const unsigned block = Address(memory::FastMemAlloc(memory::kFastMem, 0xe4u, nullptr));
    work.incoming[2] = block;
    work.frame[7] = 0;
    if (block == 0u) return 0;
    const unsigned freshHolder = Read(face + 0x94u);
    const unsigned made = ConstructPart(block, work.incoming, work.frame,
        static_cast<unsigned>(index), found, record, freshHolder);
    return made == 0u ? 0u : made + 0x34u;
}
void RunPartBuild(void* payload) {
    auto& work = *static_cast<PartBuild*>(payload);
    work.reply = BuildPartAlgorithm(work);
    // RuntimeCleanup also visits normal return; native unregisters instead.
    work.frame[7] = ~0u;
}
}  // namespace

unsigned Sim_Model::BuildPartIncoming(Sim_Model* self, volatile unsigned* incoming,
                                      volatile unsigned* frame) {
    frame[7] = ~0u;
    PartBuild work{self, incoming, frame};
    platform::RunWithRuntimeCleanup(RunPartBuild, ReleaseFailedPart, &work);
    return work.reply;
}
void* Sim_Model::BuildPart(unsigned key, unsigned entry, unsigned collectionKey) {
    volatile unsigned incoming[]{key, entry, collectionKey};
    volatile unsigned frame[8];
    return Pointer(BuildPartIncoming(this, incoming, frame));
}
unsigned NFS_THISCALL Sim_Model::BuildPartEntry(void*, unsigned, unsigned, unsigned) {
    asm volatile("sub $0x20,%%esp\n\t.cfi_adjust_cfa_offset 32\n\t"
                 "mov %%esp,%%eax\n\tlea 0x24(%%esp),%%edx\n\tsub $0x34,%%ecx\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $44,%%esp\n\t.cfi_adjust_cfa_offset -44\n\tret $12"
        : : [body] "i"(&BuildPartIncoming) : "memory");
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x00677540, nfs::sim::Sim_Model::BuildPartEntry);
NFS_DIAGNOSTIC_CODE(0x00677540, nfs::sim::Sim_Model::BuildPartEntry);
