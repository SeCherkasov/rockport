#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/car/suspension/wheel.h"

namespace nfs::car {

// Four native tire layouts extend Wheel independently; their state is not shared.
struct __attribute__((may_alias)) SuspensionTraffic_Tire {
    SuspensionTraffic_Tire* ConstructIncoming(const volatile unsigned* originalWords);
    __attribute__((force_align_arg_pointer)) static void* ConstructBorrowed(SuspensionTraffic_Tire*, const volatile unsigned*);
    static void* NFS_THISCALL ConstructEntry(void*, float, int, unsigned, unsigned);

    Wheel wheel;
    float volatile radius;
    unsigned volatile unk_c8;
    unsigned volatile unk_cc;
    unsigned volatile unk_d0;
    unsigned volatile unk_d4;
    unsigned volatile unk_d8;
    unsigned volatile unk_dc;
    unsigned volatile unk_e0;
    unsigned volatile unk_e4;
    unsigned volatile unk_e8;
    int volatile wheelIndex;
    unsigned volatile unk_f0;
    void* volatile tireAttributes;
    void* volatile brakeAttributes;
    unsigned volatile unk_fc;
    int volatile axleIndex;
    unsigned char volatile unk_104;
    unsigned char unk_105[3];
    unsigned volatile unk_108;
private:
    void ResetState();
};
static_assert(offsetof(SuspensionTraffic_Tire, radius) == 0xc4);
static_assert(offsetof(SuspensionTraffic_Tire, unk_c8) == 0xc8);
static_assert(offsetof(SuspensionTraffic_Tire, unk_cc) == 0xcc);
static_assert(offsetof(SuspensionTraffic_Tire, unk_d0) == 0xd0);
static_assert(offsetof(SuspensionTraffic_Tire, unk_d4) == 0xd4);
static_assert(offsetof(SuspensionTraffic_Tire, unk_d8) == 0xd8);
static_assert(offsetof(SuspensionTraffic_Tire, unk_dc) == 0xdc);
static_assert(offsetof(SuspensionTraffic_Tire, unk_e0) == 0xe0);
static_assert(offsetof(SuspensionTraffic_Tire, unk_e4) == 0xe4);
static_assert(offsetof(SuspensionTraffic_Tire, unk_e8) == 0xe8);
static_assert(offsetof(SuspensionTraffic_Tire, wheelIndex) == 0xec);
static_assert(offsetof(SuspensionTraffic_Tire, unk_f0) == 0xf0);
static_assert(offsetof(SuspensionTraffic_Tire, tireAttributes) == 0xf4);
static_assert(offsetof(SuspensionTraffic_Tire, brakeAttributes) == 0xf8);
static_assert(offsetof(SuspensionTraffic_Tire, unk_fc) == 0xfc);
static_assert(offsetof(SuspensionTraffic_Tire, axleIndex) == 0x100);
static_assert(offsetof(SuspensionTraffic_Tire, unk_104) == 0x104);
static_assert(offsetof(SuspensionTraffic_Tire, unk_108) == 0x108);
static_assert(sizeof(SuspensionTraffic_Tire) == 0x10c);

struct __attribute__((may_alias)) SuspensionSimple_Tire {
    void ResetContactState();
    static void* NFS_THISCALL ResetContactEntry(void*);

    SuspensionSimple_Tire* ConstructIncoming(const volatile unsigned* originalWords);
    __attribute__((force_align_arg_pointer)) static void* ConstructBorrowed(SuspensionSimple_Tire*, const volatile unsigned*);
    static void* NFS_THISCALL ConstructEntry(void*, float, int, unsigned, unsigned);

    Wheel wheel;
    float volatile radius;
    unsigned volatile unk_c8;
    unsigned volatile unk_cc;
    unsigned volatile unk_d0;
    unsigned volatile unk_d4;
    unsigned volatile unk_d8;
    unsigned volatile unk_dc;
    unsigned volatile unk_e0;
    unsigned volatile unk_e4;
    unsigned volatile unk_e8;
    unsigned volatile unk_ec;
    int volatile wheelIndex;
    unsigned volatile unk_f4;
    void* volatile tireAttributes;
    void* volatile brakeAttributes;
    unsigned volatile unk_100;
    int volatile axleIndex;
    unsigned volatile unk_108;
    unsigned char volatile unk_10c;
    unsigned char volatile unk_10d;
    unsigned char unk_10e[2];
    unsigned volatile unk_110;
    unsigned volatile unk_114;
    float volatile unk_118;
    float volatile unk_11c;
private:
    void ResetState();
};
static_assert(offsetof(SuspensionSimple_Tire, radius) == 0xc4);
static_assert(offsetof(SuspensionSimple_Tire, unk_c8) == 0xc8);
static_assert(offsetof(SuspensionSimple_Tire, unk_cc) == 0xcc);
static_assert(offsetof(SuspensionSimple_Tire, unk_d0) == 0xd0);
static_assert(offsetof(SuspensionSimple_Tire, unk_d4) == 0xd4);
static_assert(offsetof(SuspensionSimple_Tire, unk_d8) == 0xd8);
static_assert(offsetof(SuspensionSimple_Tire, unk_dc) == 0xdc);
static_assert(offsetof(SuspensionSimple_Tire, unk_e0) == 0xe0);
static_assert(offsetof(SuspensionSimple_Tire, unk_e4) == 0xe4);
static_assert(offsetof(SuspensionSimple_Tire, unk_e8) == 0xe8);
static_assert(offsetof(SuspensionSimple_Tire, unk_ec) == 0xec);
static_assert(offsetof(SuspensionSimple_Tire, wheelIndex) == 0xf0);
static_assert(offsetof(SuspensionSimple_Tire, unk_f4) == 0xf4);
static_assert(offsetof(SuspensionSimple_Tire, tireAttributes) == 0xf8);
static_assert(offsetof(SuspensionSimple_Tire, brakeAttributes) == 0xfc);
static_assert(offsetof(SuspensionSimple_Tire, unk_100) == 0x100);
static_assert(offsetof(SuspensionSimple_Tire, axleIndex) == 0x104);
static_assert(offsetof(SuspensionSimple_Tire, unk_108) == 0x108);
static_assert(offsetof(SuspensionSimple_Tire, unk_10c) == 0x10c);
static_assert(offsetof(SuspensionSimple_Tire, unk_10d) == 0x10d);
static_assert(offsetof(SuspensionSimple_Tire, unk_110) == 0x110);
static_assert(offsetof(SuspensionSimple_Tire, unk_114) == 0x114);
static_assert(offsetof(SuspensionSimple_Tire, unk_118) == 0x118);
static_assert(offsetof(SuspensionSimple_Tire, unk_11c) == 0x11c);
static_assert(sizeof(SuspensionSimple_Tire) == 0x120);

struct __attribute__((may_alias)) SuspensionTrailer_Tire {
    SuspensionTrailer_Tire* ConstructIncoming(const volatile unsigned* originalWords);
    __attribute__((force_align_arg_pointer)) static void* ConstructBorrowed(SuspensionTrailer_Tire*, const volatile unsigned*);
    static void* NFS_THISCALL ConstructEntry(void*, float, int, unsigned, unsigned);

    Wheel wheel;
    float volatile radius;
    unsigned volatile unk_c8;
    unsigned volatile unk_cc;
    unsigned volatile unk_d0;
    unsigned volatile unk_d4;
    unsigned volatile unk_d8;
    unsigned volatile unk_dc;
    unsigned volatile unk_e0;
    unsigned volatile unk_e4;
    unsigned volatile unk_e8;
    int volatile wheelIndex;
    unsigned volatile unk_f0;
    void* volatile tireAttributes;
    void* volatile brakeAttributes;
    int volatile axleIndex;
    unsigned char volatile unk_100;
    unsigned char unk_101[3];
    unsigned volatile unk_104;
    unsigned volatile unk_108;
private:
    void ResetState();
};
static_assert(offsetof(SuspensionTrailer_Tire, radius) == 0xc4);
static_assert(offsetof(SuspensionTrailer_Tire, unk_c8) == 0xc8);
static_assert(offsetof(SuspensionTrailer_Tire, unk_cc) == 0xcc);
static_assert(offsetof(SuspensionTrailer_Tire, unk_d0) == 0xd0);
static_assert(offsetof(SuspensionTrailer_Tire, unk_d4) == 0xd4);
static_assert(offsetof(SuspensionTrailer_Tire, unk_d8) == 0xd8);
static_assert(offsetof(SuspensionTrailer_Tire, unk_dc) == 0xdc);
static_assert(offsetof(SuspensionTrailer_Tire, unk_e0) == 0xe0);
static_assert(offsetof(SuspensionTrailer_Tire, unk_e4) == 0xe4);
static_assert(offsetof(SuspensionTrailer_Tire, unk_e8) == 0xe8);
static_assert(offsetof(SuspensionTrailer_Tire, wheelIndex) == 0xec);
static_assert(offsetof(SuspensionTrailer_Tire, unk_f0) == 0xf0);
static_assert(offsetof(SuspensionTrailer_Tire, tireAttributes) == 0xf4);
static_assert(offsetof(SuspensionTrailer_Tire, brakeAttributes) == 0xf8);
static_assert(offsetof(SuspensionTrailer_Tire, axleIndex) == 0xfc);
static_assert(offsetof(SuspensionTrailer_Tire, unk_100) == 0x100);
static_assert(offsetof(SuspensionTrailer_Tire, unk_104) == 0x104);
static_assert(offsetof(SuspensionTrailer_Tire, unk_108) == 0x108);
static_assert(sizeof(SuspensionTrailer_Tire) == 0x10c);

struct __attribute__((may_alias)) SuspensionSpline_Tire {
    SuspensionSpline_Tire* ConstructIncoming(const volatile unsigned* originalWords);
    __attribute__((force_align_arg_pointer)) static void* ConstructBorrowed(SuspensionSpline_Tire*, const volatile unsigned*);
    static void* NFS_THISCALL ConstructEntry(void*, float);

    Wheel wheel;
    unsigned char volatile unk_c4;
    unsigned char unk_c5[3];
    unsigned volatile unk_c8;
    float volatile radius;
    unsigned volatile unk_d0;
    unsigned volatile unk_d4;
    unsigned volatile unk_d8;
    unsigned volatile unk_dc;
    unsigned volatile unk_e0;
    unsigned volatile unk_e4;
private:
    void ResetState();
};
static_assert(offsetof(SuspensionSpline_Tire, unk_c4) == 0xc4);
static_assert(offsetof(SuspensionSpline_Tire, unk_c8) == 0xc8);
static_assert(offsetof(SuspensionSpline_Tire, radius) == 0xcc);
static_assert(offsetof(SuspensionSpline_Tire, unk_d0) == 0xd0);
static_assert(offsetof(SuspensionSpline_Tire, unk_d4) == 0xd4);
static_assert(offsetof(SuspensionSpline_Tire, unk_d8) == 0xd8);
static_assert(offsetof(SuspensionSpline_Tire, unk_dc) == 0xdc);
static_assert(offsetof(SuspensionSpline_Tire, unk_e0) == 0xe0);
static_assert(offsetof(SuspensionSpline_Tire, unk_e4) == 0xe4);
static_assert(sizeof(SuspensionSpline_Tire) == 0xe8);

}  // namespace nfs::car
