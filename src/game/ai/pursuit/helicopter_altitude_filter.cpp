#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "core/hook.h"

namespace nfs::math {
long double NFS_THISCALL HeliSheetCoordinate_GetElevation(
    void*, const float*, float*, unsigned char*);
}

namespace nfs::ai {

// F = original ESP - 12. Coverage is written over the low byte of the
// original S4 pointer; the position itself has already been held in ESI.
struct __attribute__((may_alias)) AIVehicleHelicopter::FlightInterface::AltitudeFrame {
    volatile unsigned savedESI;
    volatile unsigned pointZ;
    volatile float negatedX;
    volatile unsigned returnAddress;
    union {
        volatile unsigned positionWord;
        volatile unsigned char covered;
    };
};

namespace {
using AliasWord = unsigned __attribute__((may_alias));

// This short FP/reply boundary keeps the provider's ST0 continuously live
// through coverage, non-popping FCOM and final store/discard. On a miss only
// AL is replaced; on a hit FNSTSW replaces AX before AL becomes one. A C++
// bool or a floating result transported separately would lose that reply.
__attribute__((naked, noipa))
unsigned QueryAndClamp(void*, const volatile unsigned*,
                       volatile unsigned char*, float*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\t"
        "push %%edi\n\t.cfi_offset 7,-16\n\t"
        "mov 16(%%ebp),%%edi\n\tmov 20(%%ebp),%%esi\n\t"
        "and $-16,%%esp\n\tsub $4,%%esp\n\t"
        "push %%edi\n\tpush $0\n\tmov 12(%%ebp),%%eax\n\tpush %%eax\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov %%edi,%%edx\n\t"
        "call %P[elevation]\n\t"
        "mov (%%edi),%%al\n\ttest %%al,%%al\n\tje 1f\n\t"
        "fcoms 4(%%esi)\n\tfnstsw %%ax\n\ttest $0x41,%%ah\n\tjne 2f\n\t"
        "fstps 4(%%esi)\n\tjmp 3f\n\t"
        "2: fstp %%st(0)\n\t"
        "3: mov $1,%%al\n\tjmp 4f\n\t"
        "1: fstp %%st(0)\n\txor %%al,%%al\n\t"
        "4: lea -8(%%ebp),%%esp\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [elevation] "i"(&::nfs::math::HeliSheetCoordinate_GetElevation)
        : "memory");
}
}  // namespace

void AIVehicleHelicopter::FlightInterface::PrepareAltitudePoint(
    AltitudeFrame& frame, const float* position) {
    // Z is a raw DWORD capture before loading X through x87. Publish -X
    // first, then the held Z, so overlapping original frame cells agree.
    const unsigned z = *reinterpret_cast<const volatile AliasWord*>(position + 2);
    asm volatile("flds (%[position])\n\tfchs\n\tfstps %[negated]"
                 : [negated] "=m"(frame.negatedX)
                 : [position] "r"(position) : "st", "memory");
    frame.pointZ = z;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned AIVehicleHelicopter::FlightInterface::FilterAltitudeIncoming(
    FlightInterface* self, AltitudeFrame* frame, float* heldPosition) {
    static_assert(offsetof(AltitudeFrame, pointZ) == 4);
    static_assert(offsetof(AltitudeFrame, negatedX) == 8);
    static_assert(offsetof(AltitudeFrame, positionWord) == 16);
    static_assert(offsetof(AltitudeFrame, covered) == 16);
    static_assert(sizeof(AltitudeFrame) == 20);
    self->PrepareAltitudePoint(*frame, heldPosition);
    // The published interface is complete-vehicle+7A4; +4C therefore names
    // the same opaque coordinate as GetHeliSheetCoord at complete+7F0.
    void* const sheet = reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) + 0x4c);
    return QueryAndClamp(sheet, &frame->pointZ, &frame->covered, heldPosition);
}

unsigned AIVehicleHelicopter::FlightInterface::FilterAltitude(float* position) {
    AltitudeFrame frame;
    frame.positionWord = reinterpret_cast<unsigned>(position);
    return FilterAltitudeIncoming(this, &frame, position);
}

__attribute__((naked, noipa)) unsigned NFS_THISCALL
AIVehicleHelicopter::FlightInterface::FilterAltitudeEntry(FlightInterface*, float*) {
    asm volatile(
        "sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\t"
        "mov 16(%%esp),%%esi\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-20\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,20\n\t"
        "and $-16,%%esp\n\tsub $4,%%esp\n\t"
        "push %%esi\n\tlea 4(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
        "call %P[run]\n\tmov %%ebp,%%esp\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,16\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 12\n\t"
        "add $8,%%esp\n\t.cfi_def_cfa_offset 4\n\tret $4\n\t"
        : : [run] "i"(&FlightInterface::FilterAltitudeIncoming) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00409980, nfs::ai::AIVehicleHelicopter::FlightInterface::FilterAltitudeEntry);
NFS_DIAGNOSTIC_CODE(0x00409980, nfs::ai::AIVehicleHelicopter::FlightInterface::FilterAltitudeEntry);
