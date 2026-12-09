#pragma once

#include "core/original.h"

#include "game/race/database/race_bin.h"
#include "game/race/parameters/race_parameters.h"

#include <cstddef>

namespace nfs::race {
struct GameplayActivity;

// Shared with profile serialization. Values at +8 retain their event-specific
// integer/float encoding; loading a score must never convert that word.
struct __attribute__((may_alias)) RaceScore {
    unsigned eventHash;
    unsigned flags;
    unsigned valueBits;
    unsigned short firstCounter;
    unsigned short secondCounter;
};
static_assert(sizeof(RaceScore) == 0x10);
static_assert(offsetof(RaceScore, valueBits) == 8);
static_assert(offsetof(RaceScore, firstCounter) == 0xc);

// The 64-byte allocation at CreateRaceDatabase owns the race arrays and
// profile scores. Attribute-backed races and custom races share a read prefix.
struct __attribute__((may_alias)) RaceDatabase {
    static RaceParameters* NFS_THISCALL ReadStartupRace(const RaceDatabase*) __attribute__((noipa));
    static unsigned NFS_THISCALL ReadBinCount(const RaceDatabase*) __attribute__((noipa));
    unsigned raceCount;
    unsigned customRaceCount;
    PackedRaceRecord* packedRaces;
    RaceParameters* races;
    RaceParameters* customRaces[4];
    unsigned binCount;
    RaceBin* bins;
    attrib::Class* binClass;
    RaceParameters* currentRace;
    int currentRaceMode;
    unsigned unk_34;
    unsigned unk_38;
    RaceScore* scores;

    static RaceDatabase* Current();
    static RaceDatabase* Construct(void* storage);
    void InitializeRaces();
    void AllocateScores();
    void ResetScores();
    void LoadScores(const unsigned* records, unsigned count);
    RaceScore* FindOrClaimScore(unsigned eventHash);
    static RaceScore* NFS_THISCALL ClearScoreFlag2(
        RaceDatabase* database, unsigned eventHash)
        __attribute__((force_align_arg_pointer));
    RaceParameters* FindByEventHash(unsigned eventHash);
    RaceParameters* FindByCollectionKey(unsigned key) const;
    RaceParameters* FindForActivity(const GameplayActivity* activity) const;
    RaceBin* FindBin(unsigned number) const;
    int LoadBinProgress(const unsigned char* block);
    unsigned CollectBins(RaceBin* output);
    unsigned InitializeBins();
    void RefreshBins();
    // Vault ownership is the raw key stored at RaceParameters +0x0c.
    static void NFS_THISCALL LoadVaultAttributes(RaceDatabase* database, unsigned vaultKey);
    static void NFS_THISCALL __attribute__((naked, noipa))
        ReleaseVaultAttributes(RaceDatabase* database, unsigned vaultKey);
    static void SuspendActiveBinActivities();
    const char* NextDDayRace();
    static RaceParameters* CreateCustomRace(RaceDatabase* database,
                                            RaceParameters* source);
    void RemoveCustomRace(void* race);
    static void RetireCustomRace(RaceDatabase* database, void* race);
    void Unload();
    void ReleaseRaces();
    void ReleaseBins();
    static void NFS_THISCALL UnloadEntry(void* self);
    void ClearCurrentRace();
    void SelectCurrentRace(RaceParameters* race, int mode);

private:
    static void __attribute__((noipa, force_align_arg_pointer))
        ReleaseVaultAttributesFromKey(RaceDatabase*, const volatile unsigned*);
    RaceParameters* Entry(unsigned index, unsigned inlineCount,
                          unsigned byteOffset) const;
    RaceParameters*& CustomSlot(unsigned index);
};
static_assert(sizeof(RaceDatabase) == 0x40);
static_assert(offsetof(RaceDatabase, raceCount) == 0);
static_assert(offsetof(RaceDatabase, customRaceCount) == 4);
static_assert(offsetof(RaceDatabase, packedRaces) == 8);
static_assert(offsetof(RaceDatabase, races) == 0xc);
static_assert(offsetof(RaceDatabase, customRaces) == 0x10);
static_assert(offsetof(RaceDatabase, binCount) == 0x20);
static_assert(offsetof(RaceDatabase, bins) == 0x24);
static_assert(offsetof(RaceDatabase, binClass) == 0x28);
static_assert(offsetof(RaceDatabase, currentRace) == 0x2c);
static_assert(offsetof(RaceDatabase, currentRaceMode) == 0x30);
static_assert(offsetof(RaceDatabase, scores) == 0x3c);
}  // namespace nfs::race
