#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai::spawn {
// These views borrow the original outgoing words; callbacks may change them.
struct __attribute__((may_alias)) RangeArguments {
    volatile unsigned minimumWord;
    volatile float maximum;
};
struct __attribute__((may_alias)) OutputArgument { float* volatile point; };
struct __attribute__((may_alias)) RespawnArguments {
    union { const float* volatile point; volatile float squaredDistance; };
    unsigned unusedRadius;
};
struct __attribute__((may_alias)) SegmentArguments {
    union { const short* volatile number; volatile unsigned drawn; };
    unsigned char* volatile lane;
    float* volatile position;
};
struct __attribute__((may_alias)) AdmissionArguments {
    const float* volatile point;
    volatile unsigned measure;
    volatile int first;
    volatile int second;
    union { volatile unsigned bounded; volatile float squaredGap; };
};
#if !defined(__x86_64__)
static_assert(sizeof(RangeArguments) == 8 && sizeof(RespawnArguments) == 8);
static_assert(sizeof(SegmentArguments) == 12 && sizeof(AdmissionArguments) == 20);
static_assert(offsetof(SegmentArguments, position) == 8);
static_assert(offsetof(AdmissionArguments, squaredGap) == 16);

#endif

// Only the accessed slots/fields are named. The rest stays opaque.
struct Vehicle;
struct Driver;
struct Body;
struct PositionSource;
struct TagRecord;
struct VehicleTable {
    void* unk_00;
    Driver* (NFS_THISCALL* ReadDriver)(Vehicle*);
    void* unk_08[29];
    unsigned (NFS_THISCALL* MatchesSpawn)(Vehicle*);
    void* unk_80[2];
    unsigned (NFS_THISCALL* IsActive)(Vehicle*);
    void* unk_8c[8];
    Body* (NFS_THISCALL* ReadBody)(Vehicle*);
};
struct Vehicle { const VehicleTable* table; };
struct DriverTable {
    void* unk_00[21];
    PositionSource* (NFS_THISCALL* ReadTarget)(Driver*);
};
struct Driver { const DriverTable* table; };
struct BodyTable {
    void* unk_00[18];
    TagRecord* (NFS_THISCALL* ReadRecord)(Body*);
};
struct Body { const BodyTable* table; };
struct PositionTable {
    void* unk_00[8];
    const float* (NFS_THISCALL* ReadPosition)(PositionSource*);
};
struct PositionSource { const PositionTable* table; };
struct __attribute__((may_alias)) TagRecord {
    unsigned char unk_00[0x78];
    volatile int kind;
    unsigned char unk_7c[0x10];
    volatile signed char second;
    unsigned char unk_8d[0x234];
    volatile signed char first;
    unsigned char unk_2c2;
    volatile signed char alternateFirst;
};
#if !defined(__x86_64__)
static_assert(offsetof(VehicleTable, MatchesSpawn) == 0x7c);
static_assert(offsetof(VehicleTable, IsActive) == 0x88);
static_assert(offsetof(VehicleTable, ReadBody) == 0xac);
#endif
static_assert(offsetof(TagRecord, second) == 0x8c);
static_assert(offsetof(TagRecord, first) == 0x2c1);
static_assert(offsetof(TagRecord, alternateFirst) == 0x2c3);
}

namespace nfs::ai {
// The complete 0C owner established by 40B070 and the one-slot table890EC0.
struct __attribute__((may_alias)) AISpawnManager {
    void* table;
    volatile float minimumDistance;
    volatile float maximumDistance;

    AISpawnManager* Initialize(spawn::RangeArguments&);
    void Destroy();
    AISpawnManager* Delete(unsigned flags);
    static unsigned ReadBasePosition(spawn::OutputArgument&);
    static unsigned ReadBaseForward(spawn::OutputArgument&);
    static unsigned PickSegmentPoint(spawn::SegmentArguments&);
    unsigned RespawnAvailable(spawn::RespawnArguments&);
    unsigned CheckPosition(spawn::AdmissionArguments&);

private:
    enum class RespawnDecision : unsigned { Reject, Allow, CheckFacing };
    struct RespawnStep;
    struct AdmissionStep;
    void MeasureRespawnDistance(RespawnStep&);
    static unsigned CheckRespawnFacing(RespawnStep&);
    void CheckDistanceBounds(AdmissionStep&);
    static unsigned ProbeRoad(AdmissionStep&);
    static spawn::TagRecord* ReadVehicleRecord(spawn::Vehicle*, spawn::Driver*&);
    static const float* ReadVehiclePosition(spawn::Driver*);
    static unsigned MeasureVehicleGap(spawn::AdmissionArguments&, const float*);
    static const volatile float* SelectGapThreshold(spawn::AdmissionArguments&,
        spawn::Vehicle*, spawn::TagRecord*, unsigned& rawReply);
};
#if !defined(__x86_64__)
static_assert(sizeof(AISpawnManager) == 0xc);
static_assert(offsetof(AISpawnManager, minimumDistance) == 4);
static_assert(offsetof(AISpawnManager, maximumDistance) == 8);

#endif

AISpawnManager* NFS_THISCALL AISpawnManager_AISpawnManager(void*, unsigned, unsigned);
void NFS_THISCALL DestroySpawnManager_40b0c0(void*);
AISpawnManager* NFS_THISCALL DeleteSpawnManager_419e00(void*, unsigned);
unsigned NFS_STDCALL SpawnBasePosition_40b0d0(float*);
unsigned NFS_STDCALL SpawnBaseForward_40b140(float*);
unsigned NFS_THISCALL RespawnAvailable_419e20(void*, const float*, unsigned);
unsigned NFS_THISCALL SpawnPointOnSegment_419f40(void*, const short*, unsigned char*, float*);
unsigned NFS_THISCALL AISpawnManager_CheckSpawnPosition(void*, const float*, unsigned,
                                                     int, int, unsigned);
}
