#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::render {

struct SceneModelEntryBindings;

// The binary model record is also an intrusive list node. It borrows the
// resolved solid and replacement records; only their registration is owned.
struct __attribute__((may_alias)) SceneModel {
    SceneModel* volatile next;
    SceneModel* volatile previous;
    unsigned volatile key;
    void* volatile solid;
    void* volatile replacements;
    int volatile replacementCount;

    static SceneModel& Sky();
    static SceneModel& ScaledRecord();
    static SceneModel& DebugLodCube();

    void ResetBinding();
    void Initialize(unsigned solidKey);
    void Release();

    static void NFS_THISCALL ResetStorage(void* storage);
    static void NFS_THISCALL ReleaseStorage(void* storage);
    // A solid embeds its scene-reference ring at +0x88.
    static void NFS_THISCALL DrainSolidReferences(void* solid);
    void ConnectSolid(void* destination);
    void DetachSolid();
    void ReconnectSolid(void* resourceContext);
    void AttachReplacementTextureTable(void* table, unsigned count);
    void ApplyReplacementTextures(void** savedSlots);
    void RestoreReplacementTextures(void** savedSlots);
    int GetBoundingBox(void* minimum, void* maximum);
    void ReplaceLightMaterial(unsigned materialKey, void* material);

    // Rebind every solid entry to the current owner, preserving the held
    // bindings pointer as the full native reply (null for an unresolved solid).
    static void* RebindCurrentEntryOwner(SceneModel* model);

private:
    friend struct SceneModelEntries;
    static unsigned long long RebindCurrentEntryOwnerBody(
        SceneModelEntryBindings* bindings);
    void AttachReplacementTextureTableArguments(void* const volatile& table,
                                                const volatile unsigned& count);
    void ApplyReplacementTextureArguments(void** const volatile& savedSlots);
    void RestoreReplacementTextureArguments(void** const volatile& savedSlots);
    int BoundingBoxArguments(void* const volatile& minimum,
                             void* const volatile& maximum);
    void Unlink();
    void AppendTo(SceneModel* head);
};

static_assert(offsetof(SceneModel, next) == 0);
static_assert(offsetof(SceneModel, previous) == 4);
static_assert(offsetof(SceneModel, key) == 8);
static_assert(offsetof(SceneModel, solid) == 0xc);
static_assert(offsetof(SceneModel, replacements) == 0x10);
static_assert(offsetof(SceneModel, replacementCount) == 0x14);
static_assert(sizeof(SceneModel) == 0x18);

}  // namespace nfs::render
