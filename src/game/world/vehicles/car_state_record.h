#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

// A borrowed ring/staging record: StepRecord75F200 copies 0x1d words per slot.
// Unpack7343C0 and Advance740A30 prove the fields. +10 integrates +20,
// then position integrates +10: velocity and acceleration respectively.
// Raw/float union views retain GNU bit reinterpretation; no lifetime is owned here.
struct __attribute__((may_alias)) CarStateRecord {
    float position[3];
    union { float unk_0c; unsigned unk_0cBits; };
    float velocity[3];
    union { float unk_1c; unsigned unk_1cBits; };
    float acceleration[3];
    union { float unk_2c; unsigned unk_2cBits; };
    float orientation[4];
    float unk_40[4];
    float unk_50[4];
    union { float unk_60; unsigned unk_60Bits; };
    union { unsigned unk_64; float blendRate; };
    union { unsigned unk_68; float blendProgress; };
    union { unsigned stampBits; float time; };
    unsigned char unk_70;
    unsigned char unk_71;
    unsigned char unk_72;
    unsigned char flags;

    static void NFS_THISCALL CaptureFrom(CarStateRecord* record,
        void* simable, float now);
    static void NFS_THISCALL ExportAxisZ(CarStateRecord* record, void* receiver);

    static void NFS_THISCALL Initialize(CarStateRecord* record);
    static void NFS_THISCALL AdvanceTo(CarStateRecord* record, float target);
    static bool NFS_THISCALL BlendInto(CarStateRecord* source,
        CarStateRecord* destination, float step);

    static unsigned char NFS_THISCALL Decode(CarStateRecord* record,
        unsigned stampBits, void* reader, unsigned flags);

private:
    void CaptureDescription(void* simable);
    void CaptureStatus(void* simable);
    void CaptureMotion(void* simable);
    void PrepareBlendRate(float target);
    void IntegrateStep(float step);
    void BlendComponentsInto(CarStateRecord* destination, float weight);
    void DecodeAcceleration(void* reader, unsigned char mode);
    void DecodeSpin(void* reader, unsigned char mode);
    void DecodePose(void* reader, unsigned char mode);
    void DecodeExtras(void* reader);
};
static_assert(sizeof(CarStateRecord) == 0x74);
static_assert(offsetof(CarStateRecord, position) == 0);
static_assert(offsetof(CarStateRecord, unk_0c) == 0x0c);
static_assert(offsetof(CarStateRecord, unk_0cBits) == 0x0c);
static_assert(offsetof(CarStateRecord, velocity) == 0x10);
static_assert(offsetof(CarStateRecord, unk_1c) == 0x1c);
static_assert(offsetof(CarStateRecord, unk_1cBits) == 0x1c);
static_assert(offsetof(CarStateRecord, acceleration) == 0x20);
static_assert(offsetof(CarStateRecord, unk_2c) == 0x2c);
static_assert(offsetof(CarStateRecord, unk_2cBits) == 0x2c);
static_assert(offsetof(CarStateRecord, orientation) == 0x30);
static_assert(offsetof(CarStateRecord, unk_40) == 0x40);
static_assert(offsetof(CarStateRecord, unk_50) == 0x50);
static_assert(offsetof(CarStateRecord, unk_60) == 0x60);
static_assert(offsetof(CarStateRecord, unk_60Bits) == 0x60);
static_assert(offsetof(CarStateRecord, unk_64) == 0x64);
static_assert(offsetof(CarStateRecord, blendRate) == 0x64);
static_assert(offsetof(CarStateRecord, unk_68) == 0x68);
static_assert(offsetof(CarStateRecord, blendProgress) == 0x68);
static_assert(offsetof(CarStateRecord, stampBits) == 0x6c);
static_assert(offsetof(CarStateRecord, time) == 0x6c);
static_assert(offsetof(CarStateRecord, unk_70) == 0x70);
static_assert(offsetof(CarStateRecord, unk_71) == 0x71);
static_assert(offsetof(CarStateRecord, unk_72) == 0x72);
static_assert(offsetof(CarStateRecord, flags) == 0x73);

} // namespace nfs::world
