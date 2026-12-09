#include "game/car/physics/collision_geometry.h"
#include "game/math/vectors/vector_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
typedef unsigned Word __attribute__((may_alias));
using Words = const volatile Word*;
Words Input(volatile unsigned* incoming, unsigned index) {
    return reinterpret_cast<Words>(incoming[index]);
}

// These are raw DWORD transfers, including signaling-NaN payloads.
void CopyThree(volatile unsigned& x, volatile unsigned& y,
               volatile unsigned& z, Words source) {
    x = source[0];
    y = source[1];
    z = source[2];
}
void CopyIdentityRow(DynamicsCollisionGeometry::Row& row) {
    row.x = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(0);
    row.y = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(1);
    row.z = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(2);
    row.unk_0c = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(3);
}

// FCOM/mask41 selects the existing second operand on equal/unordered.
// Scratch FSTs overwrite the original second argument (native S+8).
// The retained ST0 is published three times; the actual motion word is read
// before those publications, rather than copied when the method was entered.
Words PublishSphereRadius(DynamicsCollisionGeometry& self, Words extents,
                          volatile unsigned* incoming) {
    Words motion;
    volatile float& scratch = *reinterpret_cast<volatile float*>(incoming + 1);
    asm volatile(
        "flds 8(%[extents])\n\t"
        "flds 4(%[extents])\n\t"
        "fsts %[scratch]\n\t"
        "fcomp %%st(1)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jnz 1f\n\t"
        "fstp %%st(0)\n\t"
        "flds %[scratch]\n\t"
        "1: flds 0(%[extents])\n\t"
        "fsts %[scratch]\n\t"
        "fcomp %%st(1)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jnz 2f\n\t"
        "fstp %%st(0)\n\t"
        "flds %[scratch]\n\t"
        "2: movl (%[motionWord]), %[motion]\n\t"
        "fsts %[z]\n\t"
        "fsts %[y]\n\t"
        "fstps %[x]"
        : [motion] "=&r"(motion), [scratch] "=m"(scratch),
          [x] "=m"(self.extentX), [y] "=m"(self.extentY),
          [z] "=m"(self.extentZ)
        : [extents] "r"(extents), [motionWord] "r"(incoming + 4)
        : "eax", "cc", "memory", "st", "st(1)");
    return motion;
}

// The X scale is held before the late incoming basis pointer is read.
Words BeginScaledBasis(DynamicsCollisionGeometry& self, volatile unsigned* basisWord) {
    Words source;
    asm volatile(
        "flds %[scale]\n\t"
        "movl (%[basisWord]), %[source]\n\t"
        "fld %%st(0)\n\t"
        "movl 0(%[source]), %%eax\n\t"
        "movl %%eax, 0(%[basis])\n\t"
        "movl 4(%[source]), %%eax\n\t"
        "movl %%eax, 4(%[basis])\n\t"
        "movl 8(%[source]), %%eax\n\t"
        "movl %%eax, 8(%[basis])\n\t"
        "fmuls 0(%[basis])\n\t"
        "fstps 0(%[scaled])\n\t"
        "fld %%st(0)\n\t"
        "fmuls 4(%[basis])\n\t"
        "fstps 4(%[scaled])\n\t"
        "fmuls 8(%[basis])\n\t"
        "fstps 8(%[scaled])"
        : [source] "=&r"(source)
        : [basisWord] "r"(basisWord), [basis] "r"(&self.basis[0]),
          [scaled] "r"(&self.scaledBasis[0]), [scale] "m"(self.extentX)
        : "eax", "memory", "st", "st(1)");
    return source;
}

// Y/Z first load the first source word, then hold the scale across the row
// copy and its three products. Output/input overlap keeps the native order.
void ContinueScaledBasis(DynamicsCollisionGeometry::Row& row,
                         DynamicsCollisionGeometry::Row& scaled,
                         const volatile unsigned& scale, Words source) {
    asm volatile(
        "movl 0(%[source]), %%eax\n\t"
        "flds %[scale]\n\t"
        "movl %%eax, 0(%[basis])\n\t"
        "movl 4(%[source]), %%eax\n\t"
        "fld %%st(0)\n\t"
        "movl %%eax, 4(%[basis])\n\t"
        "movl 8(%[source]), %%eax\n\t"
        "movl %%eax, 8(%[basis])\n\t"
        "fmuls 0(%[basis])\n\t"
        "fstps 0(%[scaled])\n\t"
        "fld %%st(0)\n\t"
        "fmuls 4(%[basis])\n\t"
        "fstps 4(%[scaled])\n\t"
        "fmuls 8(%[basis])\n\t"
        "fstps 8(%[scaled])"
        :
        : [source] "r"(source), [scale] "m"(scale),
          [basis] "r"(&row), [scaled] "r"(&scaled)
        : "eax", "memory", "st", "st(1)");
}
} // namespace

void DynamicsCollisionGeometry::ConfigureSphere(volatile unsigned* incoming) {
    for (unsigned row = 0; row != 3; ++row) CopyIdentityRow(basis[row]);
    for (unsigned row = 0; row != 3; ++row) CopyIdentityRow(scaledBasis[row]);

    Words position = Input(incoming, 1);
    const unsigned x = position[0];
    const unsigned y = position[1];
    const unsigned z = position[2];
    centre.x = x;
    centre.y = y;
    centre.z = z;
    centre.unk_0c = 0x3f800000u;

    Words extents = Input(incoming, 2);
    Words motion = PublishSphereRadius(*this, extents, incoming);
    CopyThree(motionX, motionY, motionZ, motion);
}

void DynamicsCollisionGeometry::ConfigureBox(volatile unsigned* incoming) {
    CopyThree(centre.x, centre.y, centre.z, Input(incoming, 1));
    CopyThree(extentX, extentY, extentZ, Input(incoming, 2));
    CopyThree(motionX, motionY, motionZ, Input(incoming, 4));
    Words source = BeginScaledBasis(*this, incoming);
    ContinueScaledBasis(basis[1], scaledBasis[1], extentY, source + 4);
    ContinueScaledBasis(basis[2], scaledBasis[2], extentZ, source + 8);
}

void DynamicsCollisionGeometry::ResetDerivedState() {
    unk_8c = 0;
    unk_7c = 0;
    unk_9e = 0;
    unk_ac = 0xc7c35000u;
}

void DynamicsCollisionGeometry::ConfigureIncoming(volatile unsigned* incoming) {
    const unsigned selected = incoming[3];
    shape = static_cast<unsigned short>(selected);
    if (selected == 1) {
        ConfigureBox(incoming);
    } else if (selected == 2) {
        ConfigureSphere(incoming);
    } else {
        shape = 0;
    }
    ResetDerivedState();
}

struct DynamicsCollisionGeometryEntries {
    __attribute__((noipa, force_align_arg_pointer))
    static void Configure(DynamicsCollisionGeometry* self, volatile unsigned* incoming) {
        self->ConfigureIncoming(incoming);
    }
};

__attribute__((naked))
void* NFS_THISCALL DynamicsCollisionGeometry::ResetEntry(void*) {
    asm volatile("movl %%ecx, %%eax\n\t"
                 "movw $0, 0x9c(%%eax)\n\t"
                 "ret" : : : "memory");
}

__attribute__((naked))
void NFS_THISCALL DynamicsCollisionGeometry::ConfigureEntry(
    void*, const float*, const float*, const float*, int, const float*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[run]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret $20"
        : : [run] "i"(&DynamicsCollisionGeometryEntries::Configure) : "memory");
}

// The native constructor forwards all five raw words, then reads the ECX
// preserved by ConfigureEntry. No FLD/FSTP is inserted in that transport.
__attribute__((naked))
void* NFS_THISCALL DynamicsCollisionGeometry::ConstructEntry(
    void*, const float*, const float*, const float*, int, const float*) {
    asm volatile(
        "movl 20(%%esp), %%eax\n\t"
        "movl 16(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 16(%%esp), %%eax\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 16(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 16(%%esp), %%eax\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[configure]\n\t.cfi_adjust_cfa_offset -20\n\t"
        "movl %%ecx, %%eax\n\t"
        "ret $20"
        : : [configure] "i"(&DynamicsCollisionGeometry::ConfigureEntry) : "memory");
}
} // namespace nfs::car

NFS_BIND_CODE(0x00487690, nfs::car::DynamicsCollisionGeometry::ResetEntry);
NFS_DIAGNOSTIC_CODE(0x00487690, nfs::car::DynamicsCollisionGeometry::ResetEntry);
NFS_BIND_CODE(0x004876f0, nfs::car::DynamicsCollisionGeometry::ConfigureEntry);
NFS_DIAGNOSTIC_CODE(0x004876f0, nfs::car::DynamicsCollisionGeometry::ConfigureEntry);
NFS_BIND_CODE(0x0048b5a0, nfs::car::DynamicsCollisionGeometry::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0048b5a0, nfs::car::DynamicsCollisionGeometry::ConstructEntry);
