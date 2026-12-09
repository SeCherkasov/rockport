#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/camera/actions/camera_action_motion.h"
#include "game/camera/original_data/interface_tables.h"
#include "game/math/legacy/rawmath.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::array {
struct List_47bdd0;
template <class T> void NFS_THISCALL Unregister(void*);
}  // namespace nfs::array

namespace nfs::camera {
namespace {
const volatile float& Scalar(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

// Hold the event before its actual pointer cell becomes native scratch.
// FLD order and the two F32 rounding points are part of this boundary.
__attribute__((noipa))
unsigned Measure(const CameraActionMotionEvent* held,
                 volatile CameraActionMotionWord& actual) {
    asm volatile("flds 0x28(%[source])\n\tflds 0x24(%[source])\n\tflds 0x20(%[source])\n\t"
                 "fld %%st(0)\n\tfmul %%st(1),%%st\n\t"
                 "fld %%st(2)\n\tfmul %%st(3),%%st\n\tfaddp\n\t"
                 "fld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp\n\t"
                 "fstps %[cell]\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)"
                 : [cell] "=m"(actual) : [source] "r"(held)
                 : "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)");
    const long double root = ::nfs::math::SquareRootRaw(
        __builtin_bit_cast(float, static_cast<unsigned>(actual)));
    const unsigned kind = held->kind;
    // Read the event kind before publishing the rounded root to actual S4.
    asm volatile("fstps %[cell]" : [cell] "=m"(actual)
                 : "t"(root) : "memory", "st");
    return kind;
}

unsigned ThresholdStatus(const volatile CameraActionMotionWord& length,
                         const volatile float& threshold) {
    unsigned reply;
    asm volatile("flds %[length]\n\tfcomps %[threshold]\n\tfnstsw %%ax"
                 : "=a"(reply)
                 : "0"(0u), [length] "m"(length), [threshold] "m"(threshold)
                 : "memory", "st");
    return reply;
}

long double ClampedShare(const volatile CameraActionMotionWord& length,
                         const volatile float& threshold,
                         const volatile float& slope) {
    long double result;
    // TEST AH,05/JNP keeps odd parity (less). Even parity reloads the
    // ceiling for greater, equal and unordered; preserve the x87 status test.
    asm volatile("flds %[length]\n\tfsubs %[threshold]\n\tfmuls %[slope]\n\t"
                 "fcoms %[ceiling]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\t"
                 "jnp 1f\n\tfstp %%st(0)\n\tflds %[ceiling]\n1:"
                 : "=t"(result)
                 : [length] "m"(length), [threshold] "m"(threshold),
                   [slope] "m"(slope), [ceiling] "m"(Scalar(NFS_AT(sharedUnitAndBaseInterface)))
                 : "eax", "cc", "memory");
    return result;
}

template<bool PreviousBeforeGain>
unsigned PublishAmplitude(long double share, volatile float& gain,
                          volatile float& destination,
                          volatile CameraActionMotionWord& actual) {
    unsigned reply;
    if constexpr (PreviousBeforeGain) {
        // Kind1 replaces full EAX with the raw previous value before gain.
        // The final FNSTSW replaces AX only and retains those high16 bits.
        asm volatile("movl %[destination],%%eax\n\tfmuls %[gain]\n\t"
                     "movl %%eax,%[cell]\n\tfcoms %[cell]\n\tfnstsw %%ax\n\t"
                     "testb $0x41,%%ah\n\tjz 1f\n\t"
                     "fstp %%st(0)\n\tflds %[cell]\n1:\tfstps %[destination]"
                     : "=&a"(reply), [cell] "=m"(actual),
                       [destination] "+m"(destination)
                     : "t"(share), [gain] "m"(gain)
                     : "cc", "memory", "st");
    } else {
        asm volatile("fmuls %[gain]\n\tmovl %[destination],%%ecx\n\t"
                     "movl %%ecx,%[cell]\n\tfcoms %[cell]\n\tfnstsw %%ax\n\t"
                     "testb $0x41,%%ah\n\tjz 1f\n\t"
                     "fstp %%st(0)\n\tflds %[cell]\n1:\tfstps %[destination]"
                     : "=&a"(reply), [cell] "=m"(actual),
                       [destination] "+m"(destination)
                     : "0"(0u), "t"(share), [gain] "m"(gain)
                     : "ecx", "cc", "memory", "st");
    }
    return reply;
}

template<bool PreviousBeforeGain>
unsigned AccumulateChannel(volatile CameraActionMotionWord& actual,
                           unsigned thresholdAddress, unsigned slopeAddress,
                           volatile float& gain, volatile float& destination) {
    const unsigned status = ThresholdStatus(actual, Scalar(thresholdAddress));
    if ((status & 0x4100u) != 0) return status;
    const long double share = ClampedShare(actual, Scalar(thresholdAddress),
                                          Scalar(slopeAddress));
    return PublishAmplitude<PreviousBeforeGain>(share, gain, destination, actual);
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned CameraActionMotionState::AccumulateIncoming(
    CameraActionMotionState* self, volatile CameraActionMotionWord* actual) {
    const auto* held = reinterpret_cast<const CameraActionMotionEvent*>(*actual);
    const unsigned kindWord = Measure(held, *actual);
    const unsigned kind = static_cast<unsigned>(static_cast<int>(kindWord << 29) >> 29);
    if (kind == 1u)
        return AccumulateChannel<true>(*actual, NFS_AT(sharedFloat20),
            NFS_AT(earlySharedFloat0p01), self->gain, self->kindOneAmplitude);
    if (kind == 2u)
        return AccumulateChannel<false>(*actual, NFS_AT(rdata_00894820),
            NFS_AT(sharedFloat0p025), self->gain, self->kindTwoAmplitude);
    if (kind == 3u)
        return AccumulateChannel<false>(*actual, NFS_AT(rdata_008945E6, 6),
            NFS_AT(earlySharedFloat0p05), self->gain, self->kindThreeAmplitude);
    // The original performs three DEC EAX operations for unhandled kinds.
    return kind - 3u;
}

unsigned CameraActionMotionState::Accumulate(const CameraActionMotionEvent* event) {
    volatile CameraActionMotionWord actual = reinterpret_cast<unsigned>(event);
    return AccumulateIncoming(this, &actual);
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL CameraActionMotionState::AccumulateEntry(
    CameraActionMotionState*, const CameraActionMotionEvent*) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %c[body]\n\taddl $8,%%esp\n\t"
                 "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $4"
                 : : [body] "i"(&CameraActionMotionState::AccumulateIncoming)
                 : "memory");
}
__attribute__((force_align_arg_pointer))
void NFS_THISCALL CameraActionMotionState::Destroy(CameraActionMotionState* self) {
    static_cast<volatile CameraActionMotionState*>(self)->field_0 = ::nfs::camera::interface_tables::kActionMotion.Address();
    array::Unregister<array::List_47bdd0>(self->unknown04);
}

__attribute__((force_align_arg_pointer))
CameraActionMotionState* NFS_THISCALL CameraActionMotionState::Delete(
    CameraActionMotionState* self, unsigned flags) {
    Destroy(self);
    if ((flags & 1u) != 0u) {
        memory::runtime::Release(self);
    }
    return self;
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x00480fe0, nfs::camera::CameraActionMotionState::Destroy);
NFS_DIAGNOSTIC_CODE(0x00480fe0, nfs::camera::CameraActionMotionState::Destroy);
NFS_BIND_CODE(0x00481010, nfs::camera::CameraActionMotionState::Delete);
NFS_DIAGNOSTIC_CODE(0x00481010, nfs::camera::CameraActionMotionState::Delete);
NFS_BIND_CODE(0x00472460, nfs::camera::CameraActionMotionState::AccumulateEntry);
NFS_DIAGNOSTIC_CODE(0x00472460, nfs::camera::CameraActionMotionState::AccumulateEntry);
