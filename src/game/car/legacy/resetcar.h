#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// ResetCar, as its methods read it. Offsets are from the bodies at
// 0x006947D0, 0x006948B0, 0x006A41E0, 0x006A44F0, 0x006A4580, 0x006A45C0,
// 0x006A45F0, 0x006A46F0, 0x006B06D0, 0x006B07C0, 0x006B0890, 0x006B08C0; the
// complete size 0xF8 is proven by Delete6B06A0.
// +0x5C is from 0x006A45C0.
struct __attribute__((may_alias)) ResetCar {
    // The task step travels as raw F32 bits through the native task packet.
    void TrackState(unsigned stepBits);
    unsigned CheckTerrain(unsigned needed);
    unsigned CanRecord();
    unsigned ShouldReset();
    unsigned CheckZone(unsigned kind);
    unsigned Check(unsigned stepBits);
    unsigned OnTask(unsigned task, unsigned stepBits);
    unsigned Reset(unsigned heldFlags);
    unsigned HasHistory();
    void ClearHistory();
    unsigned SetResetPosition(const unsigned* position, const unsigned* direction);
    unsigned ClearResetState(unsigned incomingReply);
    static ResetCar* Construct(void* storage, void* description);

    static ResetCar* NFS_THISCALL ConstructEntry(void*, void*) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL CheckTerrainEntry(ResetCar*, unsigned) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL TrackStateEntry(ResetCar*, unsigned) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL CanRecordEntry(ResetCar*) __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL ShouldResetEntry(ResetCar*) __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL CheckZoneEntry(ResetCar*, unsigned) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL CheckEntry(ResetCar*, unsigned) __attribute__((noipa, force_align_arg_pointer));
    // The task and reset interfaces are owner+8 and owner+0x4c.
    static unsigned NFS_THISCALL OnTaskEntry(void*, unsigned, unsigned) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL ResetEntry(void*, unsigned) __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL HasHistoryEntry(void*) __attribute__((noipa, force_align_arg_pointer));
    static void NFS_THISCALL ClearHistoryEntry(void*) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL SetResetPositionEntry(void*, const unsigned*, const unsigned*) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL ClearResetStateEntry(ResetCar*) __attribute__((naked, noipa));

    bool ResetToPose(const unsigned* where, unsigned second, unsigned char quick);
    static bool NFS_THISCALL ResetToPoseEntry(void*, const unsigned* where,
                                             unsigned second, unsigned char quick);

    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void*, const void* message);

    void Destroy();
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned);

    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    int field_c;
    int field_10;
    int field_14;
    unsigned char pad_18[0xd];
    unsigned char field_25;
    unsigned char pad_26[7];
    volatile unsigned char taskDisabled;  // +0x2d, task face +0x25
    unsigned char pad_2e[6];
    union { void* field_34; void* volatile behaviorOwner; };
    unsigned char pad_38[0x10];
    void* field_48;
    volatile unsigned resetTable;
    void* volatile resetRegistry;
    volatile unsigned stalledTimeBits;
    volatile int historyCount;
    union { int field_5c; volatile int historyIndex; };
    volatile int historyCapacity;
    unsigned char pad_64[4];
    struct __attribute__((may_alias)) HistoryRecord { unsigned words[8]; };
    HistoryRecord history[4];
    union { void* field_e8; void* volatile binding4039c0; };
    union { unsigned char pad_ec[0x4]; void* volatile binding404040; };
    union { void* field_f0; void* volatile binding4039e0; };
    void* field_f4;

private:
    struct Construction;
    struct TerrainOperation;
    static ResetCar* ConstructIncoming(ResetCar*, volatile unsigned*) __attribute__((noipa));
    static unsigned TerrainIncoming(ResetCar*, const volatile unsigned*) __attribute__((noipa));
    static unsigned TrackIncoming(ResetCar*, const volatile unsigned*) __attribute__((noipa));
    static unsigned ZoneIncoming(ResetCar*, const volatile unsigned*) __attribute__((noipa));
    static unsigned TaskIncoming(ResetCar*, const volatile unsigned*) __attribute__((noipa));
    static unsigned SetPositionIncoming(ResetCar*, const volatile unsigned*) __attribute__((noipa));
    unsigned AppendHistory(HistoryRecord&, unsigned flagMode, unsigned index);
    static unsigned ClearStateIncoming(ResetCar*, unsigned) __attribute__((noipa));
    struct ResetPoseOperation {
        const unsigned* where;
        unsigned second;
        unsigned char quick;
        unsigned priorPosition[3];
    };
    void CaptureResetOrigin(ResetPoseOperation& operation);
    bool AcceptResetPose(const ResetPoseOperation& operation);
    void PublishResetEvent(const ResetPoseOperation& operation);
    void CompleteResetPose(unsigned char quick);

    static void RefreshBehaviorBindingsOwned(ResetCar*, const void* heldMessage);
    void RefreshPrimaryBindings();
    static void* DeleteIncoming(ResetCar*, const volatile unsigned char* originalFlags);
};

static_assert(offsetof(ResetCar, field_0) == 0x0);
static_assert(offsetof(ResetCar, field_8) == 0x8);
static_assert(offsetof(ResetCar, field_c) == 0xc);
static_assert(offsetof(ResetCar, field_10) == 0x10);
static_assert(offsetof(ResetCar, field_14) == 0x14);
static_assert(offsetof(ResetCar, field_25) == 0x25);
static_assert(offsetof(ResetCar, field_34) == 0x34);
static_assert(offsetof(ResetCar, behaviorOwner) == 0x34);
static_assert(offsetof(ResetCar, field_48) == 0x48);
static_assert(offsetof(ResetCar, field_5c) == 0x5c);
static_assert(offsetof(ResetCar, taskDisabled) == 0x2d);
static_assert(offsetof(ResetCar, resetTable) == 0x4c);
static_assert(offsetof(ResetCar, stalledTimeBits) == 0x54);
static_assert(offsetof(ResetCar, historyCount) == 0x58);
static_assert(offsetof(ResetCar, historyCapacity) == 0x60);
static_assert(offsetof(ResetCar, history) == 0x68);
static_assert(sizeof(ResetCar::HistoryRecord) == 0x20);
static_assert(offsetof(ResetCar, field_e8) == 0xe8);
static_assert(offsetof(ResetCar, field_f0) == 0xf0);
static_assert(offsetof(ResetCar, field_f4) == 0xf4);

static_assert(offsetof(ResetCar, binding4039c0) == 0xe8);
static_assert(offsetof(ResetCar, binding4039e0) == 0xf0);
static_assert(offsetof(ResetCar, binding404040) == 0xec);
static_assert(sizeof(ResetCar) == 0xf8);

}  // namespace nfs::car
