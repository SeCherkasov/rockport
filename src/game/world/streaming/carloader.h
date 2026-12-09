#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::file { struct ResourceFile; }
namespace nfs::frontend { struct RideInfo; }

namespace nfs::world {
struct SkinLayerAcquisitionArguments;
struct CarLoadRequest;
struct CarStreamWorkspace;
struct CarLoaderLink { void* next; void* previous; };
struct CarSolidPack {
    static void NFS_THISCALL ReleaseName(CarSolidPack* record);
    CarLoaderLink link;
    const char* name;
    void* streamedPack;
    file::ResourceFile* resource;
    unsigned short references;
    unsigned char state;
    unsigned char unk_17;
};
// View of the file reference read by the loader, not an allocation-size claim.
struct CarTexturePack {
    static void NFS_THISCALL ReleaseName(CarTexturePack* record);
    static CarTexturePack* Construct(void* storage, const char* name, unsigned requiredBytes);
    CarLoaderLink link;
    const char* name;
    unsigned short references;
    unsigned char state;
    unsigned char unk_0f;
    unsigned requiredBytes;
    void* streamedPack;
};
static_assert(sizeof(CarLoaderLink) == 8);
static_assert(sizeof(CarSolidPack) == 0x18);
static_assert(offsetof(CarSolidPack, name) == 8);
static_assert(offsetof(CarSolidPack, resource) == 0x10);
static_assert(offsetof(CarSolidPack, references) == 0x14);
static_assert(offsetof(CarSolidPack, state) == 0x16);
static_assert(sizeof(CarTexturePack) == 0x18);
static_assert(offsetof(CarTexturePack, name) == 8);
static_assert(offsetof(CarTexturePack, references) == 0xc);
static_assert(offsetof(CarTexturePack, state) == 0xe);
static_assert(offsetof(CarTexturePack, requiredBytes) == 0x10);
static_assert(offsetof(CarTexturePack, streamedPack) == 0x14);


// Runtime state and resource lists of the car loader (0x8b0 bytes).
struct CarLoader {
    using Completion = void(unsigned);
    static CarLoader& Current();
    static void ReleaseRetainedAllocations();
    static void LoadedCar(void* task);
    void ClearAndService();
    CarSolidPack* FindLoadedSolidPack(const char* name);
    CarTexturePack* FindLoadedTexturePack(const char* name);
    void PrintMemoryUsage(int);
    int MakeSpaceInCarMemoryPool(int wanted, int wantedTotal, char settle);
    // Five original stack cells stay borrowed until their native read points.
    static int NFS_THISCALL AcquireSkinLayers(CarLoader* loader,
        const unsigned* keys, int count, void** output, int capacity, const char* packName)
        __attribute__((naked, noinline));
    static int AcquireSkinLayersIncoming(CarLoader* loader,
        const volatile SkinLayerAcquisitionArguments* args) __attribute__((noipa));
    void* AllocateRideInfo(void* first, void* second);
    void LoadedSkin(void* record);
    void ServiceLoading();
    // The stream workspace retains its original stack home throughout the pump.
    static int NFS_THISCALL LoadCar(CarLoader* loader, CarLoadRequest* request)
        __attribute__((naked, noinline));
    static int LoadCarIncoming(CarLoader* loader, CarLoadRequest* request,
        CarStreamWorkspace* workspace, const unsigned char* requestTable)
        __attribute__((noipa, force_align_arg_pointer));
    CarSolidPack* AllocateSolidPack(const char* name);
    CarTexturePack* AllocateTexturePack(const char* name, unsigned requiredBytes);
    static int DropTexturePackIfUnused(CarTexturePack* record);
    static int ReleaseUnusedSkinLayers(void* textureKeys, void** entries, int count);
    int LoadAllTexturesFromPack(void* context, int mode);
    int LoadTexturePack(CarTexturePack* record, bool reload);
    void LoadSolidPack(CarSolidPack* request, bool source);
    void LoadedWheelModels();
    void LoadedWheelTextures();
    int UnloadSolidPack(CarSolidPack* record);
    int DropSlotRecord(void* slot);
    int UnloadSkinTemporaries(void* record, int force);
    void UnloadAllSkinTemporaries();
    bool MakeSpaceInPool(unsigned wanted);
    int UnloadWheel(void* record);
    int UnloadSkinPerms(void* record);
    int ReleaseRecordAndHandle(void* record);
    int UnloadRideInfo(void* link, int ask);
    // Drop one reference by serial, preserving ring order and unload policy.
    static void NFS_THISCALL ReleaseRideByKey(CarLoader* self, int key);
    void ReleaseEveryEntry();
    int RemoveSomethingFromCarMemoryPool(int deeper);
    int LoadAllWheelModels();
    int LoadAllWheelTextures();
    int LoadSkin(void* record, int own);
    void CompositeSkin(void* link);
    void UnloadEverything();
    void UnloadUnallocatedRideInfos(int allowed);
    void SetMemoryPoolSize(int wanted);
    void SetLoadingMode(unsigned mode, unsigned option);
    int ReleaseRideInfo(void* block);
    void RunPendingLoad();
    static CarLoader* Construct(void* storage);
    void ReleaseStorage();
    void Initialize();
    // Validate the texture path, allocate a ride entry and queue it at the tail.
    static int NFS_THISCALL QueueRide(CarLoader* loader, frontend::RideInfo* ride);

private:
    struct RideQueueRequest;
    void CheckRideTexturePath(RideQueueRequest& request);
    void AllocateRideQueueRecord(RideQueueRequest& request);
    int PublishRideQueueRecord(RideQueueRequest& request);

public:
    // Temporary field aliases retain the existing external typed views.
    union { Completion* completion; void* field_0; };
    union { unsigned completionContext; void* field_4; };
    union { unsigned loadingMode; unsigned field_8; };
    union { unsigned modeIsZero; unsigned field_c; };
    union { unsigned unk_10; unsigned field_10; };
    union { unsigned pendingState; unsigned field_14; };
    union { float unk_18; float field_18; };
    union { int rideCount; int field_1c; };
    union { int referencedRideCount; int field_20; };
    union { int releaseSerial; int field_24; };
    union { CarLoaderLink solidPacks; struct { void* field_28; void* field_2c; }; };
    union { CarLoaderLink texturePacks; struct { void* field_30; void* field_34; }; };
    union { CarLoaderLink unk_38; struct { void* field_38; void* field_3c; }; };
    union { CarLoaderLink unk_40; struct { void* field_40; void* field_44; }; };
    union { CarLoaderLink unk_48; struct { void* field_48; void* field_4c; }; };
    union { CarLoaderLink unk_50; struct { void* field_50; void* field_54; }; };
    union { CarLoaderLink rides; struct { void* field_58; void* field_5c; }; };
    union { void* poolStorage; void* field_60; };
    union { int poolBytes; int field_64; };
    union { int heldBlockCount; int field_68; };
    union { void* heldBlocks[16]; struct { void* field_6c; unsigned char pad_70[0x3c]; }; };
    union { int usedTextureCount; int field_ac; };
    union { void* usedTextures[512]; void* field_b0[512]; };
};
static_assert(offsetof(CarLoader, field_0) == 0x0);
static_assert(offsetof(CarLoader, field_4) == 0x4);
static_assert(offsetof(CarLoader, field_8) == 0x8);
static_assert(offsetof(CarLoader, field_c) == 0xc);
static_assert(offsetof(CarLoader, field_10) == 0x10);
static_assert(offsetof(CarLoader, field_14) == 0x14);
static_assert(offsetof(CarLoader, field_18) == 0x18);
static_assert(offsetof(CarLoader, field_1c) == 0x1c);
static_assert(offsetof(CarLoader, field_20) == 0x20);
static_assert(offsetof(CarLoader, field_24) == 0x24);
static_assert(offsetof(CarLoader, field_28) == 0x28);
static_assert(offsetof(CarLoader, field_2c) == 0x2c);
static_assert(offsetof(CarLoader, field_30) == 0x30);
static_assert(offsetof(CarLoader, field_34) == 0x34);
static_assert(offsetof(CarLoader, field_38) == 0x38);
static_assert(offsetof(CarLoader, field_3c) == 0x3c);
static_assert(offsetof(CarLoader, field_40) == 0x40);
static_assert(offsetof(CarLoader, field_44) == 0x44);
static_assert(offsetof(CarLoader, field_48) == 0x48);
static_assert(offsetof(CarLoader, field_4c) == 0x4c);
static_assert(offsetof(CarLoader, field_50) == 0x50);
static_assert(offsetof(CarLoader, field_54) == 0x54);
static_assert(offsetof(CarLoader, field_58) == 0x58);
static_assert(offsetof(CarLoader, field_5c) == 0x5c);
static_assert(offsetof(CarLoader, field_60) == 0x60);
static_assert(offsetof(CarLoader, field_64) == 0x64);
static_assert(offsetof(CarLoader, field_68) == 0x68);
static_assert(offsetof(CarLoader, field_6c) == 0x6c);
static_assert(offsetof(CarLoader, field_ac) == 0xac);
static_assert(offsetof(CarLoader, field_b0) == 0xb0);
static_assert(offsetof(CarLoader, solidPacks) == 0x28);
static_assert(offsetof(CarLoader, texturePacks) == 0x30);
static_assert(offsetof(CarLoader, rides) == 0x58);
static_assert(offsetof(CarLoader, heldBlocks) == 0x6c);
static_assert(sizeof(CarLoader) == 0x8b0);

}  // namespace nfs::world
