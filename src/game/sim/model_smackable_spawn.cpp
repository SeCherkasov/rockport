#include "game/sim/legacy/sim_model.h"
#include "game/sim/model_gameplay.h"
#include "game/sim/original_data/owned_record_names.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/hash.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Accepted cdecl out-pointer provider; no incoming GP register argument.
namespace nfs::message { unsigned* SmackableParams_TypeName(unsigned*); }

namespace nfs::sim {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Address(const volatile void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void Write(unsigned address, unsigned value) { *reinterpret_cast<volatile Word*>(address) = value; }
void WriteByte(unsigned address, unsigned value) {
    *reinterpret_cast<volatile unsigned char*>(address) = static_cast<unsigned char>(value);
}
void CopyMatrix(unsigned destination, unsigned source) {
    for (unsigned i = 0; i != 16; ++i) Write(destination + 4u * i, Read(source + 4u * i));
}

// The virtual slot's native signature is TC0; capture its physical full EAX.
__attribute__((naked, noipa)) unsigned ResetSpawnFace(unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%eax\n\tcall *4(%%eax)\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : : "memory");
}

// Preserve the stdcall3 packet, original manager scratch writes and AL/full
// physical reply without declaring the accepted byte provider to return DWORD.
__attribute__((naked, noipa)) unsigned GroundHeight(unsigned, unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
        "push $0\n\tpush 12(%%ebp)\n\tpush 8(%%ebp)\n\t"
        "mov 12(%%ebp),%%edx\n\tmovl $0,(%%edx)\n\t"
        "mov 16(%%ebp),%%ecx\n\tmovl $0,(%%ecx)\n\tmovl $3,4(%%ecx)\n\t"
        "mov 20(%%ebp),%%eax\n\tcall %c[height]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [height] "i"(&world::WCollisionMgr::HeightAtPoint) : "memory");
}

__attribute__((naked, noipa)) unsigned ReadSpawnExtents(unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%eax\n\tpush 16(%%ebp)\n\tcall *0x10(%%eax)\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : : "memory");
}

__attribute__((naked, noipa)) unsigned ApplySpawnPlacement(unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%eax\n\tpush $0\n\tpush 16(%%ebp)\n\tcall *4(%%eax)\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : : "memory");
}

// The handler sees three DWORD arguments in a four-DWORD physical packet.
// Leave its reserved fourth word untouched, and seed EAX with the real packet.
__attribute__((naked, noipa)) unsigned DispatchSmackable(unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $16,%%esp\n\t"
        "mov %%esp,%%eax\n\tmov 12(%%ebp),%%edx\n\tmov %%edx,(%%eax)\n\t"
        "movl $0xa6b47fac,4(%%eax)\n\tmov 16(%%ebp),%%edx\n\tmov %%edx,8(%%eax)\n\t"
        "mov 8(%%ebp),%%ecx\n\tcall *4(%%ecx)\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : : "memory");
}

void GroundedPlacementY(unsigned scratch, unsigned placed) {
    const auto& extentY = *reinterpret_cast<const volatile float*>(scratch + 8u);
    const auto& height = *reinterpret_cast<const volatile float*>(scratch);
    auto& y = *reinterpret_cast<volatile float*>(placed + 0x34u);
    y = ModelGroundedHeight(extentY, height);
}
} // namespace

unsigned Sim_Model::SpawnSmackableIncoming(unsigned face, unsigned firstTable,
    const volatile unsigned* incoming, volatile unsigned* originalScratch) {
    const unsigned resetReply = ResetSpawnFace(face, firstTable);
    // Native reads the byte before the matrix pointer, both after the callback.
    const unsigned drop = *reinterpret_cast<const volatile unsigned char*>(Address(incoming) + 4u);
    const unsigned source = incoming[0];
    const unsigned scratch = Address(originalScratch);
    const unsigned placed = scratch + 0x6cu;
    CopyMatrix(placed, source);
    if (drop != 0u) {
        const unsigned heightReply = GroundHeight(placed + 0x30u, scratch,
            scratch + 4u, (resetReply & 0xffffff00u) | drop);
        if ((heightReply & 0xffu) == 0u) return heightReply & 0xffffff00u;
        const unsigned extentFace = face - 0x50u;
        const unsigned extentTable = Read(extentFace);
        ReadSpawnExtents(extentFace, extentTable, scratch + 4u);
        GroundedPlacementY(scratch, placed);
    }
    const unsigned placementFace = face - 0x48u;
    const unsigned placementTable = Read(placementFace);
    ApplySpawnPlacement(placementFace, placementTable, placed);
    const unsigned full = face - 0xe4u;
    const unsigned owner = full != 0u ? face - 0xb0u : 0u;
    const unsigned request = scratch + 0x10u;
    message::SmackableParams_TypeName(reinterpret_cast<unsigned*>(request));
    Write(request + 4u, 0xa6b47facu);
    Write(request + 8u, request);
    CopyMatrix(request + 0x10u, placed);
    const unsigned type = Read(request);
    WriteByte(request + 0x50u, 1u);
    Write(request + 0x54u, owner);
    WriteByte(request + 0x58u, 0u);
    const unsigned kind = HashString_5cc240(reinterpret_cast<const char*>(NFS_AT(smackableFactoryName)));
    unsigned handler = Read(NFS_AT(bss_0092C66C));
    while (handler != 0u && Read(handler) != kind) handler = Read(handler + 8u);
    if (handler != 0u) {
        const unsigned reply = DispatchSmackable(handler, type, request);
        if (reply != 0u) return (reply & 0xffffff00u) | 1u;
    }
    return ResetSpawnFace(face, Read(face)) & 0xffffff00u;
}

unsigned Sim_Model::SpawnSmackable(const float* transform, unsigned drop) {
    volatile unsigned incoming[2] = {Address(transform), drop};
    volatile unsigned scratch[0xacu / 4u];
    const unsigned face = Address(this) + 0xe4u;
    return SpawnSmackableIncoming(face, Read(face), incoming, scratch);
}

unsigned NFS_THISCALL Sim_Model::SpawnSmackableEntry(void*, const float*, unsigned) {
    // Preserve original E-AC..E-1 scratch, four saved cells and both true homes.
    // The first table load precedes PUSH EDI in the original too.
    asm volatile("sub $0xac,%%esp\n\t.cfi_adjust_cfa_offset 172\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-180\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-184\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-188\n\t"
        "mov %%ecx,%%ebx\n\tmov (%%ebx),%%eax\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-192\n\t"
        "lea 0x10(%%esp),%%edx\n\tlea 0xc0(%%esp),%%ecx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "add $0xac,%%esp\n\t.cfi_adjust_cfa_offset -172\n\tret $8"
        : : [body] "i"(&SpawnSmackableIncoming) : "memory");
}
} // namespace nfs::sim

NFS_BIND_CODE(0x006776c0, nfs::sim::Sim_Model::SpawnSmackableEntry);
NFS_DIAGNOSTIC_CODE(0x006776c0, nfs::sim::Sim_Model::SpawnSmackableEntry);
