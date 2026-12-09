#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {
struct CarServicePacket;
struct DrawCarTelemetry;
struct DrawCarPartNode;
struct DrawCarRelease;
using DrawCarWord = unsigned __attribute__((may_alias));

// Borrowed native cells: the part-key word becomes the tree's output iterator.
struct __attribute__((may_alias)) DrawCarPartArgument {
    volatile DrawCarWord word;
};
struct __attribute__((may_alias)) DrawCarServiceArguments {
    volatile DrawCarWord task;
    volatile DrawCarWord packet;
};

struct __attribute__((may_alias)) DrawCarHiddenParts {
    unsigned char allocator[4];
    DrawCarPartNode* volatile head;
    volatile DrawCarWord count;
};

// Borrowed DrawCar state. The model interface begins at +54; its vtable and
// the pre-existing construction/destruction layout are left in place.
struct __attribute__((may_alias)) DrawCarRenderService {
    static DrawCarRenderService& FromModel(void* model);
    static void NFS_THISCALL Destroy(void* storage);
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    static void* NFS_THISCALL DeleteExtendedStorage(void* storage, unsigned flags);
    static void* NFS_THISCALL DeletePerformance(void* storage, unsigned flags);
    static void* NFS_THISCALL DeleteRace(void* storage, unsigned flags);
    void* Model();
    int IsHidden();
    static void NFS_THISCALL HideModel(void* model);
    void ReleaseService();
    bool HandleService(volatile DrawCarServiceArguments& incoming);
    bool IsPartVisible(volatile DrawCarPartArgument& incoming);
    void HidePart(volatile DrawCarPartArgument& incoming);
    void ShowPart(volatile DrawCarPartArgument& incoming);
    void ReleaseChildModels();
    void FillPacket(CarServicePacket& packet);

    unsigned char unk_00[0x2d];
    volatile unsigned char suppressed;
    unsigned char unk_2e[6];
    void* volatile body;
    unsigned char unk_38[0x10];
    void* volatile visibility;
    unsigned char unk_4c[0x38];
    void* volatile service;
    void* volatile wheels;
    void* volatile engine;
    void* volatile motion;
    void* volatile lights;
    void* volatile state;
    void* volatile extra;
    void* volatile sound;
    DrawCarHiddenParts hiddenParts;
    volatile unsigned char packetVisible;
    unsigned char unk_b1[3];
    volatile DrawCarWord distanceBits;
    volatile unsigned char forceHidden;
    unsigned char unk_b9[3];

private:
    void InstallReleaseTables();
    void CloseOwnedService(DrawCarRelease& release);
    void ReleaseHiddenParts(DrawCarRelease& release);
    static void DestroyBody(void* payload);
    static void ReleaseOne(void* payload);
    static void ReleaseRemaining(void* payload);
    void CapturePacketState(DrawCarTelemetry& packet);
    void PublishEffectMaps(DrawCarTelemetry& packet);
    void PublishArticulationSpeed(DrawCarTelemetry& packet);
    void PublishEngineState(DrawCarTelemetry& packet);
    void PublishHiddenParts(CarServicePacket& packet);
    void PublishWheels(DrawCarTelemetry& packet);
    void PublishExtraState(DrawCarTelemetry& packet);
};
static_assert(sizeof(DrawCarPartArgument) == 4);
static_assert(sizeof(DrawCarServiceArguments) == 8);
static_assert(offsetof(DrawCarServiceArguments, packet) == 4);
static_assert(sizeof(DrawCarHiddenParts) == 0xc);
static_assert(offsetof(DrawCarHiddenParts, head) == 4);
static_assert(offsetof(DrawCarHiddenParts, count) == 8);
static_assert(offsetof(DrawCarRenderService, suppressed) == 0x2d);
static_assert(offsetof(DrawCarRenderService, body) == 0x34);
static_assert(offsetof(DrawCarRenderService, visibility) == 0x48);
static_assert(offsetof(DrawCarRenderService, service) == 0x84);
static_assert(offsetof(DrawCarRenderService, wheels) == 0x88);
static_assert(offsetof(DrawCarRenderService, engine) == 0x8c);
static_assert(offsetof(DrawCarRenderService, motion) == 0x90);
static_assert(offsetof(DrawCarRenderService, lights) == 0x94);
static_assert(offsetof(DrawCarRenderService, state) == 0x98);
static_assert(offsetof(DrawCarRenderService, extra) == 0x9c);
static_assert(offsetof(DrawCarRenderService, sound) == 0xa0);
static_assert(offsetof(DrawCarRenderService, hiddenParts) == 0xa4);
static_assert(offsetof(DrawCarRenderService, packetVisible) == 0xb0);
static_assert(offsetof(DrawCarRenderService, distanceBits) == 0xb4);
static_assert(offsetof(DrawCarRenderService, forceHidden) == 0xb8);
static_assert(sizeof(DrawCarRenderService) == 0xbc);

int NFS_THISCALL IsDrawCarHidden(void* model);
void NFS_THISCALL ReleaseDrawCarService(void* model);
bool NFS_THISCALL HandleDrawCarService(DrawCarRenderService*, unsigned task, unsigned packet);
bool NFS_THISCALL IsDrawCarPartVisible(void* model, const unsigned* key);
void NFS_THISCALL HideDrawCarPart(void* model, const unsigned* key);
void NFS_THISCALL ShowDrawCarPart(void* model, const unsigned* key);
void NFS_THISCALL ReleaseDrawCarChildModels(void* model);
void NFS_THISCALL FillDrawCarServicePacket(DrawCarRenderService*, CarServicePacket*);
}  // namespace nfs::car
