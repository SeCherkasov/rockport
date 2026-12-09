#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/car/vehicles/pvehicle.h"

#include "core/hook.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>
#include <cstring>

namespace nfs::car {
namespace {
template<class T>
const volatile T& Global(unsigned address) {
    return *reinterpret_cast<const volatile T*>(address);
}

using QueryBody = void* NFS_THISCALL(void*);
using ReadSpeed = long double NFS_THISCALL(void*);
using ReadVelocity = void NFS_THISCALL(void*, float*);
using ReadForward = const void* NFS_THISCALL(void*);

template<class Function>
Function* Slot(void* object, unsigned offset) {
    auto* const table = *static_cast<unsigned char**>(object);
    return *reinterpret_cast<Function**>(table + offset);
}

// Ordered FCOMP is required: FUCOMI has different QNaN exception behavior.
unsigned short Compare32(const volatile float& left,
                         const volatile float& right) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(left), "m"(right) : "st", "memory");
    return status;
}

}  // namespace

// Entry E is the original ESP. These cells occupy [E-20,E), including
// the original saved ESI, speed E-1C, velocity E-18, and forward E-C.
struct PVehicle::HeadingFrame {
    volatile unsigned savedEsi;
    volatile float speed;
    volatile float velocity[3];
    volatile float forward[3];
};

float* PVehicle::ComputeHeadingIncoming(PVehicle* vehicle, void* storage,
                                        volatile unsigned* actualArguments,
                                        volatile unsigned* restoredEsi) {
    static_assert(sizeof(HeadingFrame) == 0x20);
    static_assert(offsetof(HeadingFrame, speed) == 4);
    static_assert(offsetof(HeadingFrame, velocity) == 8);
    static_assert(offsetof(HeadingFrame, forward) == 0x14);
    auto& frame = *static_cast<HeadingFrame*>(storage);
    void* const bodyFace = reinterpret_cast<unsigned char*>(vehicle) + 0x2c;
    void* const body = Slot<QueryBody>(bodyFace, 0x54)(bodyFace);
    frame.speed = static_cast<float>(Slot<ReadSpeed>(body, 0x2c)(body));
    Slot<ReadVelocity>(body, 0x34)(body, const_cast<float*>(frame.velocity));
    const void* const source = Slot<ReadForward>(body, 0x24)(body);

    unsigned short forwardStatus;
    // Native interleaves ordered FP comparison with raw, alias-safe capture.
    asm volatile(
        "flds 4(%1)\n\t"
        "movl (%2), %%ecx\n\t"
        "fcomps %3\n\t"
        "movl 4(%2), %%edx\n\t"
        "movl 8(%2), %%eax\n\t"
        "movl %%eax, 0x1c(%1)\n\t"
        "fnstsw %%ax\n\t"
        "movl %%ecx, 0x14(%1)\n\t"
        "movl %%edx, 0x18(%1)\n\t"
        : "=&a"(forwardStatus)
        : "r"(&frame), "r"(source), "m"(NFS_OBJ(earlySharedFloat0p01))
        : "ecx", "edx", "st", "memory");
    *restoredEsi = frame.savedEsi;  // Native POP ESI precedes normalization.
    if ((forwardStatus & 0x4100u) == 0) {
        auto* const forward = const_cast<float*>(frame.forward);
        ::nfs::math::NormaliseIntoGated(forward, forward);
    }

    long double blend;
    const unsigned short upper = Compare32(frame.speed, NFS_OBJ(sharedUnitAndBaseInterface, .unity));
    if ((upper & 0x0500u) != 0x0100u) {
        blend = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    } else {
        blend = frame.speed;
        if ((Compare32(NFS_OBJ(sharedFloatZero), frame.speed) & 0x4100u) == 0) {
            blend = NFS_OBJ(sharedFloatZero);
        }
    }
    const long double one = static_cast<const volatile float&>(NFS_OBJ(sharedUnitAndBaseInterface, .unity));
    auto* const heading = reinterpret_cast<float*>(actualArguments[0]);
    const long double rest = one - blend;
    long double wideX = static_cast<long double>(frame.velocity[0]) * rest;
    // Complete the native x multiply in wide ST(0) before y/z F32 stores.
    // The register dependency plus memory clobber prevents their scheduling
    // ahead of an invalid-producing x multiply (for example Inf * 0).
    asm volatile("" : "+t"(wideX) : : "memory");
    frame.velocity[1] = static_cast<float>(static_cast<long double>(frame.velocity[1]) * rest);
    frame.velocity[2] = static_cast<float>(static_cast<long double>(frame.velocity[2]) * rest);
    frame.velocity[0] = static_cast<float>(static_cast<long double>(frame.forward[0]) * blend + wideX);
    frame.velocity[1] = static_cast<float>(static_cast<long double>(frame.forward[1]) * blend + frame.velocity[1]);
    frame.velocity[2] = static_cast<float>(static_cast<long double>(frame.forward[2]) * blend + frame.velocity[2]);
    return ::nfs::math::NormaliseIntoGated(const_cast<const float*>(frame.velocity), heading);
}

float* PVehicle::ComputeHeading(float* heading) {
    HeadingFrame frame;
    frame.savedEsi = 0;
    volatile unsigned argument = reinterpret_cast<unsigned>(heading);
    volatile unsigned restoredEsi;
    return ComputeHeadingIncoming(this, &frame, &argument, &restoredEsi);
}

float* NFS_THISCALL PVehicle::BodyVelocityEntry(void*) {
    constexpr unsigned offset = offsetof(PVehicle, bodyVelocity) - 0xacu;
    static_assert(offset == 0x88);
    asm volatile("lea %c0(%%ecx),%%eax\n\tret" :: "i"(offset) : "eax");
}

// Native +AC movement face, TC1/RET4. The private restored-ESI word below
// E-20 holds the value read at native POP timing, independently of later calls.
float* NFS_THISCALL PVehicle::ComputeHeadingEntry(void*, float*) {
    asm volatile(
        "subl $0x30, %%esp\n\t.cfi_adjust_cfa_offset 48\n\t"
        "movl %%esi, 0x10(%%esp)\n\t.cfi_offset 6, -36\n\t"
        "leal 0x10(%%esp), %%eax\n\t"
        "leal 0x34(%%esp), %%edx\n\t"
        "subl $0xac, %%ecx\n\t"
        "pushl %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "movl (%%esp), %%esi\n\t.cfi_restore 6\n\t"
        "addl $0x30, %%esp\n\t.cfi_adjust_cfa_offset -48\n\t"
        "ret $4\n\t"
        : : "i"(&PVehicle::ComputeHeadingIncoming));
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00670700, nfs::car::PVehicle::ComputeHeadingEntry);
NFS_DIAGNOSTIC_CODE(0x00670700, nfs::car::PVehicle::ComputeHeadingEntry);
NFS_BIND_CODE(0x00688250, nfs::car::PVehicle::BodyVelocityEntry);
NFS_DIAGNOSTIC_CODE(0x00688250, nfs::car::PVehicle::BodyVelocityEntry);
