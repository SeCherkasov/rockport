#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/car/render/imodel.h"
#include "game/containers/linked_list.h"
#include "game/sim/registered_interface.h"

namespace nfs::car {
struct DrawVehicleBuild;
struct DrawVehicleHolderBuild;
struct DrawVehicleRelease;

struct __attribute__((may_alias)) DrawVehicleEffectNode {
    DrawVehicleEffectNode* volatile next;
    DrawVehicleEffectNode* volatile previous;
    void* volatile effect;
};
struct __attribute__((may_alias)) DrawVehicleList {
    unsigned unk_00;
    containers::RingLinks* volatile head;
    unsigned volatile size;
};
struct __attribute__((may_alias)) DrawVehicleChildHolder {
    unsigned volatile table;
    DrawVehicleList children;
    void* volatile owner;
};

// Borrowed DrawVehicle prefix; the derived DrawCar/DrawHeli layouts stay intact.
struct __attribute__((may_alias)) DrawVehicleResources {
    unsigned volatile objectTable;
    unsigned char unk_04[4];
    unsigned volatile behaviorTable;
    unsigned char unk_0c[0x14];
    DrawVehicleEffectNode* volatile effectsHead;
    unsigned volatile effectCount;
    unsigned char unk_28[0xc];
    void* volatile body;
    unsigned char unk_38[0x10];
    void* volatile visibility;
    sim::RegisteredInterface ownerInterface;
    IModel model;
    sim::RegisteredInterface childInterface;
    void* volatile renderer;
    DrawVehicleChildHolder* volatile childModels;
    DrawVehicleList parts;
    unsigned volatile causality;
    unsigned volatile causalityTimeBits;

    static void* NFS_THISCALL Initialize(void* storage, void* parameters);
    static void NFS_THISCALL Destroy(void* storage);
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    static void NFS_THISCALL ResetChildModels(void* model);
    static unsigned* NFS_THISCALL GetName(DrawVehicleResources*, unsigned*)
        __attribute__((naked, noipa));
    static void* NFS_THISCALL VisitChildrenEntry(void* model, void* visitor);
    static void NFS_THISCALL StopEffectsEntry(void* storage);

    void StopEffects();
    static void* VisitChildren(void* model, void* volatile& visitor);

private:
    static void ShutdownVehicle(void* payload);
    static void ReleaseVehicleCredit(void* payload);
    static void ReleaseVehicleRemaining(void* payload);
    void InstallReleaseTables();
    void DeletePartValues();
    void ReturnPartNodes(DrawVehicleRelease& release);
    static void Build(void* payload);
    static void ReleaseOne(void* payload);
    static void ReleaseRemaining(void* payload);
    static void BuildHolder(void* payload);
    static void ReleaseHolder(void* payload);
    void RegisterInterfaces(DrawVehicleBuild& build);
    void PublishTables();
    void InitializeOwnedLists(DrawVehicleBuild& build);
    void ResolveRenderer();
};
static_assert(sizeof(DrawVehicleEffectNode) == 0xc);
static_assert(offsetof(DrawVehicleList, head) == 4);
static_assert(offsetof(DrawVehicleList, size) == 8);
static_assert(sizeof(DrawVehicleList) == 0xc);
static_assert(offsetof(DrawVehicleChildHolder, children) == 4);
static_assert(offsetof(DrawVehicleChildHolder, owner) == 0x10);
static_assert(sizeof(DrawVehicleChildHolder) == 0x14);
static_assert(offsetof(DrawVehicleResources, effectsHead) == 0x20);
static_assert(offsetof(DrawVehicleResources, effectCount) == 0x24);
static_assert(offsetof(DrawVehicleResources, body) == 0x34);
static_assert(offsetof(DrawVehicleResources, visibility) == 0x48);
static_assert(offsetof(DrawVehicleResources, ownerInterface) == 0x4c);
static_assert(offsetof(DrawVehicleResources, model) == 0x54);
static_assert(offsetof(DrawVehicleResources, childInterface) == 0x60);
static_assert(offsetof(DrawVehicleResources, renderer) == 0x68);
static_assert(offsetof(DrawVehicleResources, childModels) == 0x6c);
static_assert(offsetof(DrawVehicleResources, parts) == 0x70);
static_assert(offsetof(DrawVehicleResources, causality) == 0x7c);
static_assert(offsetof(DrawVehicleResources, causalityTimeBits) == 0x80);
static_assert(sizeof(DrawVehicleResources) == 0x84);
}  // namespace nfs::car
