#pragma once

#include "core/original.h"

#include <cstddef>
#include "game/sim/registered_interface.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/ai/vehicles/aivehiclepid.h"

namespace nfs::ai {
struct PerpCollisionArguments;
struct PerpVehicleStateEntry;
struct PerpRacerInfo { unsigned char unk_00[0x18]; volatile float completion; };
static_assert(offsetof(PerpRacerInfo, completion) == 0x18);

// AIPerpVehicle, as its methods read it: the AIVehiclePid (0x758 bytes),
// the three interface parts its constructor 0x0043CFF0 sets up (tables
// 0x00892250 at +0x758, 0x00892244 at +0x760, 0x0089223C at +0x76C) and
// the words after them. Methods reached through those tables are entered
// with `this` at the part; those in the table at +0x4C with `this` at
// +0x4C. The size is not known (the class is only built as a part of its
// heirs); the struct runs to the end of the last word its constructor
// writes. Raw aliases retained below are shared with accepted update/collision.
struct AIPerpVehicle {
    static AIPerpVehicle* NFS_THISCALL Delete(AIPerpVehicle* self, unsigned flags);
    // The owner word remains borrowed: construction reuses it for pending blocks.
    __attribute__((noipa)) static AIPerpVehicle* NFS_THISCALL Construct(AIPerpVehicle*, void* owner);
    void SetRacerInfo(PerpRacerInfo* info);
    void ComputeSkill();
    unsigned RacingState();
    unsigned PursuitState();
    long double RaceCompletion();
    void NFS_THISCALL Update(unsigned elapsedWord);
    void UpdateArgument(volatile unsigned& elapsedWord, volatile unsigned& chargeWord);
    unsigned OnCausedCollision(volatile PerpCollisionArguments& arguments);
    unsigned OnCausedExplosion(void* blast, void* other);

private:
    friend struct PerpVehicleStateEntry;
    struct Construction;
    AIPerpVehicle* Initialize(volatile unsigned& owner);
    static void Build(void*);
    static void Unwind(void*);
    static void ReleaseConstructionStage(void*);
    void BindPerpInterfaces(Construction&, void* owner);
    void InitializePerpState();
    void ComputePursuitSkill(void* status);
    void ComputeAdaptiveSkill();
    void CreatePerpAttributes(Construction&);
    void CreateCatchUpHistory(Construction&);
    unsigned HiddenState(const volatile unsigned& output, unsigned residue);
    bool ReadExplosionTime(void* blast, volatile float& when);
    int SelectExplosionHeat(void* other);
    void ApplyExplosionHeat(int amount);
    struct Collision;
    bool ReadCollision(Collision& collision);
    void ReadCollisionFacing(Collision& collision);
    void HandleVehicleCollision(Collision& collision);
    void HandleCopCollision(Collision& collision);
    void RecordInsuranceClaim(Collision& collision);
    void HandleSmackableCollision(Collision& collision);
    static void ReportSmackableCollision(void* payload);
    static void ReleaseCollisionAttributes(void* payload);
    unsigned PublishCollision(Collision& collision, bool recent);
    struct Tick;
    struct HashPreparation;
    static void PrepareHash(void* payload);
    static void UndoHashPreparation(void* payload);
    void PrepareZoneHashes();
    void UpdateSighting(Tick& tick);
    void ChargeCatchUp(Tick& tick, void* holder);
    void WeighCatchUp(Tick& tick);
    void GatherGroundEvidence(Tick& tick);
    void UpdateAirEvidence(Tick& tick);
    void PostManagerNotice();
    void UpdateZoneEvidence(Tick& tick);

public:
    ::nfs::ai::AIVehiclePid base;
    union { struct { unsigned field_758; void* field_75c; }; sim::RegisteredInterface racerInterface; };
    unsigned field_760;
    union {
        unsigned char pad_764[0x8];
        struct { unsigned unk_764; unsigned collisionNoticeOwner; };
    };
    union { struct { unsigned field_76c; void* field_770; }; sim::RegisteredInterface pursuitInterface; };
    unsigned field_774;
    unsigned char pad_778[0x4];
    unsigned field_77c;
    unsigned field_780;
    unsigned char field_784;
    unsigned char field_785;
    unsigned char field_786;
    unsigned char pad_787;
    volatile float hiddenAmount;
    union { float field_78c; volatile float hiddenDuration; };
    unsigned char field_790;
    unsigned char pad_791[0x7];
    unsigned field_798;
    unsigned field_79c;
    union { void* field_7a0; attrib::CollectionHandle* volatile ownedAttributes; };
    union { unsigned char pad_7a4[4]; PerpRacerInfo* volatile racerInfo; };
    float field_7a8;
    unsigned char pad_7ac[0x4];
    union { void* field_7b0; PidError* volatile catchUpError; };
    union { unsigned char pad_7b4[8]; struct { volatile float phaseJitter; unsigned unk_7b8; }; };
    union { float field_7bc; float lastInsuranceClaim; };
    unsigned char pad_7c0[0x4];
};

static_assert(offsetof(AIPerpVehicle, hiddenAmount) == 0x788);
static_assert(offsetof(AIPerpVehicle, racerInfo) == 0x7a4);
static_assert(offsetof(AIPerpVehicle, phaseJitter) == 0x7b4);
static_assert(offsetof(AIPerpVehicle, field_758) == 0x758);
static_assert(offsetof(AIPerpVehicle, field_75c) == 0x75c);
static_assert(offsetof(AIPerpVehicle, field_760) == 0x760);
static_assert(offsetof(AIPerpVehicle, collisionNoticeOwner) == 0x768);
static_assert(offsetof(AIPerpVehicle, field_76c) == 0x76c);
static_assert(offsetof(AIPerpVehicle, field_770) == 0x770);
static_assert(offsetof(AIPerpVehicle, field_774) == 0x774);
static_assert(offsetof(AIPerpVehicle, field_77c) == 0x77c);
static_assert(offsetof(AIPerpVehicle, field_780) == 0x780);
static_assert(offsetof(AIPerpVehicle, field_784) == 0x784);
static_assert(offsetof(AIPerpVehicle, field_785) == 0x785);
static_assert(offsetof(AIPerpVehicle, field_786) == 0x786);
static_assert(offsetof(AIPerpVehicle, field_78c) == 0x78c);
static_assert(offsetof(AIPerpVehicle, field_790) == 0x790);
static_assert(offsetof(AIPerpVehicle, field_798) == 0x798);
static_assert(offsetof(AIPerpVehicle, field_79c) == 0x79c);
static_assert(offsetof(AIPerpVehicle, field_7a0) == 0x7a0);
static_assert(offsetof(AIPerpVehicle, field_7a8) == 0x7a8);
static_assert(offsetof(AIPerpVehicle, field_7b0) == 0x7b0);
static_assert(offsetof(AIPerpVehicle, field_7bc) == 0x7bc);

}  // namespace nfs::ai
