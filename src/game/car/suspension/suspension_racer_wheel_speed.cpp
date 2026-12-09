#include "game/car/suspension/suspensionracer.h"
#include "core/hook.h"

namespace nfs::car {
// MatchSpeed borrows the original S+4 for every division. Its raw word is
// separately sampled at 68E5E0 and again at 68E623 before the first FSTPS.
union __attribute__((may_alias)) RacerWheelSpeedArguments {
    volatile float speed;
    volatile unsigned bits;
};
struct __attribute__((may_alias)) RacerWheelSpeedPublication {
    volatile unsigned index;
    volatile unsigned bits;
};
static_assert(sizeof(RacerWheelSpeedArguments) == 4);
static_assert(offsetof(RacerWheelSpeedPublication, bits) == 4);
static_assert(sizeof(RacerWheelSpeedPublication) == 8);

namespace {
// A write view of the proven SuspensionRacer::Tire speed state. No new base
// ownership or layout is inferred from the neighboring suspension families.
struct __attribute__((may_alias)) WheelSpeedChannel {
    unsigned char unk_0[0xc4];
    volatile float radius;
    volatile unsigned speedC8, speedCC;
    volatile float angularSpeed;
    unsigned char unk_d4[0x1c];
    volatile unsigned stateF0, stateF4;
    unsigned char unk_f8[4];
    volatile unsigned matchedSpeedBits;
    unsigned char unk_100[8];
    volatile unsigned state108;
    unsigned char unk_10c[4];
    volatile unsigned scaleBits;
    unsigned char unk_114[0x1c];
    volatile unsigned state130;
    volatile unsigned char state134;
};
static_assert(offsetof(WheelSpeedChannel, radius) == 0xc4);
static_assert(offsetof(WheelSpeedChannel, speedC8) == 0xc8);
static_assert(offsetof(WheelSpeedChannel, speedCC) == 0xcc);
static_assert(offsetof(WheelSpeedChannel, angularSpeed) == 0xd0);
static_assert(offsetof(WheelSpeedChannel, stateF0) == 0xf0);
static_assert(offsetof(WheelSpeedChannel, stateF4) == 0xf4);
static_assert(offsetof(WheelSpeedChannel, matchedSpeedBits) == 0xfc);
static_assert(offsetof(WheelSpeedChannel, state108) == 0x108);
static_assert(offsetof(WheelSpeedChannel, scaleBits) == 0x110);
static_assert(offsetof(WheelSpeedChannel, state130) == 0x130);
static_assert(offsetof(WheelSpeedChannel, state134) == 0x134);

inline __attribute__((always_inline)) long double
AngularSpeed(const RacerWheelSpeedArguments& input, WheelSpeedChannel& wheel) {
    long double result;
    // Native FLDS/FDIV retains the quotient until after the reset words.
    asm volatile("flds %1\n\tfdivs %2"
                 : "=t"(result) : "m"(input.speed), "m"(wheel.radius) : "memory");
    return result;
}
inline __attribute__((always_inline)) void
PublishAngularSpeed(WheelSpeedChannel& wheel, long double value) {
    asm volatile("fstps %0" : "=m"(wheel.angularSpeed)
                 : "t"(value) : "st", "memory");
}
inline __attribute__((always_inline)) void ClearMatchedWheel(WheelSpeedChannel& wheel) {
    wheel.state134 = 0;
    wheel.stateF0 = 0;
    wheel.state108 = 0;
    wheel.stateF4 = 0;
    wheel.speedC8 = 0;
    wheel.speedCC = 0;
    wheel.state130 = 0;
}
inline __attribute__((always_inline)) void
MatchFollowingWheel(WheelSpeedChannel& wheel, RacerWheelSpeedArguments& input,
                    unsigned heldSpeedBits) {
    const long double angularSpeed = AngularSpeed(input, wheel);
    wheel.matchedSpeedBits = heldSpeedBits;
    wheel.scaleBits = 0x3f800000u;
    ClearMatchedWheel(wheel);
    PublishAngularSpeed(wheel, angularSpeed);
}
WheelSpeedChannel& Channel(void* wheel) {
    return *static_cast<WheelSpeedChannel*>(wheel);
}
SuspensionRacer& FromSuspensionPart(void* part) {
    return *reinterpret_cast<SuspensionRacer*>(static_cast<unsigned char*>(part) - 0x4c);
}
__attribute__((force_align_arg_pointer)) unsigned
MatchIncoming(void* part, RacerWheelSpeedArguments* input) {
    return FromSuspensionPart(part).MatchWheelSpeeds(*input);
}
__attribute__((force_align_arg_pointer)) unsigned
PublishIncoming(void* part, RacerWheelSpeedPublication* input) {
    return FromSuspensionPart(part).PublishWheelAngularSpeed(*input);
}
}  // namespace

unsigned SuspensionRacer::MatchWheelSpeeds(RacerWheelSpeedArguments& input) {
    // The first raw publication precedes the reset words. The later raw
    // publications use a second snapshot taken after those writes, before
    // the first FSTPS; every division still samples the float home anew.
    WheelSpeedChannel& first = Channel(wheels[0]);
    const long double firstAngularSpeed = AngularSpeed(input, first);
    const unsigned firstSpeedBits = input.bits;
    first.matchedSpeedBits = firstSpeedBits;
    ClearMatchedWheel(first);
    first.scaleBits = 0x3f800000u;
    const unsigned heldSpeedBits = input.bits;
    PublishAngularSpeed(first, firstAngularSpeed);

    MatchFollowingWheel(Channel(wheels[1]), input, heldSpeedBits);
    MatchFollowingWheel(Channel(wheels[2]), input, heldSpeedBits);
    MatchFollowingWheel(Channel(wheels[3]), input, heldSpeedBits);

    ResetWheelMatchState();
    return 0;  // Native leaves the reset word in full EAX.
}
void SuspensionRacer::ResetWheelMatchState() {
    // Native offsets C8/C0/C4/CC/B8/BC are relative to ISuspension at +4C.
    unk_114 = 0x3f800000u;
    unk_10c = 0;
    unk_110 = 0;
    unk_118 = 0;
    unk_104 = 0;
    unk_108 = 0;
}
unsigned SuspensionRacer::PublishWheelAngularSpeed(RacerWheelSpeedPublication& input) {
    const unsigned index = input.index;
    WheelSpeedChannel* heldWheel = static_cast<WheelSpeedChannel*>(wheels[index]);
    asm volatile("" : "+r"(heldWheel) : : "memory");
    // Preserve the late original S+8 read after selecting the held wheel.
    const unsigned bits = input.bits;
    using AliasWord = unsigned __attribute__((may_alias));
    *reinterpret_cast<volatile AliasWord*>(&heldWheel->angularSpeed) = bits;
    return index;  // Preserve native physical EAX; no float transport.
}

__attribute__((naked)) unsigned NFS_THISCALL
SuspensionRacer::MatchWheelSpeedsEntry(void*, float) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&MatchIncoming) : "memory");
}
__attribute__((naked)) unsigned NFS_THISCALL
SuspensionRacer::PublishWheelAngularSpeedEntry(void*, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&PublishIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068E5D0, nfs::car::SuspensionRacer::MatchWheelSpeedsEntry);
NFS_DIAGNOSTIC_CODE(0x0068E5D0, nfs::car::SuspensionRacer::MatchWheelSpeedsEntry);
NFS_BIND_CODE(0x006A9570, nfs::car::SuspensionRacer::PublishWheelAngularSpeedEntry);
NFS_DIAGNOSTIC_CODE(0x006A9570, nfs::car::SuspensionRacer::PublishWheelAngularSpeedEntry);
