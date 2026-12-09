#pragma once

#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include <cstddef>

namespace nfs::car {
using RenderInfoWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) RenderInfoEffectNode {
    RenderInfoEffectNode* volatile next;
    RenderInfoEffectNode* volatile previous;
};
static_assert(sizeof(RenderInfoEffectNode) == 8);
struct CarRenderInfoDestruction;

// The resource-bearing prefix of the original 0x17E0-byte CarRenderInfo.
// The view borrows its storage; Destroy does not free the owning object.
struct __attribute__((may_alias)) CarRenderInfoResources {
    unsigned char unk_00[0x40];
    void* volatile auxiliary;
    unsigned char unk_44[0xc0];
    RenderInfoEffectNode effects;
    unsigned char unk_10c[0x50];
    RenderInfoEffectNode partLists[0x1c];
    unsigned char unk_23c[0x948];
    volatile RenderInfoWord modelSlots[0x17c];
    unsigned char unk_1174[0x4b4];
    volatile int firstModelColumn;
    volatile int lastModelColumn;
    unsigned char unk_1630[0x17c];
    attrib::CollectionHandle attributes;

    void Destroy();
private:
    void ReleaseModelBindings();
    void DeleteAuxiliary();
    void DestroyModelSlots();
    void DestroyPartLists();
    void ClearEffectNodes(RenderInfoEffectNode* first);
    static void DestroyBody(void*);
    static void ReleaseOne(void*);
    static void FinishRemaining(void*);
};
static_assert(offsetof(CarRenderInfoResources, auxiliary) == 0x40);
static_assert(offsetof(CarRenderInfoResources, effects) == 0x104);
static_assert(offsetof(CarRenderInfoResources, partLists) == 0x15c);
static_assert(offsetof(CarRenderInfoResources, modelSlots) == 0xb84);
static_assert(offsetof(CarRenderInfoResources, firstModelColumn) == 0x1628);
static_assert(offsetof(CarRenderInfoResources, lastModelColumn) == 0x162c);
static_assert(offsetof(CarRenderInfoResources, attributes) == 0x17ac);
static_assert(sizeof(CarRenderInfoResources) == 0x17c0);
// The four-byte native CarPartModel owns no separate storage.
void NFS_THISCALL ConstructPartModelSlot(void* storage);
void NFS_THISCALL DestroyPartModelSlot(void* storage);
void NFS_THISCALL DestroyCarRenderInfo(void* self);
}  // namespace nfs::car
