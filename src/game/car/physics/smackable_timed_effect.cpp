#include "game/car/physics/smackable_physics_object.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
unsigned char NFS_THISCALL SpawnFromPart_684c60(void*);
namespace {
unsigned ReadWord(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned*>(
        static_cast<const unsigned char*>(base) + offset);
}
void WriteWord(void* base, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile unsigned*>(
        static_cast<unsigned char*>(base) + offset) = value;
}
volatile float& FloatAt(void* base, unsigned offset) {
    return *reinterpret_cast<volatile float*>(
        static_cast<unsigned char*>(base) + offset);
}
const volatile float& StepAt(const volatile unsigned* step) {
    return *reinterpret_cast<const volatile float*>(step);
}
const volatile float& Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}

// Keep the non-pop elapsed publication and both comparisons on one x87
// stack. The attachment word is read before the elapsed store.
bool ShouldSpawnTimedEffect(SmackablePhysicsObject* self,
                            const volatile unsigned* step) {
    unsigned spawn, status;
    asm volatile(
        "flds %[step]\n\tfadds %[elapsed]\n\t"
        "movl %[attachment],%[spawn]\n\tfsts %[elapsed]\n\t"
        "testl %[spawn],%[spawn]\n\tjz 1f\n\t"
        "flds %[period]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tjnz 1f\n\t"
        "fcomps %[period]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tjnz 2f\n\t"
        "movl $1,%[spawn]\n\tjmp 3f\n\t"
        "1: fstp %%st(0)\n\t2: xorl %[spawn],%[spawn]\n\t3:"
        : [spawn] "=&r"(spawn), "=&a"(status),
          [elapsed] "+m"(FloatAt(self, 0xe8))
        : [step] "m"(StepAt(step)),
          [attachment] "m"(self->field_114),
          [period] "m"(self->field_fc), [zero] "m"(Zero())
        : "cc", "memory", "st", "st(1)");
    return spawn != 0;
}

bool HasPositiveCounter(SmackablePhysicsObject* self, unsigned offset) {
    unsigned status;
    unsigned char positive;
    asm volatile(
        "flds %[counter]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tsetz %[positive]"
        : "=&a"(status), [positive] "=qm"(positive)
        : [counter] "m"(FloatAt(self, offset)), [zero] "m"(Zero())
        : "cc", "memory", "st");
    return positive != 0;
}
void DecrementCounter(SmackablePhysicsObject* self,
                      const volatile unsigned* step) {
    asm volatile("flds %[counter]\n\tfsubs %[step]\n\tfstps %[counter]"
        : [counter] "+m"(FloatAt(self, 0xf0))
        : [step] "m"(StepAt(step)) : "memory", "st");
}
bool CounterHasExpired(SmackablePhysicsObject* self) {
    unsigned status;
    unsigned char expired;
    asm volatile(
        "flds %[counter]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tsetnp %[expired]"
        : "=&a"(status), [expired] "=qm"(expired)
        : [counter] "m"(FloatAt(self, 0xf0)), [zero] "m"(Zero())
        : "cc", "memory", "st");
    // Native JP skips restart for greater/unordered, not less/equal.
    return expired != 0;
}

// A raw F32 outgoing word avoids another compiler-generated FLD/FSTP.
// The target table is held between the step FLD and the scale FMUL.
void ApplyDrainStep(void*, const void*, const volatile unsigned*)
    __attribute__((naked, noipa));
void ApplyDrainStep(void*, const void*, const volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "push %%ebx\n\t.cfi_offset %%ebx,-12\n\t"
        "push %%esi\n\t.cfi_offset %%esi,-16\n\t"
        "and $-16,%%esp\n\tsub $16,%%esp\n\t"
        "mov 8(%%ebp),%%esi\n\tmov 16(%%ebp),%%eax\n\tflds (%%eax)\n\t"
        "mov (%%esi),%%ebx\n\tmov 12(%%ebp),%%edx\n\tfmuls (%%edx)\n\t"
        "mov %%esi,%%ecx\n\tfchs\n\tfstps (%%esp)\n\tcall *0x7c(%%ebx)\n\t"
        "lea -8(%%ebp),%%esp\n\tpop %%esi\n\t.cfi_restore %%esi\n\t"
        "pop %%ebx\n\t.cfi_restore %%ebx\n\tleave\n\t.cfi_restore %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\tret"
        : : : "memory");
}

// The scale remains live in ST0 from slot18 until the third product.
// The fresh table is captured after FLD x and before the first FMUL;
// its slot8C is read only after all three F32 stores.
void ScaleAndPushEffect(void*, unsigned, volatile unsigned*)
    __attribute__((naked, noipa));
void ScaleAndPushEffect(void*, unsigned, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "push %%ebx\n\t.cfi_offset %%ebx,-12\n\t"
        "push %%esi\n\t.cfi_offset %%esi,-16\n\t"
        "push %%edi\n\t.cfi_offset %%edi,-20\n\t"
        "and $-16,%%esp\n\tsub $16,%%esp\n\t"
        "mov 8(%%ebp),%%edi\n\tmov 16(%%ebp),%%esi\n\t"
        "mov 12(%%ebp),%%eax\n\tmov %%edi,%%ecx\n\tcall *0x18(%%eax)\n\t"
        "flds (%%esi)\n\tmov (%%edi),%%ebx\n\tfmul %%st(1),%%st\n\t"
        "mov %%esi,(%%esp)\n\tfstps (%%esi)\n\t"
        "flds 4(%%esi)\n\tfmul %%st(1),%%st\n\tfstps 4(%%esi)\n\t"
        "fmuls 8(%%esi)\n\tfstps 8(%%esi)\n\t"
        "mov %%edi,%%ecx\n\tcall *0x8c(%%ebx)\n\t"
        "lea -12(%%ebp),%%esp\n\tpop %%edi\n\t.cfi_restore %%edi\n\t"
        "pop %%esi\n\t.cfi_restore %%esi\n\t"
        "pop %%ebx\n\t.cfi_restore %%ebx\n\tleave\n\t.cfi_restore %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\tret"
        : : : "memory");
}
} // namespace

bool SmackablePhysicsObject::DrainTimedEffectIncoming(
    SmackablePhysicsObject* self, const volatile unsigned* step) {
    if (!HasPositiveCounter(self, 0xf4) || !HasPositiveCounter(self, 0xf0))
        return false;

    auto* const body = reinterpret_cast<unsigned char*>(self) + 0x2c;
    const unsigned bodyTable = ReadWord(body, 0);
    using Pick = void* NFS_THISCALL(void*);
    void* const target = CodeAt<Pick>(ReadWord(
        reinterpret_cast<void*>(bodyTable), 0x54))(body);
    DecrementCounter(self, step);
    const void* scale = attrib::GetValuePtr(
        reinterpret_cast<unsigned char*>(self) + 0xd0, 0x44f1273b, 1);
    if (scale == nullptr) scale = attrib::DefaultValuePtr(4);
    ApplyDrainStep(target, scale, step);
    if (CounterHasExpired(self)) {
        using Restart = void NFS_THISCALL(void*);
        const unsigned table = ReadWord(body, 0);
        CodeAt<Restart>(ReadWord(reinterpret_cast<void*>(table), 8))(body);
        WriteWord(self, 0xf0, 0);
    }
    return true;
}

void SmackablePhysicsObject::UpdateTimedEffectIncoming(
    SmackablePhysicsObject* self, const volatile unsigned* step,
    volatile unsigned* scratch) {
    if (ShouldSpawnTimedEffect(self, step)) SpawnFromPart_684c60(self);
    // Native reloads original S4 only after the optional spawn callback.
    const bool active = self->DrainTimedEffect(*step);
    auto* const body = reinterpret_cast<unsigned char*>(self) + 0x2c;
    const unsigned bodyTable = ReadWord(body, 0);
    *reinterpret_cast<volatile unsigned char*>(
        reinterpret_cast<unsigned char*>(self) + 0x110) = active;
    using Pick = void* NFS_THISCALL(void*);
    void* const frame = CodeAt<Pick>(ReadWord(
        reinterpret_cast<void*>(bodyTable), 0x54))(body);
    if (ReadWord(self, 0x118) == 0) return;

    const unsigned source = ReadWord(self, 0x130);
    const unsigned middle = ReadWord(reinterpret_cast<void*>(source), 0xf0);
    scratch[4] = middle;
    scratch[3] = 0;
    const unsigned first = scratch[3];
    scratch[5] = 0;
    const unsigned third = scratch[5];
    scratch[0] = first;
    const unsigned scaleTable = ReadWord(frame, 0);
    scratch[2] = third;
    scratch[1] = middle;
    ScaleAndPushEffect(frame, scaleTable, scratch);
}

void SmackablePhysicsObject::UpdateTimedEffect(unsigned rawStep) {
    volatile unsigned step = rawStep;
    volatile unsigned scratch[6];
    UpdateTimedEffectIncoming(this, &step, scratch);
}
bool SmackablePhysicsObject::DrainTimedEffect(unsigned rawStep) {
    volatile unsigned step = rawStep;
    return DrainTimedEffectIncoming(this, &step);
}

void NFS_THISCALL SmackablePhysicsObject::UpdateTimedEffectEntry(void*, unsigned) {
    asm volatile(
        "sub $24,%%esp\n\t.cfi_adjust_cfa_offset 24\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-32\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi,-36\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-40\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "lea 12(%%ebp),%%eax\n\tlea 40(%%ebp),%%edx\n\t"
        "and $-16,%%esp\n\tsub $4,%%esp\n\t"
        "push %%eax\n\tpush %%edx\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore %%ebp\n\t"
        ".cfi_def_cfa %%esp,36\n\tpop %%edi\n\t.cfi_restore %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\tpop %%esi\n\t.cfi_restore %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\tadd $24,%%esp\n\t"
        ".cfi_adjust_cfa_offset -24\n\tret $4"
        : : [body] "i"(&SmackablePhysicsObject::UpdateTimedEffectIncoming) : "memory");
}
bool NFS_THISCALL SmackablePhysicsObject::DrainTimedEffectEntry(void*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "lea 8(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\tret $4"
        : : [body] "i"(&SmackablePhysicsObject::DrainTimedEffectIncoming) : "memory");
}
} // namespace nfs::car

NFS_BIND_CODE(0x00684f10, nfs::car::SmackablePhysicsObject::UpdateTimedEffectEntry);
NFS_DIAGNOSTIC_CODE(0x00684f10, nfs::car::SmackablePhysicsObject::UpdateTimedEffectEntry);
NFS_BIND_CODE(0x0066a0b0, nfs::car::SmackablePhysicsObject::DrainTimedEffectEntry);
NFS_DIAGNOSTIC_CODE(0x0066a0b0, nfs::car::SmackablePhysicsObject::DrainTimedEffectEntry);
