#pragma once

#include <cstddef>

namespace nfs::ai {

// Gps, as its methods read it. Offsets are from the bodies at 0x0041A5E0,
// 0x0042C6C0; the size is not known (no constructor read).
struct __attribute__((may_alias)) GpsEngageArguments {
    const volatile unsigned* target;
    unsigned rangeWord;
};
static_assert(sizeof(GpsEngageArguments) == 8);
static_assert(offsetof(GpsEngageArguments, rangeWord) == 4);

struct __attribute__((may_alias)) Gps {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x20];
    unsigned field_2c;
    unsigned char pad_30[0x8];
    unsigned field_38;
    union {
        struct { unsigned char pad_3c[0x10]; unsigned field_4c; unsigned field_50; };
        struct { unsigned char unknown3c[0xc]; volatile unsigned targetWords[3]; };
    };
    union { void* field_54; volatile unsigned taskKeyWord; };
    union {
        struct { unsigned field_58; unsigned field_5c; unsigned field_60; };
        volatile unsigned positionWords[3];
    };
    void* field_64;
    union {
        struct { float field_68; unsigned field_6c; unsigned field_70; };
        volatile unsigned directionWords[3];
    };
    union { unsigned field_74; volatile unsigned guidanceState; };
    unsigned char field_78;
    unsigned char pad_79[0x4f];
    union { unsigned char field_c8; volatile unsigned char hasPath; };
    unsigned char pad_c9[0x27];
    union { unsigned field_f0; volatile unsigned pathPolicyWord; };
    unsigned char pad_f4[0x4];
    union { unsigned field_f8; volatile unsigned pathResetWord; };
    unsigned char pad_fc[0x14];
    union {
        struct { unsigned field_110; unsigned field_114; unsigned field_118; };
        volatile unsigned routePositionWords[3];
    };
    unsigned char pad_11c[0x18];
    union {
        struct { unsigned field_134; unsigned field_138; unsigned field_13c; };
        volatile unsigned routeDirectionWords[3];
    };
    unsigned char pad_140[0x220];
    union { unsigned field_360; volatile unsigned speedWord; };
    union { unsigned char field_364; volatile unsigned char pathFlag; };
    unsigned char pad_365[0x3];
    union { unsigned field_368; volatile unsigned headingWord; };
    union { unsigned field_36c; volatile unsigned unknown36c; volatile unsigned phaseWord; };
    union { unsigned field_370; volatile unsigned rangeWord; };
    union { unsigned field_374; volatile unsigned progressWord; };

    static Gps* Construct(void* storage);
    static void ClearCurrent();
    static void* GetGuidanceInterface();

    void Destroy();
    static Gps* ReleaseStorage(Gps* gps, const volatile unsigned char& flags);

    void PublishArrow(void* view);
    void PublishArrowIncoming(void* volatile* viewCell);

    void UpdateIncoming(volatile unsigned* elapsedWord);
    void Update(unsigned elapsedWord);
    unsigned char OnTaskIncoming(const volatile unsigned* arguments);

    unsigned char Engage(const volatile unsigned* target, unsigned rangeWord);
    unsigned char EngageIncoming(volatile GpsEngageArguments* arguments);
};
static_assert(offsetof(Gps, targetWords) == 0x48);
static_assert(offsetof(Gps, field_0) == 0x0);
static_assert(offsetof(Gps, field_8) == 0x8);
static_assert(offsetof(Gps, field_2c) == 0x2c);
static_assert(offsetof(Gps, field_38) == 0x38);
static_assert(offsetof(Gps, field_4c) == 0x4c);
static_assert(offsetof(Gps, field_50) == 0x50);
static_assert(offsetof(Gps, field_54) == 0x54);
static_assert(offsetof(Gps, field_58) == 0x58);
static_assert(offsetof(Gps, field_5c) == 0x5c);
static_assert(offsetof(Gps, field_60) == 0x60);
static_assert(offsetof(Gps, field_64) == 0x64);
static_assert(offsetof(Gps, field_68) == 0x68);
static_assert(offsetof(Gps, field_6c) == 0x6c);
static_assert(offsetof(Gps, field_70) == 0x70);
static_assert(offsetof(Gps, field_74) == 0x74);
static_assert(offsetof(Gps, field_78) == 0x78);
static_assert(offsetof(Gps, field_c8) == 0xc8);
static_assert(offsetof(Gps, field_f0) == 0xf0);
static_assert(offsetof(Gps, field_f8) == 0xf8);
static_assert(offsetof(Gps, field_110) == 0x110);
static_assert(offsetof(Gps, field_114) == 0x114);
static_assert(offsetof(Gps, field_118) == 0x118);
static_assert(offsetof(Gps, field_134) == 0x134);
static_assert(offsetof(Gps, field_138) == 0x138);
static_assert(offsetof(Gps, field_13c) == 0x13c);
static_assert(offsetof(Gps, field_360) == 0x360);
static_assert(offsetof(Gps, field_364) == 0x364);
static_assert(offsetof(Gps, field_368) == 0x368);
static_assert(offsetof(Gps, headingWord) == 0x368);
static_assert(offsetof(Gps, field_36c) == 0x36c);
static_assert(offsetof(Gps, phaseWord) == 0x36c);
static_assert(offsetof(Gps, field_370) == 0x370);
static_assert(offsetof(Gps, field_374) == 0x374);

}  // namespace nfs::ai
