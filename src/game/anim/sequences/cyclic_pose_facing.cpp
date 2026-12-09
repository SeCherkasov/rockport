#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/anim/sequences/cyclic_pose_pair.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* BlendFourAndNormalize(float, const void*, const void*, void*);
void TurnPointByQuaternion(const void*, const void*, void*);
void NFS_STDCALL PublishPlanarTurnOwned(const float*, const float*, float*);
void MultiplyQuaternions(const float*, const float*, float*);
}

namespace nfs::anim {
namespace {
using Rotation = void NFS_THISCALL(void*, unsigned, unsigned, void*);

template<class T> T Read(unsigned address) {
    return *reinterpret_cast<const volatile T*>(address);
}
unsigned Address(const volatile void* pointer) {
    return reinterpret_cast<unsigned>(pointer);
}
float* Floats(volatile unsigned* words) {
    return reinterpret_cast<float*>(const_cast<unsigned*>(words));
}

// Preserve the two FILD32/FSTP32 phases and the shared actual count cell.
void EndPhasePacket(volatile unsigned* frame, unsigned firstCount) {
    asm volatile("fildl 4(%[frame])\n\tdecl %[count]\n\t"
                 "movl %[count],4(%[frame])\n\tfstps -8(%[frame])\n\t"
                 "fildl 4(%[frame])\n\tfstps -12(%[frame])"
        : [count] "+&r"(firstCount) : [frame] "r"(frame)
        : "cc", "memory", "st");
}

void LastRotation(void* controller, volatile unsigned* frame,
                  volatile unsigned* output) {
    const unsigned table = Read<unsigned>(Address(controller) + 0x10);
    const unsigned index = Read<unsigned>(Address(controller) + 0x30);
    const unsigned entry = table + index * 4u;
    frame[-1] = Address(output);
    const unsigned secondHeader = Read<unsigned>(entry + 4);
    const unsigned secondCount = Read<unsigned short>(secondHeader + 4);
    const unsigned firstHeader = Read<unsigned>(entry);
    frame[1] = secondCount - 1u;
    const unsigned firstCount = Read<unsigned short>(firstHeader + 4);
    EndPhasePacket(frame, firstCount);
    CodeAt<Rotation>(0x004a6ba0u)(controller, frame[-3], frame[-2],
                                reinterpret_cast<void*>(frame[-1]));
}

// Raw float-word forwarding avoids an extra FLD/FSTP before the provider.
__attribute__((naked, noipa)) void BlendPacket(volatile unsigned*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\tmov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tmov 8(%%ebp),%%eax\n\t"
        "push 12(%%eax)\n\tpush 8(%%eax)\n\tpush 4(%%eax)\n\tpush (%%eax)\n\t"
        "call %P[blend]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [blend] "i"(&::nfs::math::BlendFourAndNormalize) : "memory");
}
__attribute__((naked, noipa)) void TurnPacket(volatile unsigned*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\tmov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $4,%%esp\n\tmov 8(%%ebp),%%eax\n\t"
        "push 8(%%eax)\n\tpush 4(%%eax)\n\tpush (%%eax)\n\t"
        "call %P[turn]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [turn] "i"(&::nfs::math::TurnPointByQuaternion) : "memory");
}

// Output S4 is loaded only after FLD result.x. Store/reload order matters
// when the public output aliases the quaternion or either trace packet.
__attribute__((naked, noipa)) void PublishFacing(
    volatile unsigned*, volatile unsigned*, volatile unsigned*) {
    asm volatile("push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "mov 8(%%esp),%%ebx\n\tmov 12(%%esp),%%edx\n\t"
        "flds (%%edx)\n\tmov 16(%%esp),%%eax\n\tmov (%%eax),%%eax\n\t"
        "mov 8(%%edx),%%ecx\n\tfstps (%%eax)\n\tflds 8(%%edx)\n\t"
        "fstpl -8(%%ebx)\n\tmov %%ecx,4(%%eax)\n\tflds (%%edx)\n\t"
        "fstpl -16(%%ebx)\n\tpop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\tret" : : : "memory");
}
__attribute__((naked, noipa)) void PrintFacing(volatile unsigned*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\tmov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\tmov 8(%%ebp),%%eax\n\t"
        "push 16(%%eax)\n\tpush 12(%%eax)\n\tpush 8(%%eax)\n\t"
        "push 4(%%eax)\n\tpush (%%eax)\n\tcall %P[print]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [print] "i"(&::nfs::str::format::PrintfFormatter::PrintStandard) : "memory");
}

void ReversePlanarTurn(volatile unsigned* frame) {
    asm volatile("flds 44(%[frame])\n\tfmuls %[minusOne]\n\tfstps 44(%[frame])"
        : : [frame] "r"(frame),
            [minusOne] "m"(*reinterpret_cast<const volatile unsigned*>(
                NFS_AT(earlySharedFloatNegativeOne))) : "memory", "st");
}

// Native trace conversion order interleaves span/counter publications with
// the four FSTP64s; keep those operations in a single ordered FP boundary.
__attribute__((naked, noipa)) void PublishStepTrace(
    CyclicPosePair*, volatile unsigned*, unsigned, unsigned, volatile unsigned*) {
    asm volatile("push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "mov 12(%%esp),%%edx\n\tmov 16(%%esp),%%ecx\n\t"
        "mov 20(%%esp),%%ebx\n\tmov 24(%%esp),%%eax\n\t"
        "mov 28(%%esp),%%esi\n\tflds 84(%%edx)\n\tfstpl -8(%%ecx)\n\t"
        "flds 80(%%edx)\n\tincl %%eax\n\tfstpl -16(%%ecx)\n\t"
        "mov %%ebx,68(%%edx)\n\tflds 76(%%edx)\n\tmov %%eax,(%%esi)\n\t"
        "fstpl -24(%%ecx)\n\tflds 72(%%edx)\n\tfstpl -32(%%ecx)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        : : : "memory");
}
__attribute__((naked, noipa)) void PrintStep(volatile unsigned*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\tmov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tmov 8(%%ebp),%%eax\n\t"
        "push 36(%%eax)\n\tpush 32(%%eax)\n\tpush 28(%%eax)\n\t"
        "push 24(%%eax)\n\tpush 20(%%eax)\n\tpush 16(%%eax)\n\t"
        "push 12(%%eax)\n\tpush 8(%%eax)\n\tpush 4(%%eax)\n\tpush (%%eax)\n\t"
        "call %P[print]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [print] "i"(&::nfs::str::format::PrintfFormatter::PrintStandard) : "memory");
}
} // namespace

void CyclicPosePair::FacingIncoming(CyclicPosePair* self,
    volatile unsigned* frame, volatile unsigned* outputHome, unsigned atEnd) {
    volatile unsigned* const first = frame + (atEnd ? 2 : 1);
    volatile unsigned* const second = frame + (atEnd ? 6 : 5);
    volatile unsigned* const blended = frame + (atEnd ? 10 : 9);
    if (atEnd) {
        LastRotation(self->firstTrack, frame, first);
        LastRotation(self->secondTrack, frame, second);
    } else {
        frame[-1] = Address(first);
        void* const firstTrack = self->firstTrack;
        frame[-2] = 0;
        frame[-3] = 0;
        CodeAt<Rotation>(0x004a6ba0u)(firstTrack, frame[-3], frame[-2],
                                    reinterpret_cast<void*>(frame[-1]));
        frame[-1] = Address(second);
        void* const secondTrack = self->secondTrack;
        frame[-2] = 0;
        frame[-3] = 0;
        CodeAt<Rotation>(0x004a6ba0u)(secondTrack, frame[-3], frame[-2],
                                    reinterpret_cast<void*>(frame[-1]));
    }
    frame[-1] = Address(blended);
    const unsigned weight = self->blendWeight;
    frame[-2] = Address(second);
    frame[-3] = Address(first);
    frame[-4] = weight;
    BlendPacket(frame - 4);

    frame[-5] = Address(second);
    frame[-6] = Address(first);
    frame[-7] = Address(blended);
    first[0] = 0;
    first[1] = 0x3f800000u;
    first[2] = 0;
    first[3] = 0x3f800000u;
    TurnPacket(frame - 7);
    PublishFacing(frame, second, outputHome);
    frame[-5] = NFS_AT(rdata_00896038);
    PrintFacing(frame - 5);
}

void CyclicPosePair::StepFacingIncoming(CyclicPosePair* self,
    volatile unsigned* frame, volatile unsigned* spanHome, unsigned initialized) {
    if (initialized == 0) {
        self->facingSpan = 0xffffffffu;
        self->facingRotation[0] = 0;
        self->facingRotation[1] = 0;
        self->facingRotation[2] = 0;
        self->facingRotation[3] = 0x3f800000u;
        self->facingInitialized = 1;
        return;
    }
    const unsigned span = *spanHome;
    if (self->facingSpan == span) return;
    self->StartFacing(Floats(frame + 6));
    self->EndFacing(Floats(frame + 4));
    frame[-1] = Address(frame + 10);
    frame[-2] = Address(frame + 4);
    frame[-3] = Address(frame + 6);
    ::nfs::math::PublishPlanarTurnOwned(
        reinterpret_cast<const float*>(frame[-3]),
        reinterpret_cast<const float*>(frame[-2]),
        reinterpret_cast<float*>(frame[-1]));
    if (self->facingSpan - 1u == span) ReversePlanarTurn(frame);
    frame[-1] = Address(frame + 6);
    frame[-2] = Address(frame + 10);
    const unsigned root = Address(self) + 0x48;
    frame[-3] = root;
    ::nfs::math::MultiplyQuaternions(
        reinterpret_cast<const float*>(frame[-3]),
        reinterpret_cast<const float*>(frame[-2]),
        reinterpret_cast<float*>(frame[-1]));
    const unsigned x = frame[6];
    const unsigned y = frame[7];
    self->facingRotation[0] = x;
    const unsigned z = frame[8];
    self->facingRotation[1] = y;
    const unsigned w = frame[9];
    self->facingRotation[2] = z;
    auto* const counterHome = reinterpret_cast<volatile unsigned*>(NFS_AT(bss_00911E90));
    const unsigned counter = *counterHome;
    self->facingRotation[3] = w;
    PublishStepTrace(self, frame, span, counter, counterHome);
    frame[-9] = counter;
    frame[-10] = NFS_AT(rdata_00896184);
    PrintStep(frame - 10);
}

void CyclicPosePair::StartFacing(float* output) { StartFacingEntry(this, output); }
void CyclicPosePair::EndFacing(float* output) { EndFacingEntry(this, output); }
void CyclicPosePair::StepFacing(unsigned span) { StepFacingEntry(this, span); }

void NFS_THISCALL CyclicPosePair::StartFacingEntry(CyclicPosePair*, float*) {
    // F=originalESP-0x34. Its quaternion scratch and saved ESI remain actual
    // cells; the 28 lower bytes retain the blend and turn argument packets.
    asm volatile("sub $0x30,%%esp\n\t.cfi_adjust_cfa_offset 48\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-56\n\t"
        "sub $0x1c,%%esp\n\t.cfi_adjust_cfa_offset 28\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-88\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "lea 0x58(%%ebp),%%eax\n\tlea 0x20(%%ebp),%%edx\n\t"
        "push $0\n\tpush %%eax\n\tpush %%edx\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\t.cfi_def_cfa 4,88\n\tpop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "add $0x1c,%%esp\n\t.cfi_adjust_cfa_offset -28\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "add $0x30,%%esp\n\t.cfi_adjust_cfa_offset -48\n\tret $4"
        : : [body] "i"(&CyclicPosePair::FacingIncoming) : "memory");
}
void NFS_THISCALL CyclicPosePair::EndFacingEntry(CyclicPosePair*, float*) {
    // F=originalESP-0x38; F+4 is the reused signed count conversion cell.
    asm volatile("sub $0x34,%%esp\n\t.cfi_adjust_cfa_offset 52\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-60\n\t"
        "sub $0x1c,%%esp\n\t.cfi_adjust_cfa_offset 28\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-92\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "lea 0x5c(%%ebp),%%eax\n\tlea 0x20(%%ebp),%%edx\n\t"
        "push $1\n\tpush %%eax\n\tpush %%edx\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\t.cfi_def_cfa 4,92\n\tpop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "add $0x1c,%%esp\n\t.cfi_adjust_cfa_offset -28\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "add $0x34,%%esp\n\t.cfi_adjust_cfa_offset -52\n\tret $4"
        : : [body] "i"(&CyclicPosePair::FacingIncoming) : "memory");
}
void NFS_THISCALL CyclicPosePair::StepFacingEntry(CyclicPosePair*, unsigned) {
    // The native frame rounds original EBP down to eight bytes. Read the
    // flag before publishing saved EDI; S4 is deliberately not read here.
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-8,%%esp\n\t"
        "sub $0x2c,%%esp\n\tpush %%ebx\n\t"
        ".cfi_escape 0x10,3,8,0x75,0,0x11,0x78,0x1a,0x11,0x50,0x22\n\t"
        "push %%esi\n\t"
        ".cfi_escape 0x10,6,8,0x75,0,0x11,0x78,0x1a,0x11,0x4c,0x22\n\t"
        "movzbl 0x58(%%ecx),%%eax\n\tpush %%edi\n\t"
        ".cfi_escape 0x10,7,8,0x75,0,0x11,0x78,0x1a,0x11,0x48,0x22\n\t"
        "mov %%esp,%%edx\n\tsub $0x28,%%esp\n\tand $-16,%%esp\n\t"
        "push %%eax\n\tlea 8(%%ebp),%%eax\n\tpush %%eax\n\tpush %%edx\n\t"
        "push %%ecx\n\tcall %P[body]\n\tmov %%ebp,%%esp\n\tand $-8,%%esp\n\t"
        "sub $0x38,%%esp\n\tpop %%edi\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\tpop %%ebx\n\t.cfi_restore 3\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        : : [body] "i"(&CyclicPosePair::StepFacingIncoming) : "memory");
}
} // namespace nfs::anim

NFS_BIND_CODE(0x004a7ca0, nfs::anim::CyclicPosePair::StartFacingEntry);
NFS_DIAGNOSTIC_CODE(0x004a7ca0, nfs::anim::CyclicPosePair::StartFacingEntry);
NFS_BIND_CODE(0x004a7d50, nfs::anim::CyclicPosePair::EndFacingEntry);
NFS_DIAGNOSTIC_CODE(0x004a7d50, nfs::anim::CyclicPosePair::EndFacingEntry);
NFS_BIND_CODE(0x004a9af0, nfs::anim::CyclicPosePair::StepFacingEntry);
NFS_DIAGNOSTIC_CODE(0x004a9af0, nfs::anim::CyclicPosePair::StepFacingEntry);
