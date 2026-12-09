#pragma once

#include "core/original.h"
#include <cstddef>
#include "game/audio/banks/bankslotsystem.h"
#include "game/audio/banks/sound_load_record.h"

namespace nfs::containers {
struct NodeValueArguments;
}

namespace nfs::audio {

struct __attribute__((may_alias)) PendingLoadNode {
    PendingLoadNode* next;
    PendingLoadNode* prev;
    AemsLoadRequest value;

    static PendingLoadNode* Create(PendingLoadNode* next, PendingLoadNode* previous,
                                   const AemsLoadRequest* request);
    void CopyRequest(AemsLoadRequest* destination) const;

private:
    friend struct PendingLoadNodeEntry;
    static PendingLoadNode* CreateArguments(
        const volatile containers::NodeValueArguments& arguments);
};

struct PendingLoads {
    unsigned unk_00;
    PendingLoadNode* head;
    unsigned count;

    void Initialize();
    void Clear();
    void Destroy();
    unsigned IncreaseSize(unsigned amount);
    void Append(const AemsLoadRequest* request);
    void RemoveMatching(const AemsLoadRequest* request);
    PendingLoadNode* RemoveAssetReferences(void* asset);
    void RemoveRelated(unsigned first, unsigned second,
                       unsigned third, unsigned fourth);
};

// Observed prefix through byte 0x10d, not a claim about heap allocation size.
struct AemsManager {
    unsigned vtable;
    void (*completion)(void*);
    void* completionContext;
    unsigned unk_0c;
    char path[0x80];
    int state;
    void* transferMemory;
    unsigned transferKind;
    int listingCursor;
    int listingCount;
    BankSlotSystem bankSlots;
    unsigned field_b0; // Remaining budget; retained name for existing slot entry.
    unsigned field_b4; // Initial budget.
    PendingLoads pending;
    unsigned unk_c4;
    AemsLoadTable loadTable;
    AemsPointerVector eventBuffers;
    unsigned eventBufferCount;
    int settingsCount;
    int transferLimit;
    int selectedEvent;
    SoundLoadRecord* currentLoad;
    SoundLoadRecord* releasingLoad;
    SoundLoadRecord* alternateLoad;
    unsigned outstanding;
    unsigned char restart;
    unsigned char readPending;

    static AemsManager* Global();
    AemsManager* Construct();
    void Destroy();
    static AemsManager* NFS_THISCALL Delete(AemsManager* self, unsigned flags);
    void Initialize();
    void InitializeSlots(unsigned ignored);
    void ReleaseSlots(int ignored);
    void ResetLoads();
    int AddListing(const AemsLoadRequest* request);
    void RemoveListing(int index);
    int FindListing(unsigned first, unsigned second,
                    unsigned third, unsigned fourth) const;
    int FindLoadedListing(unsigned first, unsigned second,
                          unsigned third, unsigned fourth) const;
    bool HasPendingLoads() const;
    void QueueFileLoad(const AemsLoadRequest* request, int wanted);
    static void QueueLoad(unsigned first, unsigned second, unsigned third,
                          unsigned fourth, unsigned folder, unsigned state);
    int BeginCurrentLoad();
    void SetupNextLoad();
    void Update();
    void UnloadListing(int index);
    void UnloadByKey(unsigned first, unsigned second,
                     unsigned third, unsigned fourth);
    void LoadEventSystem(unsigned index, unsigned folder);
    void CloseReleasedDescriptor() const;
    static void EventSystemLoadCallback(unsigned index);
    static void BindCurrentEventSystem();
    static void LoadCallback(void* record);
    static void* AllocateResident(int size);
    static unsigned AdvanceResident(unsigned ignored, unsigned amount);
    static void MarkCurrentLoaded();
    static void ReleaseCurrentData();

private:
    void RetireCompletedRequests();
    void CompleteLoadBatch();
    void ObserveLoadCompletion(SoundLoadRecord* state, bool afterDispatch);
    void UpdateReadinessAndWait();

    struct Lifetime;
    static void ConstructMembers(void* payload);
    static void DestroyMembers(void* payload);
    static void ReleaseMember(void* payload);
    static void UnwindMembers(void* payload);
};

static_assert(sizeof(AemsLoadRequest) == 0x28);
static_assert(offsetof(AemsLoadRequest, placement) == 0x1c);
static_assert(offsetof(AemsLoadRequest, asset) == 0x20);
static_assert(sizeof(PendingLoadNode) == 0x30);
static_assert(offsetof(PendingLoadNode, value) == 8);
static_assert(sizeof(PendingLoads) == 0x0c);
static_assert(offsetof(PendingLoads, head) == 4);
static_assert(offsetof(PendingLoads, count) == 8);
static_assert(sizeof(AemsLoadTable) == 0x14);
static_assert(sizeof(AemsPointerVector) == 0x10);
static_assert(offsetof(AemsManager, path) == 0x10);
static_assert(offsetof(AemsManager, state) == 0x90);
static_assert(offsetof(AemsManager, listingCount) == 0xa0);
static_assert(offsetof(AemsManager, bankSlots) == 0xa4);
static_assert(offsetof(AemsManager, field_b0) == 0xb0);
static_assert(offsetof(AemsManager, field_b4) == 0xb4);
static_assert(offsetof(AemsManager, pending) == 0xb8);
static_assert(offsetof(AemsManager, loadTable) == 0xc8);
static_assert(offsetof(AemsManager, eventBuffers) == 0xdc);
static_assert(offsetof(AemsManager, eventBufferCount) == 0xec);
static_assert(offsetof(AemsManager, settingsCount) == 0xf0);
static_assert(offsetof(AemsManager, currentLoad) == 0xfc);
static_assert(offsetof(AemsManager, releasingLoad) == 0x100);
static_assert(offsetof(AemsManager, alternateLoad) == 0x104);
static_assert(offsetof(AemsManager, outstanding) == 0x108);
static_assert(offsetof(AemsManager, restart) == 0x10c);
static_assert(offsetof(AemsManager, readPending) == 0x10d);
static_assert(sizeof(AemsManager) == 0x110);

}  // namespace nfs::audio
