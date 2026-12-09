#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/sim/clock.h"
#include "game/math/scalar/interval.h"
#include "core/hook.h"
#include "platform/win32/collidewatch.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Accepted targets; their implementations are outside this operation.
namespace nfs::math {
float Dot3(const float*, const float*);
float UMath_LengthSquare(const float*);
float AbsoluteValue(float);
void Subtract3(const float*, const float*, float*);
}

namespace nfs::car {
struct __attribute__((may_alias)) RacerImpactContact {
    float point[4];
    float direction[3];
    volatile unsigned flags;
    float normal[3];
    unsigned char unk_2c[0x20];
    void* volatile otherBody;
    float footprint[3];
    float severity;
    unsigned char unk_60[0xc];
    float relativeSeverity;
};
// The native S+4 starts as a contact pointer, becomes the severity scratch,
// and finally holds the across-axis pointer. Keep the genuine incoming word.
union __attribute__((may_alias)) RacerImpactArguments {
    RacerImpactContact* volatile contact;
    const float* volatile axis;
    volatile unsigned bits;
    volatile float value;
};
struct RacerImpactFrame {
    SuspensionRacer* owner;
    RacerImpactContact* contact;
    RacerImpactArguments* arguments;
    const float* along;
};
static_assert(offsetof(RacerImpactContact, flags) == 0x1c);
static_assert(offsetof(RacerImpactContact, normal) == 0x20);
static_assert(offsetof(RacerImpactContact, otherBody) == 0x4c);
static_assert(offsetof(RacerImpactContact, footprint) == 0x50);
static_assert(offsetof(RacerImpactContact, severity) == 0x5c);
static_assert(offsetof(RacerImpactContact, relativeSeverity) == 0x6c);
static_assert(sizeof(RacerImpactArguments) == 4);

namespace {
using AliasWord = unsigned __attribute__((may_alias));
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
unsigned RawWord(const volatile float& value) {
    return *reinterpret_cast<const volatile AliasWord*>(&value);
}
void PublishWord(volatile unsigned& destination, unsigned value) {
    destination = value;
    asm volatile("" : : : "memory");
}

// These private transport fronts consume the accepted targets' physical ST0
// replies before a C++ float-result conversion. Only this caller's native
// wide/F32 boundary is being implemented, not a second provider algorithm.
__attribute__((naked, noinline)) long double RampReply(unsigned) {
    asm volatile("pushl $0x42200000\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl $0x41200000\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $12, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret"
                 : : "i"(&nfs::math::InverseLerp_401ae0) : "memory");
}
__attribute__((naked, noinline)) long double DotReply(const float*, const float*) {
    asm volatile("subl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $12, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret"
                 : : "i"(&nfs::math::Dot3) : "memory");
}
__attribute__((naked, noinline)) long double LengthReply(const float*) {
    asm volatile("subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
                 "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $12, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret"
                 : : "i"(&nfs::math::UMath_LengthSquare) : "memory");
}
__attribute__((naked, noinline)) long double AbsoluteReply(unsigned) {
    asm volatile("subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
                 "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $12, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret"
                 : : "i"(&nfs::math::AbsoluteValue) : "memory");
}
__attribute__((naked, noinline)) long double ClockReply() {
    asm volatile("subl $12, %%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
                 "call %P0\n\taddl $12, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret"
                 : : "i"(&nfs::sim::SimulationClock::ElapsedSeconds) : "memory");
}

unsigned short Compare(long double value, const volatile float& limit) {
    unsigned short status;
    asm volatile("fcoms %2\n\tfnstsw %%ax"
                 : "=a"(status) : "t"(value), "m"(limit) : "memory");
    return status;
}
bool StrictlyBelow(long double value, const volatile float& limit) {
    const unsigned short status = Compare(value, limit);
    return ((status >> 8) ^ (status >> 10)) & 1u;
}
bool StrictlyAbove(long double value, const volatile float& limit) {
    return (Compare(value, limit) & 0x4100u) == 0;
}
bool AtMostZero(long double value) {
    const unsigned short status = Compare(value, Constant(NFS_AT(sharedFloatZero)));
    return ((status >> 8) ^ (status >> 14)) & 1u;
}
bool IsZero(const volatile float& value) {
    unsigned short status;
    asm volatile("flds %2\n\tflds %1\n\tfucompp\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(value), "m"(Constant(NFS_AT(sharedFloatZero)))
                 : "st", "st(1)", "memory");
    return ((status >> 10) ^ (status >> 14)) & 1u;
}
void StoreWide(volatile float& destination, long double value) {
    asm volatile("fstps %0" : "=m"(destination) : "t"(value) : "st", "memory");
}
void PublishSeverity(volatile float& destination, long double raised,
                     const volatile float& previous) {
    asm volatile("fcoms %2\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\tje 1f\n\t"
                 "fstp %%st(0)\n\tflds %2\n\t1: fstps %0"
                 : "=m"(destination) : "t"(raised), "m"(previous)
                 : "eax", "st", "cc", "memory");
}
bool SmallImpulse(const RacerImpactContact& contact) {
    unsigned short status;
    asm volatile("flds %1\n\tfcoms %2\n\tfnstsw %%ax\n\t"
                 "testb $5, %%ah\n\tjp 1f\n\tfchs\n\t"
                 "1: fcomps %3\n\tfnstsw %%ax"
                 : "=a"(status)
                 : "m"(contact.direction[1]),
                   "m"(Constant(NFS_AT(sharedFloatZero))),
                   "m"(Constant(NFS_AT(earlySharedFloat0p1)))
                 : "st", "cc", "memory");
    return ((status >> 8) ^ (status >> 10)) & 1u;
}
bool ShortNormal(const RacerImpactContact& contact) {
    unsigned short status;
    asm volatile("flds %3\n\tflds %2\n\tflds %1\n\t"
                 "fld %%st(0)\n\tfmul %%st(1), %%st\n\t"
                 "fld %%st(2)\n\tfmul %%st(3), %%st\n\tfaddp\n\t"
                 "fld %%st(3)\n\tfmul %%st(4), %%st\n\tfaddp\n\t"
                 "fcomps %4\n\tfstp %%st(0)\n\tfnstsw %%ax\n\t"
                 "fstp %%st(0)\n\tfstp %%st(0)"
                 : "=a"(status)
                 : "m"(contact.normal[0]), "m"(contact.normal[1]),
                   "m"(contact.normal[2]), "m"(Constant(NFS_AT(rdata_008AB690)))
                 : "st", "st(1)", "st(2)", "st(3)", "st(4)", "memory");
    return ((status >> 8) ^ (status >> 10)) & 1u;
}
void ProjectAlong(float* offset, const float* along, volatile float& result) {
    // Native evaluates Z*Zaxis + Y*Yaxis, then X*Xaxis, and rounds once.
    asm volatile("flds %3\n\tfmuls %6\n\tflds %2\n\tfmuls %5\n\t"
                 "faddp\n\tflds %1\n\tfmuls %4\n\tfaddp\n\tfstps %0"
                 : "=m"(result)
                 : "m"(offset[0]), "m"(offset[1]), "m"(offset[2]),
                   "m"(along[0]), "m"(along[1]), "m"(along[2])
                 : "st", "st(1)", "memory");
}
void PublishSide(volatile float& destination, long double side) {
    asm volatile("fcoms %2\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\tjne 1f\n\t"
                 "flds %3\n\tjmp 2f\n\t1: flds %4\n\t"
                 "2: fsub %%st(1), %%st\n\tfstps %0\n\tfstp %%st(0)"
                 : "=m"(destination) : "t"(side),
                   "m"(Constant(NFS_AT(sharedFloatZero))),
                   "m"(Constant(NFS_AT(sharedUnitAndBaseInterface))),
                   "m"(Constant(NFS_AT(sharedVehicleAndMathNegativeOne)))
                 : "eax", "st", "st(1)", "cc", "memory");
}

struct __attribute__((may_alias)) ImpactOwner {
    unsigned char unk_00[8];
    void* volatile body;
};
struct ImpactWheel;
struct ImpactWheelTable {
    void* unk_00[0x98 / 4];
    const float* NFS_THISCALL (*along)(ImpactWheel*);
    const float* NFS_THISCALL (*across)(ImpactWheel*);
};
struct __attribute__((may_alias)) ImpactWheel { ImpactWheelTable* volatile table; };
struct ImpactChassis;
struct ImpactChassisTable {
    void* unk_00[8];
    const float* NFS_THISCALL (*position)(ImpactChassis*);
    void* unk_24[9];
    const float* NFS_THISCALL (*extent)(ImpactChassis*, const float*);
};
struct __attribute__((may_alias)) ImpactChassis { ImpactChassisTable* volatile table; };
struct ImpactBody;
struct ImpactBodyTable {
    void* unk_00[0x90 / 4];
    long double NFS_THISCALL (*speed)(ImpactBody*);
};
struct __attribute__((may_alias)) ImpactBody { ImpactBodyTable* volatile table; };
static_assert(offsetof(ImpactOwner, body) == 8);
static_assert(offsetof(ImpactWheelTable, along) == 0x98);
static_assert(offsetof(ImpactWheelTable, across) == 0x9c);
static_assert(offsetof(ImpactChassisTable, position) == 0x20);
static_assert(offsetof(ImpactChassisTable, extent) == 0x48);
static_assert(offsetof(ImpactBodyTable, speed) == 0x90);

__attribute__((force_align_arg_pointer, noinline, used))
void ReceiveImpactBorrowed(void* listener, RacerImpactArguments* arguments) {
    auto* owner = reinterpret_cast<SuspensionRacer*>(
        static_cast<unsigned char*>(listener) - 0x90);
    owner->UpdateImpact(*arguments);
}
}  // namespace

void SuspensionRacer::RaiseImpactSeverity(RacerImpactFrame& frame) {
    const unsigned flags = frame.contact->flags;
    const int kind = static_cast<int>(flags << 29) >> 29;
    if (kind != 1 && kind != 2) return;
    PublishWord(frame.arguments->bits, (flags & 8u) ? 0u : RawWord(frame.contact->severity));
    auto* behind = reinterpret_cast<ImpactOwner*>(owner);
    void* const struck = frame.contact->otherBody;
    void* const attached = behind->body;
    if (struck == attached) {
        if (flags & 0x20u) return;
        PublishWord(frame.arguments->bits, RawWord(frame.contact->relativeSeverity));
    }
    if (!StrictlyAbove(frame.arguments->value, Constant(NFS_AT(rdata_008AAC84)))) return;
    const long double raised = RampReply(frame.arguments->bits);
    PublishWord(frame.arguments->bits, RawWord(field_1a4));
    PublishSeverity(impactSeverity, raised, frame.arguments->value);
}

bool SuspensionRacer::PrepareImpactAxes(RacerImpactFrame& frame) {
    if (!SmallImpulse(*frame.contact)) return false;
    auto* wheel = static_cast<ImpactWheel*>(boundInterfaceEC);
    if (wheel == nullptr || !ShortNormal(*frame.contact)) return false;
    frame.along = wheel->table->along(wheel);
    asm volatile("" : "+r"(frame.along) : : "memory");
    wheel = static_cast<ImpactWheel*>(boundInterfaceEC);
    frame.arguments->axis = wheel->table->across(wheel);
    asm volatile("" : : : "memory");
    return true;
}

__attribute__((force_align_arg_pointer))
void SuspensionRacer::MarkSideImpact(RacerImpactFrame& frame) {
    if (!IsZero(wallSteerLeft.value)) return;
    if (!StrictlyBelow(LengthReply(frame.contact->footprint), Constant(NFS_AT(rdata_008AB68C)))) return;
    const float* const normal = frame.contact->direction;
    if (!AtMostZero(DotReply(normal, frame.along))) return;
    float offset[3];
    auto* chassis = static_cast<ImpactChassis*>(boundInterfaceE8);
    nfs::math::Subtract3(frame.contact->point, chassis->table->position(chassis), offset);
    chassis = static_cast<ImpactChassis*>(boundInterfaceE8);
    auto* const extentTable = chassis->table;
    volatile float carried;
    ProjectAlong(offset, frame.along, carried);
    const float* const extent = extentTable->extent(chassis, offset);
    const long double threshold = static_cast<long double>(extent[2]) * Constant(NFS_AT(sharedFloatThreeQuarters));
    if (!StrictlyBelow(threshold, carried)) return;
    PublishSide(wallSteerLeft.value, DotReply(normal, frame.arguments->axis));
}

void SuspensionRacer::MarkReverseImpact(RacerImpactFrame& frame) {
    if (!IsZero(wallSteerRight.value)) return;
    auto* body = static_cast<ImpactBody*>(field_48);
    if (!StrictlyBelow(body->table->speed(body), Constant(NFS_AT(sharedFloatZero)))) return;
    // Native reuses S+4 again: the saved across pointer becomes the rounded
    // side value, which is read fresh after the final extent callback.
    StoreWide(frame.arguments->value, DotReply(frame.contact->direction, frame.arguments->axis));
    if (!StrictlyAbove(AbsoluteReply(frame.arguments->bits), Constant(NFS_AT(sharedVehicleAndMathEpsilon)))) return;
    float offset[3];
    auto* chassis = static_cast<ImpactChassis*>(boundInterfaceE8);
    nfs::math::Subtract3(frame.contact->point, chassis->table->position(chassis), offset);
    chassis = static_cast<ImpactChassis*>(boundInterfaceE8);
    volatile float carried;
    ProjectAlong(offset, frame.along, carried);
    const long double absolute = AbsoluteReply(RawWord(carried));
    // Native holds the fresh table before publishing the rounded magnitude.
    auto* const extentTable = chassis->table;
    volatile float magnitude;
    StoreWide(magnitude, absolute);
    const float* const extent = extentTable->extent(chassis, offset);
    const long double threshold = static_cast<long double>(extent[2]) * Constant(NFS_AT(sharedFloatThreeQuarters));
    if (StrictlyBelow(threshold, magnitude)) PublishWord(wallSteerRight.bits, frame.arguments->bits);
}

__attribute__((force_align_arg_pointer))
void SuspensionRacer::UpdateImpact(RacerImpactArguments& arguments) {
    SuspensionRacer* heldOwner = this;
    RacerImpactContact* heldContact = arguments.contact;
    asm volatile("" : "+r"(heldOwner), "+r"(heldContact) : : "memory");
    RacerImpactFrame frame{heldOwner, heldContact, &arguments, nullptr};
    void* const listener = reinterpret_cast<unsigned char*>(heldOwner) + 0x90;
    nfs::NoteCollidePath(nfs::kPathSuspension);
    if (nfs::CollideWatchOn()) nfs::ReportImpact(listener, heldContact);
    heldOwner->RaiseImpactSeverity(frame);
    if ((heldContact->flags & 7u) == 3u) StoreWide(heldOwner->lastImpactTime.value, ClockReply());
    if ((heldContact->flags & 7u) != 2u || !heldOwner->PrepareImpactAxes(frame)) return;
    heldOwner->MarkSideImpact(frame);
    heldOwner->MarkReverseImpact(frame);
}

__attribute__((naked)) void NFS_THISCALL
SuspensionRacer::CollisionImpactEntry(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&ReceiveImpactBorrowed) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0069E530, nfs::car::SuspensionRacer::CollisionImpactEntry);
NFS_DIAGNOSTIC_CODE(0x0069E530, nfs::car::SuspensionRacer::CollisionImpactEntry);
