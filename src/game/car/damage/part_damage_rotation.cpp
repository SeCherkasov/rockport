#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/damage/vehiclepartdamagebehaviour.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void*, const void*);
void InvertAffine(void*, const void*);
void* eMulVector3(void*, const void*, const void*);
}
namespace nfs::world { void* eMulMatrix(void*, const void*, const void*); }

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
struct RotationTuning {
    float travelScale;
    float damping;
    float stiffness;
    volatile unsigned initialized;
};
static_assert(offsetof(RotationTuning, travelScale) == 0);
static_assert(offsetof(RotationTuning, damping) == 4);
static_assert(offsetof(RotationTuning, stiffness) == 8);
static_assert(offsetof(RotationTuning, initialized) == 12);
static_assert(sizeof(RotationTuning) == 16);

constinit RotationTuning rotationTuning{};

RotationTuning& GetRotationTuning() {
    return rotationTuning;
}

template <class T> __attribute__((always_inline)) inline T Read(const void* p, unsigned offset = 0) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(p) + offset);
}
__attribute__((always_inline)) inline volatile Word& Cell(void* p, unsigned offset = 0) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(p) + offset);
}
__attribute__((always_inline)) inline const volatile float& FloatAt(const void* p, unsigned offset = 0) {
    return *reinterpret_cast<const volatile float*>(reinterpret_cast<unsigned>(p) + offset);
}
template <class T> __attribute__((always_inline)) inline T Read(unsigned address, unsigned offset = 0) {
    return Read<T>(reinterpret_cast<const void*>(address), offset);
}
__attribute__((always_inline)) inline volatile Word& Cell(unsigned address, unsigned offset = 0) {
    return Cell(reinterpret_cast<void*>(address), offset);
}
__attribute__((always_inline)) inline const volatile float& FloatAt(unsigned address, unsigned offset = 0) {
    return FloatAt(reinterpret_cast<const void*>(address), offset);
}
__attribute__((always_inline)) inline bool Odd5(unsigned status) {
    const unsigned bits = (status >> 8) & 5u;
    return bits == 1u || bits == 4u;
}
__attribute__((always_inline)) inline bool Odd41(unsigned status) {
    const unsigned bits = (status >> 8) & 0x41u;
    return bits == 1u || bits == 0x40u;
}

// The virtual slot has a void source API. Capture its physical reply without
// asserting an unsigned provider prototype; the native packet seeds EAX=table.
unsigned TickParts(void*, const void*) __attribute__((naked, noipa));
unsigned TickParts(void*, const void*) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
                 "sub $12,%%esp\n\tmov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%edx\n\t"
                 "push %%edx\n\tmov (%%ecx),%%eax\n\tcall *0x10(%%eax)\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t"
                 ".cfi_restore 5\n\tret" : : : "memory");
}
}

// B = AlignDown(original ESP-4,16)-0x90. Only the native homes are exposed
// to transform callbacks; the native entry supplies this exact layout.
struct VehiclePartDamageBehaviour::RotationFrame {
    unsigned savedRegisters[3];
    volatile unsigned carried;                    // B+0x0C
    unsigned basis[16];                           // B+0x10
    unsigned turned[16];                          // B+0x50
};

unsigned VehiclePartDamageBehaviour::CalculateRotationIncoming(
    VehiclePartDamageBehaviour* self, RotationFrame* frame,
    const volatile unsigned* homes) {
    static_assert(offsetof(RotationFrame, carried) == 0x0c);
    static_assert(offsetof(RotationFrame, basis) == 0x10);
    static_assert(offsetof(RotationFrame, turned) == 0x50);
    static_assert(sizeof(RotationFrame) == 0x90);
    const void* const heldMatrix = reinterpret_cast<const void*>(homes[0]);
    math::CopyMatrix4x4_444fe0(frame->basis, heldMatrix);
    math::InvertAffine(frame->basis, frame->basis);
    world::eMulMatrix(frame->turned, heldMatrix, frame->basis);

    // Preserve the native FLD/FXCH/FSTP row copies, including quieting and
    // the raw X DWORD interleaved with the two floating-point components.
    const void* owner = Read<void*>(self, 4);
    asm volatile("flds 0x24(%[o])\n\tmov 0x20(%[o]),%%eax\n\tflds 0x28(%[o])\n\t"
                 "mov %%eax,0xb0(%[s])\n\tfxch %%st(1)\n\tfstps 0xb4(%[s])\n\tfstps 0xb8(%[s])"
        : : [o] "r"(owner), [s] "r"(self) : "eax", "st", "st(1)", "memory");
    owner = Read<void*>(self, 4);
    asm volatile("flds 0x14(%[o])\n\tflds 0x18(%[o])\n\tmov 0x10(%[o]),%%eax\n\t"
                 "mov %%eax,0xa0(%[s])\n\tfxch %%st(1)\n\tfstps 0xa4(%[s])\n\tfstps 0xa8(%[s])"
        : : [o] "r"(owner), [s] "r"(self) : "eax", "st", "st(1)", "memory");
    owner = Read<void*>(self, 4);
    asm volatile("flds 0x34(%[o])\n\tmov 0x30(%[o]),%%eax\n\tflds 0x38(%[o])\n\t"
                 "fxch %%st(1)\n\tmov %%eax,0x90(%[s])\n\tfstps 0x94(%[s])\n\tfstps 0x98(%[s])"
        : : [o] "r"(owner), [s] "r"(self) : "eax", "st", "st(1)", "memory");

    owner = Read<void*>(self, 4);
    math::eMulVector3(&self->field_b0, frame->turned,
                     reinterpret_cast<const unsigned char*>(owner) + 0x20);
    owner = Read<void*>(self, 4);
    math::eMulVector3(&self->field_a0, frame->turned,
                     reinterpret_cast<const unsigned char*>(owner) + 0x10);
    owner = Read<void*>(self, 4);
    unsigned reply = reinterpret_cast<unsigned>(math::eMulVector3(
        &self->field_90, frame->turned,
        reinterpret_cast<const unsigned char*>(owner) + 0x30));

    // Each phase below leaves exactly the native live x87 values for the
    // next phase. Integer C++ controls the state machine; it does no FP work.
    // In particular FNSTSW reads the real TOP, exception and condition bits.
    asm volatile("flds 0xb4(%[s])\n\tfmuls %[unit]\n\tfstps %[carried]\n\t"
                 "flds 0xb0(%[s])\n\tmov %[carried],%%edx\n\tfmuls %[unit]\n\t"
                 "mov %%edx,0xb4(%[s])\n\tfstps 0xb0(%[s])\n\t"
                 "flds 0xb8(%[s])\n\tfmuls %[unit]\n\tfstps 0xb8(%[s])\n\t"
                 "flds %[limit]\n\tfcomps %[zero]\n\tfnstsw %%ax"
        : "+a"(reply), [carried] "+m"(frame->carried)
        : [s] "r"(self), [unit] "m"(FloatAt(NFS_AT(sharedTurnsPerRadian))),
          [zero] "m"(FloatAt(NFS_AT(sharedFloatZero))),
          [limit] "m"(homes[1]) : "edx", "st", "memory");
    if (Odd41(reply)) {
        Cell(self, 0xc4) = 0;
        return reply;
    }

    owner = Read<void*>(self, 4);
    reply = reinterpret_cast<unsigned>(owner);
    asm volatile("flds %[step]" : : [step] "m"(FloatAt(owner, 0x17a4)) : "st", "memory");
    const void* const lateMatrix = reinterpret_cast<const void*>(homes[0]);
    asm volatile("flds %[reading]\n\tfmuls %[factor]\n\tfcoms %[zero]\n\tfnstsw %%ax"
        : "+a"(reply) : [reading] "m"(FloatAt(lateMatrix, 0x28)),
          [factor] "m"(FloatAt(NFS_AT(sharedFloatQuarter))),
          [zero] "m"(FloatAt(NFS_AT(sharedFloatZero))) : "st", "memory");
    if (!Odd5(reply)) {
        asm volatile("fstp %%st(0)\n\tflds %[zero]"
            : : [zero] "m"(FloatAt(NFS_AT(sharedFloatZero))) : "st", "memory");
    }
    auto& tuning = GetRotationTuning();
    float* const values[]{&tuning.stiffness, &tuning.damping, &tuning.travelScale};
    reply = tuning.initialized;
    asm volatile("fchs" : : : "st", "memory");
    for (unsigned index = 0; index != 3; ++index) {
        const unsigned bit = 1u << index;
        if ((reply & bit) == 0) {
            unsigned value = homes[index + 2];
            asm volatile("" : "+r"(value) : : "memory");
            reply |= bit;
            tuning.initialized = reply;
            Cell(values[index]) = value;
        }
    }

    // ST0=target, ST1=step -> ST0=rate, ST1=step; no F32 rounding here.
    asm volatile("fsubs %[travel]\n\tfmuls %[stiffness]\n\tflds %[damping]\n\t"
                 "fmuls %[velocity]\n\tfsubrp %%st,%%st(1)"
        : : [travel] "m"(self->rotationTravel),
          [stiffness] "m"(tuning.stiffness),
          [damping] "m"(tuning.damping),
          [velocity] "m"(self->rotationVelocity) : "st", "st(1)", "memory");

    // A reach, lean or sway only contributes above its own ordered threshold.
    asm volatile("flds %[reach]\n\tfcoms %[zero]\n\tfnstsw %%ax"
        : "+a"(reply) : [reach] "m"(self->field_90),
          [zero] "m"(FloatAt(NFS_AT(sharedFloatZero))) : "st", "memory");
    if (Odd5(reply)) asm volatile("fchs" : : : "st", "memory");
    asm volatile("fcomps %[threshold]\n\tfnstsw %%ax"
        : "+a"(reply) : [threshold] "m"(FloatAt(NFS_AT(earlySharedFloat0p1))) : "st", "memory");
    if ((reply & 0x4100u) == 0) {
        asm volatile("flds %[reach]\n\tfdivs %[scale]\n\tfsubrp %%st,%%st(1)"
            : : [reach] "m"(self->field_90), [scale] "m"(tuning.travelScale)
            : "st", "st(1)", "memory");
    }
    asm volatile("flds %[lean]\n\tfcoms %[zero]\n\tfnstsw %%ax"
        : "+a"(reply) : [lean] "m"(self->field_a8),
          [zero] "m"(FloatAt(NFS_AT(sharedFloatZero))) : "st", "memory");
    if (Odd5(reply)) asm volatile("fchs" : : : "st", "memory");
    asm volatile("fcomps %[threshold]\n\tfnstsw %%ax"
        : "+a"(reply) : [threshold] "m"(FloatAt(NFS_AT(sharedFloat0p35))) : "st", "memory");
    if ((reply & 0x4100u) == 0) {
        asm volatile("flds %[lean]\n\tfdivs %[scale]\n\tfmuls %[factor]\n\tfsubrp %%st,%%st(1)"
            : : [lean] "m"(self->field_a8), [scale] "m"(tuning.travelScale),
              [factor] "m"(FloatAt(NFS_AT(sharedFloat3))) : "st", "st(1)", "memory");
    }
    asm volatile("flds %[carried]\n\tfchs\n\tfcoms %[zero]\n\tfnstsw %%ax"
        : "+a"(reply) : [carried] "m"(frame->carried),
          [zero] "m"(FloatAt(NFS_AT(sharedFloatZero))) : "st", "memory");
    if (Odd5(reply)) asm volatile("fchs" : : : "st", "memory");
    asm volatile("fcomps %[threshold]\n\tfnstsw %%ax"
        : "+a"(reply) : [threshold] "m"(FloatAt(NFS_AT(earlySharedFloat0p01))) : "st", "memory");
    if ((reply & 0x4100u) == 0) {
        asm volatile("flds %[carried]\n\tfmuls %[factor]\n\tfsubrp %%st,%%st(1)"
            : : [carried] "m"(frame->carried),
              [factor] "m"(FloatAt(NFS_AT(sharedFloat36))) : "st", "st(1)", "memory");
    }

    // Round velocity into the actual carried home, then keep reached wide
    // across its rounded publication and lower/upper comparisons.
    asm volatile("fmul %%st(1),%%st\n\tfadds %[velocity]\n\tfstps %[carried]\n\t"
                 "fmuls %[carried]\n\tmov %[carried],%%eax\n\tmov %%eax,%[velocity]\n\t"
                 "fadds %[travel]\n\tfcoms %[zero]\n\tfsts %[travel]\n\tfnstsw %%ax"
        : "+a"(reply), [carried] "+m"(frame->carried),
          [velocity] "+m"(self->rotationVelocity), [travel] "+m"(self->rotationTravel)
        : [zero] "m"(FloatAt(NFS_AT(sharedFloatZero))) : "st", "memory");
    if (Odd5(reply)) {
        asm volatile("fstp %%st(0)\n\tflds %[carried]\n\tfmuls %[bounce]\n\tfstps %[velocity]"
            : [velocity] "=m"(self->rotationVelocity) : [carried] "m"(frame->carried),
              [bounce] "m"(FloatAt(NFS_AT(earlySharedFloatNegative0p2))) : "st", "memory");
        Cell(self, 0xc4) = 0;
    } else {
        asm volatile("fcomps %[limit]\n\tfnstsw %%ax"
            : "+a"(reply) : [limit] "m"(homes[1]) : "st", "memory");
        if ((reply & 0x4100u) == 0) {
            asm volatile("flds %[carried]" : : [carried] "m"(frame->carried) : "st", "memory");
            const unsigned lateLimit = homes[1];
            asm volatile("fmuls %[bounce]\n\tmov %[limit],%[travel]\n\tfstps %[velocity]"
                : [travel] "=m"(self->rotationTravel), [velocity] "=m"(self->rotationVelocity)
                : [limit] "r"(lateLimit), [bounce] "m"(FloatAt(NFS_AT(sharedFloatNegativeHalf)))
                : "st", "memory");
        }
    }
    return reply;
}

VehiclePartDamageBehaviour::RotationReply VehiclePartDamageBehaviour::CalculateRotation(
    const void* matrix, unsigned limit, unsigned stiffness, unsigned damping, unsigned scale) {
    alignas(16) RotationFrame frame;
    volatile unsigned homes[5]{reinterpret_cast<unsigned>(matrix), limit, stiffness, damping, scale};
    const unsigned reply = CalculateRotationIncoming(this, &frame, homes);
    return {reply, Read<Word>(this, 0xc4)};
}

long double VehiclePartDamageBehaviour::CalcPartRotation(
    const void* matrix, float limit, float stiffness, float damping, float scale) {
    const RotationReply reply = CalculateRotation(matrix, Read<Word>(&limit),
        Read<Word>(&stiffness), Read<Word>(&damping), Read<Word>(&scale));
    long double result;
    asm volatile("flds %[travel]" : "=t"(result) : [travel] "m"(reply.travelBits) : "memory");
    return result;
}

long double NFS_THISCALL VehiclePartDamageBehaviour::CalcPartRotationEntry(
    VehiclePartDamageBehaviour*, const void*, float, float, float, float) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
                 "sub $0x84,%%esp\n\tpush %%ebx\n\tpush %%esi\n\tpush %%edi\n\t"
                 ".cfi_escape 0x10,3,8,0x75,0,0x09,0xf0,0x1a,0x08,0x88,0x1c\n\t"
                 ".cfi_escape 0x10,6,8,0x75,0,0x09,0xf0,0x1a,0x08,0x8c,0x1c\n\t"
                 ".cfi_escape 0x10,7,8,0x75,0,0x09,0xf0,0x1a,0x08,0x90,0x1c\n\t"
                 "mov %%ecx,%%esi\n\tlea 8(%%ebp),%%eax\n\tmov %%esp,%%edx\n\t"
                 "sub $4,%%esp\n\tpush %%eax\n\tpush %%edx\n\tpush %%esi\n\tcall %P[body]\n\tadd $16,%%esp\n\t"
                 "flds 0xc4(%%esi)\n\tpop %%edi\n\tpop %%esi\n\tpop %%ebx\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 3\n\t.cfi_restore 6\n\t.cfi_restore 7\n\t.cfi_restore 5\n\tret $20"
        : : [body] "i"(&VehiclePartDamageBehaviour::CalculateRotationIncoming) : "memory");
}

unsigned VehiclePartDamageBehaviour::UpdateIncoming(
    VehiclePartDamageBehaviour* self, const void* heldMatrix, volatile unsigned* angles) {
    TickParts(self, heldMatrix);
    const void* first = Read<void*>(self, 0x70);
    if (Read<short>(first) == 1) {
        angles[0] = 0;
        const RotationReply rotation = self->CalculateRotation(
            heldMatrix, 0x3ce38e39u, 0x4019999au, 0x3e4ccccdu, 0x42a00000u);
        asm volatile("flds %[travel]\n\tfmuls %[factor]\n\tfstps %[angle]"
            : [angle] "=m"(angles[1]) : [travel] "m"(rotation.travelBits),
              [factor] "m"(FloatAt(NFS_AT(sharedDegreesPerTurn))) : "st", "memory");
        angles[2] = 0;
        self->AnimatePart(0xfu, reinterpret_cast<const float*>(const_cast<const unsigned*>(angles)), heldMatrix);
    }
    const void* const second = Read<void*>(self, 0x5c);
    unsigned reply = reinterpret_cast<unsigned>(second);
    if (Read<short>(second) == 1) {
        angles[0] = 0;
        const RotationReply rotation = self->CalculateRotation(
            heldMatrix, 0x3ce38e39u, 0x4019999au, 0x3e4ccccdu, 0x43020000u);
        asm volatile("flds %[travel]\n\tfmuls %[factor]\n\tfchs\n\tfstps %[angle]"
            : [angle] "=m"(angles[1]) : [travel] "m"(rotation.travelBits),
              [factor] "m"(FloatAt(NFS_AT(sharedDegreesPerTurn))) : "st", "memory");
        angles[2] = 0;
        reply = self->AnimatePart(0xau, reinterpret_cast<const float*>(const_cast<const unsigned*>(angles)), heldMatrix);
    }
    const void* const third = Read<void*>(self, 0x74);
    if (Read<short>(third) == 1) {
        const RotationReply rotation = self->CalculateRotation(
            heldMatrix, 0x3ce38e39u, 0x4019999au, 0x3e4ccccdu, 0x42a00000u);
        reply = rotation.eax;
        asm volatile("flds %[travel]\n\tfstp %%st(0)"
            : : [travel] "m"(rotation.travelBits) : "st", "memory");
    }
    return reply;
}

unsigned VehiclePartDamageBehaviour::Update(const void* matrix) {
    alignas(16) volatile unsigned angles[3];
    return UpdateIncoming(this, matrix, angles);
}

unsigned NFS_THISCALL VehiclePartDamageBehaviour::UpdateEntry(
    VehiclePartDamageBehaviour*, const void*) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
                 "sub $0x18,%%esp\n\tpush %%esi\n\tpush %%edi\n\t"
                 ".cfi_escape 0x10,6,8,0x75,0,0x09,0xf0,0x1a,0x08,0x1c,0x1c\n\t"
                 ".cfi_escape 0x10,7,8,0x75,0,0x09,0xf0,0x1a,0x08,0x20,0x1c\n\t"
                 "mov %%ecx,%%esi\n\tmov 8(%%ebp),%%edi\n\tlea 0x10(%%esp),%%eax\n\t"
                 "sub $4,%%esp\n\tpush %%eax\n\tpush %%edi\n\tpush %%esi\n\tcall %P[body]\n\tadd $16,%%esp\n\t"
                 "pop %%edi\n\tpop %%esi\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
                 ".cfi_def_cfa 4,4\n\t.cfi_restore 6\n\t.cfi_restore 7\n\t.cfi_restore 5\n\tret $4"
        : : [body] "i"(&VehiclePartDamageBehaviour::UpdateIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0073e620, nfs::car::VehiclePartDamageBehaviour::CalcPartRotationEntry);
NFS_DIAGNOSTIC_CODE(0x0073e620, nfs::car::VehiclePartDamageBehaviour::CalcPartRotationEntry);
NFS_BIND_CODE(0x0074c430, nfs::car::VehiclePartDamageBehaviour::UpdateEntry);
NFS_DIAGNOSTIC_CODE(0x0074c430, nfs::car::VehiclePartDamageBehaviour::UpdateEntry);
