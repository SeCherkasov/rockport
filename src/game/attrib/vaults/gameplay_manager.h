#pragma once

#include <cstddef>
#include "game/attrib/vaults/gameplay_manager_asm.h"
#include "core/original.h"
#include "game/containers/linked_list.h"
#include "game/containers/word_vector.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/race/events/event_timer.h"

namespace nfs::file { struct BFile; }
namespace nfs::race { struct WorldIcon; struct GameplayObject; }
namespace nfs::attrib {
struct Class;
struct CollectionHandle;
struct GameplayEntryReferences;
struct SavedMilestoneState;
struct MilestoneRecord;
struct SpeedTrapRecord;
class GameplayVault;

// Serialized core stream prefix and its trailing twenty-byte vault descriptors.
// Input records may alias the storage written while a vault table is rebuilt.
struct __attribute__((may_alias)) VaultStreamHeader {
    unsigned unk_00;
    unsigned count;
    unsigned namesOffset;
    unsigned namesBytes;
};
struct __attribute__((may_alias)) VaultDescription {
    unsigned nameOffset;
    unsigned dataBytes;
    unsigned imageBytes;
    unsigned dataOffset;
    unsigned imageOffset;
};
static_assert(sizeof(VaultStreamHeader) == 0x10);
static_assert(sizeof(VaultDescription) == 0x14);
static_assert(offsetof(VaultStreamHeader, count) == 4);
static_assert(offsetof(VaultStreamHeader, namesOffset) == 8);
static_assert(offsetof(VaultStreamHeader, namesBytes) == 0xc);
static_assert(offsetof(VaultDescription, dataOffset) == 0xc);
static_assert(offsetof(VaultDescription, imageOffset) == 0x10);

// CreateManager5fa430 allocates exactly0x2d8 bytes for this runtime owner.
struct GameplayManager {
    static const char* NativeTypeName();
    static unsigned NFS_THISCALL ReadSpeedTrapCount(const GameplayManager*) __attribute__((noipa));
    static unsigned NFS_THISCALL ReadMilestoneCount(const GameplayManager*) __attribute__((noipa));
    static GameplayManager* Current() { return detail::currentGameplayManager; }
    static void DestroyCurrent();
    static GameplayManager* Construct(void* storage, const char* dataPath);
    static void Create(const char* dataPath);
    unsigned NFS_THISCALL SaveGameplayData(void* buffer, unsigned length);
    unsigned NFS_THISCALL LoadGameplayData(void* buffer, unsigned length);
    void Reset();
    void Destroy();
    void AllocateMilestones();
    void ResetMilestones();
    static void LoadMilestones(GameplayManager* manager,
        const MilestoneRecord* source, unsigned count);
    void AllocateSpeedTraps();
    void ResetSpeedTraps();
    static void LoadSpeedTraps(GameplayManager* manager,
        const SpeedTrapRecord* source, unsigned count);
    MilestoneRecord* GetMilestone(unsigned index) const;
    SpeedTrapRecord* GetSpeedTrap(unsigned index) const;
    MilestoneRecord* NextMilestone(MilestoneRecord* cursor,
        unsigned char trackingOnly, unsigned bin) const;
    SpeedTrapRecord* NextSpeedTrap(SpeedTrapRecord* cursor,
        unsigned char enabledOnly, unsigned bin) const;
    MilestoneRecord* FirstMilestone(unsigned char trackingOnly, unsigned bin) const;
    SpeedTrapRecord* FirstSpeedTrap(unsigned char enabledOnly, unsigned bin) const;
    unsigned BeginMilestoneTracking(unsigned bin);
    unsigned EnableSpeedTraps(unsigned bin);
    bool HasActiveSession() const volatile { return field_118 != 0; }
    void ResetMilestoneTracking();
    void NotifyPursuitStarted();
    void LoadMilestoneInfo(const SavedMilestoneState* source, unsigned count);
    unsigned SaveMilestoneInfo(SavedMilestoneState* destination) const;
    void RefreshEntryRefs();
    static void CollectCollectionKeyRefs(GameplayManager* manager,
        GameplayEntryReferences* entry, CollectionHandle* source);
    static void CollectStreamNames(GameplayManager* manager,
        GameplayEntryReferences* entry);
    void MeasureKeyWidth();
    static void QueueMessage(GameplayManager* manager, int id);
    int PushMessagesToInbox();
    void DeliverMessages();
    void ResetTimers();
    void UpdateTimers(float step);
    void LoadTimers(const race::SavedEventTimer* source, unsigned count);
    unsigned SaveTimers(race::SavedEventTimer* destination) const;
    bool SetTimer(const char* name, unsigned periodBits);
    unsigned KillTimer(const char* name);
    void RemoveIcon(unsigned index);
    void RemoveMatchingIcons(unsigned kind);
    void RemoveIconByValue(unsigned value);
    void RemoveAllIcons();
    race::WorldIcon* CreateIcon(unsigned kind, const unsigned* position,
                               unsigned headingBits, unsigned char marked);
    static bool CreateMatchingEventIcon(void* event, unsigned key)
        __attribute__((force_align_arg_pointer));
    bool IsIconVisible(unsigned value) const;
    void UnspawnIcons();
    void SpawnLoadedSectionIcons();
    static void ShowSectionIcons(int section, unsigned char spawn);
    void SpawnSectionIcons(int section);
    void UnspawnSectionIcons(int section);
    void UpdateIconVisibility();
    void RefreshZoneIcons();
    static void RefreshCurrentZoneIcons();
    void RefreshIcons();
    static unsigned NFS_THISCALL RefreshMarkers(GameplayManager* manager)
        __attribute__((noipa, force_align_arg_pointer));
    static void RespawnIcons();
    void RestorePursuitBreakerIcons(int section);
    unsigned ClearStockCars();
    unsigned char GetHasPendingSMS() const;
    static void ReserveStockCar(GameplayManager* manager, const char* name);
    static void* NFS_THISCALL TakeStockCar(GameplayManager* manager, const char* name);
    static void* NFS_THISCALL TakeRandomStockCar(GameplayManager* manager)
        __attribute__((force_align_arg_pointer));
    unsigned PreloadStockCars(void* activity);
    static unsigned NFS_THISCALL PreloadStockCarsEntry(
        GameplayManager* manager, void* activity) __attribute__((naked, noipa));
    unsigned PreloadStockCarTree(race::GameplayObject* node, unsigned forced);
    static unsigned NFS_THISCALL PreloadStockCarTreeEntry(
        GameplayManager* manager, race::GameplayObject* node, unsigned forced)
        __attribute__((naked, noipa));
    void BeginGameplay();
    void PreBeginGameplay();
    static void StartActivities();
    static void NFS_THISCALL StartRaceFromInGame(GameplayManager* manager, unsigned eventHash);
    static bool NFS_THISCALL AreStockCarsStopped(GameplayManager* manager);
    void ServicePendingCharacters();
    void UnspawnUselessCharacters();
    void UnspawnAllCharacters();
    void AddPendingCharacter(void* character);
    void RemovePendingCharacter(void* character);
    static void NFS_THISCALL NotifyWorldService(GameplayManager* manager);
    void NotifyPursuitEnded(int flag);
    static void ReadPursuitInterfaces(void** pursuit, void** statistics);
    void UpdateTriggers();
    void TrackValueEncoded(const char* name, unsigned valueBits);
    void TrackValue(const char* name, float value) {
        TrackValueEncoded(name, __builtin_bit_cast(unsigned, value));
    }
    unsigned LookupEntry(unsigned rawKey) const;
    void RegisterObject(race::GameplayObject* object);
    void UnregisterObject(race::GameplayObject* object);
    static int NFS_THISCALL ReleaseOwnedEntryIfAllowed(
        GameplayManager* manager, void* wanted, void* against);
    static void NFS_THISCALL RemoveOwnedEntry(GameplayManager* manager, void* owner);
    void CompactHeapBlocks();
    void* AllocateStateBlock(unsigned key, unsigned size, bool zeroed);
    void* FindStateBlock(unsigned key);
    void ForgetStateBlock(unsigned key);
    void ClearUnzeroedStateBlocks();
    void ReleaseStateArena();
    void UpdatePursuit();
    static unsigned char CanPlaySMS();
    void RefreshSpeedTrapIcons();
    static void RefreshEngageTriggerIcons();
    void Empty();
    void UpdateEncoded(unsigned stepBits);
    static constexpr unsigned kMaximumBountySpawnPoints = 20;
    void FindBountySpawnPoints();
    static unsigned NFS_THISCALL BountySpawnPointCount(const GameplayManager* manager);
    unsigned AllocateRuntimeBuffers();
    unsigned AllocateRuntimeLookup();
    unsigned ReleaseTransientVaults();
    unsigned PrepareRuntimeStorage();
    void LoadCoreChunk();
    void PreloadTransientVaults(void* source);
    void LoadVault(GameplayVault* vault);
    static void NFS_THISCALL LoadVaultEntry(GameplayManager* manager, GameplayVault* vault);
    void BuildVaultTable(const VaultStreamHeader* source);
    GameplayVault* FindVault(const char* name);

    // Views retain the established public field names at the embedded headers.
    stl::Vector& Words() { return *reinterpret_cast<stl::Vector*>(&vectorAllocator); }
    stl::Tree<stl::Node24::Value>& Tree98() {
        return *reinterpret_cast<stl::Tree<stl::Node24::Value>*>(&treeAllocator_98);
    }
    containers::NodeList& PendingList() {
        return *reinterpret_cast<containers::NodeList*>(&listAllocator);
    }

    unsigned VaultCount() const { return field_20; }
    GameplayVault* VaultAtOffset(unsigned offset) const {
        return reinterpret_cast<GameplayVault*>(reinterpret_cast<unsigned>(field_24) + offset);
    }
    unsigned char* VaultNames() const { return field_28; }
    int TransientPool() const { return field_4c; }
    void* TransientPoolData() const { return field_50; }
    Class* VaultClass() const { return static_cast<Class*>(field_54); }

    // Existing users of this binary record keep their established member names.
    unsigned vtable;
    void* registrationOwner;
    unsigned char interfaceStorage[0x10];
    const char* dataPath;
    file::BFile* inputFile;
    unsigned field_20;
    unsigned char* field_24;
    unsigned char* field_28;
    void* coreData;
    unsigned unk_30;
    void* primaryData;
    GameplayVault* primaryVault;
    unsigned unk_3c;
    void* secondaryData;
    GameplayVault* secondaryVault;
    void* sharedImageData;
    int field_4c;
    void* field_50;
    void* field_54;
    void* field_58;
    unsigned unk_5c;
    unsigned field_60;
    unsigned unk_64;
    void* classTableStorage;
    unsigned field_6c;
    unsigned field_70;
    unsigned field_74;
    void* raceData;
    void* vectorAllocator;
    void** field_80;
    void** field_84;
    void** field_88;
    stl::Tree<stl::Node18::Value> tree_8c;
    void* treeAllocator_98;
    void* field_9c;
    unsigned treeSize_a0;
    unsigned field_a4;
    unsigned char* field_a8;
    unsigned field_ac;
    unsigned char* field_b0;
    unsigned bountySpawnCount;
    unsigned bountySpawnKeys[kMaximumBountySpawnPoints];
    unsigned field_108;
    unsigned field_10c;
    unsigned char field_110;
    unsigned char field_111;
    unsigned char unk_112[2];
    unsigned field_114;
    unsigned char field_118;
    unsigned char pad_119[0x3];
    unsigned field_11c;
    unsigned field_120;
    void* scratchCurrent;
    unsigned field_128;
    stl::Tree<stl::Node18::Value> tree_12c;
    stl::Tree<stl::Node18::Value> tree_138;
    race::EventTimer timers[8];
    unsigned counters[16];
    void* listAllocator;
    void* field_2a8;
    void* field_2ac;
    unsigned unk_2b0;
    unsigned char field_2b4;
    unsigned char field_2b5;
    unsigned char unk_2b6[2];
    unsigned field_2b8;
    unsigned field_2bc;
    unsigned field_2c0;
    void** field_2c4;
    unsigned char field_2c8;
    unsigned char field_2c9;
    unsigned char field_2ca;
    unsigned char field_2cb;
    unsigned char field_2cc;
    unsigned char field_2cd;
    unsigned char field_2ce;
    unsigned char field_2cf;
    unsigned char field_2d0;
    unsigned char pad_2d1[0x3];
    void* field_2d4;

private:
    struct StockCarActivityArguments;
    static unsigned PreloadStockCarsBorrowed(
        GameplayManager* manager, StockCarActivityArguments* arguments)
        __attribute__((noipa, force_align_arg_pointer));
    struct StockCarPreloadArguments;
    static unsigned PreloadStockCarTreeBorrowed(
        GameplayManager* manager, StockCarPreloadArguments* arguments)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(GameplayManager, field_20) == 0x20);
static_assert(offsetof(GameplayManager, field_24) == 0x24);
static_assert(offsetof(GameplayManager, field_28) == 0x28);
static_assert(offsetof(GameplayManager, field_4c) == 0x4c);
static_assert(offsetof(GameplayManager, field_50) == 0x50);
static_assert(offsetof(GameplayManager, field_54) == 0x54);
static_assert(offsetof(GameplayManager, field_58) == 0x58);
static_assert(offsetof(GameplayManager, field_60) == 0x60);
static_assert(offsetof(GameplayManager, field_6c) == 0x6c);
static_assert(offsetof(GameplayManager, field_70) == 0x70);
static_assert(offsetof(GameplayManager, field_74) == 0x74);
static_assert(offsetof(GameplayManager, field_80) == 0x80);
static_assert(offsetof(GameplayManager, field_84) == 0x84);
static_assert(offsetof(GameplayManager, field_88) == 0x88);
static_assert(offsetof(GameplayManager, field_9c) == 0x9c);
static_assert(offsetof(GameplayManager, field_a4) == 0xa4);
static_assert(offsetof(GameplayManager, field_a8) == 0xa8);
static_assert(offsetof(GameplayManager, field_ac) == 0xac);
static_assert(offsetof(GameplayManager, field_b0) == 0xb0);
static_assert(offsetof(GameplayManager, bountySpawnCount) == 0xb4);
static_assert(offsetof(GameplayManager, bountySpawnKeys) == 0xb8);
static_assert(offsetof(GameplayManager, field_108) == 0x108);
static_assert(offsetof(GameplayManager, field_10c) == 0x10c);
static_assert(offsetof(GameplayManager, field_110) == 0x110);
static_assert(offsetof(GameplayManager, field_118) == 0x118);
static_assert(offsetof(GameplayManager, field_11c) == 0x11c);
static_assert(offsetof(GameplayManager, field_120) == 0x120);
static_assert(offsetof(GameplayManager, field_128) == 0x128);
static_assert(offsetof(GameplayManager, field_2a8) == 0x2a8);
static_assert(offsetof(GameplayManager, field_2ac) == 0x2ac);
static_assert(offsetof(GameplayManager, field_2bc) == 0x2bc);
static_assert(offsetof(GameplayManager, field_2c0) == 0x2c0);
static_assert(offsetof(GameplayManager, field_2c4) == 0x2c4);
static_assert(offsetof(GameplayManager, field_2c8) == 0x2c8);
static_assert(offsetof(GameplayManager, field_2c9) == 0x2c9);
static_assert(offsetof(GameplayManager, field_2ca) == 0x2ca);
static_assert(offsetof(GameplayManager, field_2cb) == 0x2cb);
static_assert(offsetof(GameplayManager, field_2cc) == 0x2cc);
static_assert(offsetof(GameplayManager, field_2cd) == 0x2cd);
static_assert(offsetof(GameplayManager, field_2ce) == 0x2ce);
static_assert(offsetof(GameplayManager, field_2cf) == 0x2cf);
static_assert(offsetof(GameplayManager, field_2d0) == 0x2d0);
static_assert(offsetof(GameplayManager, field_2d4) == 0x2d4);

static_assert(sizeof(GameplayManager) == 0x2d8);
static_assert(offsetof(GameplayManager, dataPath) == 0x18);
static_assert(offsetof(GameplayManager, inputFile) == 0x1c);
static_assert(offsetof(GameplayManager, coreData) == 0x2c);
static_assert(offsetof(GameplayManager, primaryData) == 0x34);
static_assert(offsetof(GameplayManager, primaryVault) == 0x38);
static_assert(offsetof(GameplayManager, secondaryData) == 0x40);
static_assert(offsetof(GameplayManager, secondaryVault) == 0x44);
static_assert(offsetof(GameplayManager, sharedImageData) == 0x48);
static_assert(offsetof(GameplayManager, classTableStorage) == 0x68);

static_assert(offsetof(GameplayManager, vtable) == 0);
static_assert(offsetof(GameplayManager, registrationOwner) == 4);
static_assert(offsetof(GameplayManager, interfaceStorage) == 8);
static_assert(offsetof(GameplayManager, vectorAllocator) == 0x7c);
static_assert(offsetof(GameplayManager, tree_8c) == 0x8c);
static_assert(offsetof(GameplayManager, treeAllocator_98) == 0x98);
static_assert(offsetof(GameplayManager, treeSize_a0) == 0xa0);
static_assert(offsetof(GameplayManager, tree_12c) == 0x12c);
static_assert(offsetof(GameplayManager, tree_138) == 0x138);
static_assert(offsetof(GameplayManager, timers) == 0x144);
static_assert(offsetof(GameplayManager, counters) == 0x264);
static_assert(offsetof(GameplayManager, listAllocator) == 0x2a4);
static_assert(offsetof(GameplayManager, field_2b4) == 0x2b4);
static_assert(offsetof(GameplayManager, field_2b5) == 0x2b5);
static_assert(offsetof(GameplayManager, field_2b8) == 0x2b8);

namespace detail {
// Stages are the original unwind-map indices, not C++ member construction order.
struct GameplayManagerCleanup {
    GameplayManager* manager;
    volatile int stage;
    void* interfaceObject;
};
void UnwindGameplayManager(void* payload);
}  // namespace detail

}  // namespace nfs::attrib
