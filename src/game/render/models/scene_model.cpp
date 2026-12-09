#include "game/render/geometry/render_pools.h"
#include "game/render/resources/pending_solid_resources.h"
#include "game/render/models/scene_model.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/file/archives/solid_section_registry.h"
#include "game/file/original_data/objects.h"
#include "core/original.h"
#include "game/render/textures/replacement_texture_tables.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);

namespace {
template<class T> volatile T& Field(void* storage, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(storage) + offset);
}
containers::RingLinks* PendingReferenceRing() {
    return OpaqueAt<containers::RingLinks>(NFS_ADDR(::nfs::render::PendingSolidResourceStorage().pendingModels));
}
containers::RingLinks* RelocatedReferenceRing() {
    return OpaqueAt<containers::RingLinks>(NFS_AT(bss_009175D0));
}

SceneModel* UnresolvedModels() {
    return reinterpret_cast<SceneModel*>(PendingReferenceRing());
}

__attribute__((force_align_arg_pointer))
void NFS_THISCALL DrainModelReferences(containers::RingLinks* ring) {
    // The container reloads the pool only after each model is released.
    ring->DrainPooled(&SceneModel::ReleaseStorage,
                     OpaqueAt<memory::ObjPool*>(::nfs::render::kModelPool.Address()));
}

void ReleasePendingReferences() { DrainModelReferences(PendingReferenceRing()); }
void ReleaseRelocatedReferences() { DrainModelReferences(RelocatedReferenceRing()); }

int InitializePendingReferences() {
    containers::RingLinks::InitializeSentinel(PendingReferenceRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleasePendingReferences);
}

int InitializeRelocatedReferences() {
    containers::RingLinks::InitializeSentinel(RelocatedReferenceRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseRelocatedReferences);
}
void ClearPoint(void* storage) {
    Field<unsigned>(storage, 0) = 0;
    Field<unsigned>(storage, 4) = 0;
    Field<unsigned>(storage, 8) = 0;
}
}

void NFS_THISCALL SceneModel::DrainSolidReferences(void* solid) {
    DrainModelReferences(reinterpret_cast<containers::RingLinks*>(
        static_cast<unsigned char*>(solid) + 0x88));
}

void SceneModel::ResetBinding() {
    key = 0;
    solid = nullptr;
}

void SceneModel::Unlink() {
    SceneModel* const forward = next;
    SceneModel* const back = previous;
    back->next = forward;
    forward->previous = back;
}

void SceneModel::AppendTo(SceneModel* head) {
    SceneModel* const tail = head->previous;
    tail->next = this;
    head->previous = this;
    previous = tail;
    next = head;
}

void SceneModel::Initialize(unsigned solidKey) {
    key = solidKey;
    replacements = nullptr;
    replacementCount = 0;
    // Init does not clear the solid slot; construction/reset owns that step.
    if (solidKey != 0) AppendTo(UnresolvedModels());
    const unsigned heldKey = key;
    if (heldKey != 0) ConnectSolid(file::SolidSectionRegistry::Find(heldKey, nullptr));
}

void SceneModel::Release() {
    if (key != 0 || solid != nullptr) Unlink();
    void* const table = replacements;
    solid = nullptr;
    key = 0;
    if (table != nullptr) ReplacementTextureTables::Remove(table);
    replacements = nullptr;
    replacementCount = 0;
}

void SceneModel::ConnectSolid(void* destination) {
    if (key == 0 || destination == solid) return;
    Unlink();
    if (destination != nullptr) {
        auto* const head = reinterpret_cast<SceneModel*>(
            static_cast<unsigned char*>(destination) + 0x88);
        SceneModel* const tail = head->previous;
        tail->next = this;
        head->previous = this;
        solid = destination;
        previous = tail;
        next = head;
    } else {
        AppendTo(UnresolvedModels());
        solid = nullptr;
    }
}

void SceneModel::DetachSolid() {
    if (solid != nullptr) Unlink();
    const unsigned heldKey = key;
    solid = nullptr;
    if (heldKey != 0) AppendTo(UnresolvedModels());
}

void SceneModel::ReconnectSolid(void* resourceContext) {
    const unsigned heldKey = key;
    if (heldKey == 0) return;
    ConnectSolid(file::SolidSectionRegistry::Find(heldKey, resourceContext));
}

void SceneModel::AttachReplacementTextureTableArguments(
        void* const volatile& table, const volatile unsigned& count) {
    void* const previousTable = replacements;
    if (previousTable != nullptr) ReplacementTextureTables::Remove(previousTable);
    // Remove can touch aliased storage. Read the original argument cells late.
    const unsigned heldCount = count;
    void* const heldTable = table;
    replacements = heldTable;
    replacementCount = static_cast<int>(heldCount);
    ReplacementTextureTables::Add(heldTable, static_cast<unsigned short>(heldCount));
}

void SceneModel::ApplyReplacementTextureArguments(void** const volatile& savedSlots) {
    const int records = replacementCount;
    void* const owner = solid;
    const int bindings = Field<signed char>(owner, 0x19);
    auto* const list = static_cast<unsigned char*>(replacements);
    if (list == nullptr || records == 0) return;
    for (int index = 0; index < records; ++index) {
        unsigned char* const record = list + index * 0xc;
        // The caller's out-array cell is read again after each texture lookup.
        Field<void*>(savedSlots, index * sizeof(void*)) = nullptr;
        if (Field<unsigned>(record, 8) == 0xffffffffu) {
            const unsigned replacementKey = Field<unsigned>(record, 4);
            Field<void*>(record, 8) = GetTextureInfo_503400(replacementKey, 1, 0);
        }
    }
    for (int index = 0; index < bindings; ++index) {
        auto* const bindingsTable = Field<unsigned char*>(owner, 0x2c);
        const unsigned textureKey = Field<unsigned>(bindingsTable, index * 8);
        for (int replacement = 0; replacement < records; ++replacement) {
            unsigned char* const record = list + replacement * 0xc;
            if (Field<unsigned>(record, 4) == 0 ||
                Field<unsigned>(record, 0) != textureKey) continue;
            unsigned char* const slot = Field<unsigned char*>(owner, 0x2c) +
                                        index * 8 + 4;
            void* const previousTexture = Field<void*>(slot, 0);
            Field<void*>(slot, 0) = Field<void*>(record, 8);
            unsigned char* const savedSlot = Field<unsigned char*>(owner, 0x2c) +
                                             index * 8 + 4;
            Field<void*>(savedSlots, replacement * sizeof(void*)) = savedSlot;
            Field<void*>(record, 8) = previousTexture;
            break;
        }
    }
}

void SceneModel::RestoreReplacementTextureArguments(void** const volatile& savedSlots) {
    auto* const list = static_cast<unsigned char*>(replacements);
    const int records = replacementCount;
    if (list == nullptr || solid == nullptr || records <= 0) return;
    // Restore captures the out-array once, unlike Apply's callback-bearing pass.
    void** const slots = savedSlots;
    for (int index = 0; index < records; ++index) {
        void* const head = Field<void*>(slots, index * sizeof(void*));
        if (head != nullptr) {
            unsigned char* const record = list + index * 0xc;
            const unsigned held = Field<unsigned>(record, 8);
            const unsigned incoming = Field<unsigned>(head, 0);
            Field<unsigned>(head, 0) = held;
            Field<unsigned>(record, 8) = incoming;
        }
    }
}

int SceneModel::BoundingBoxArguments(void* const volatile& minimum,
                                void* const volatile& maximum) {
    void* const record = solid;
    if (record == nullptr) {
        ClearPoint(minimum);
        ClearPoint(maximum);
        return 0;
    }
    // Keep the original mixed integer/x87 transfers and read the entire solid
    // before writing either destination, including when they overlap the solid.
    const unsigned plain0 = Field<unsigned>(record, 0x20);
    const long double wide1 = Field<float>(record, 0x24);
    const long double wide2 = Field<float>(record, 0x28);
    const unsigned raw3 = Field<unsigned>(record, 0x30);
    const unsigned plain4 = Field<unsigned>(record, 0x34);
    const unsigned plain5 = Field<unsigned>(record, 0x38);
    void* const first = minimum;
    Field<float>(first, 4) = wide1;
    Field<unsigned>(first, 0) = plain0;
    Field<float>(first, 8) = wide2;
    void* const second = maximum;
    // This load originally happens after the first destination's three stores.
    asm volatile("flds %1\n\tfstps %0" : "=m"(Field<float>(second, 0))
                 : "m"(raw3) : "st");
    Field<unsigned>(second, 4) = plain4;
    Field<unsigned>(second, 8) = plain5;
    return 1;
}

void SceneModel::ReplaceLightMaterial(unsigned materialKey, void* material) {
    void* const owner = solid;
    if (owner == nullptr || material == nullptr) return;
    auto* pair = Field<unsigned char*>(owner, 0x3c);
    int left = Field<signed char>(owner, 0x1a);
    while (left > 0) {
        if (Field<unsigned>(pair, 0) == materialKey) Field<void*>(pair, 4) = material;
        pair += 8;
        --left;
    }
}

void SceneModel::AttachReplacementTextureTable(void* table, unsigned count) {
    AttachReplacementTextureTableArguments(table, count);
}
void SceneModel::ApplyReplacementTextures(void** savedSlots) {
    ApplyReplacementTextureArguments(savedSlots);
}
void SceneModel::RestoreReplacementTextures(void** savedSlots) {
    RestoreReplacementTextureArguments(savedSlots);
}
int SceneModel::GetBoundingBox(void* minimum, void* maximum) {
    return BoundingBoxArguments(minimum, maximum);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x005080b0, nfs::render::DrainModelReferences);
NFS_DIAGNOSTIC_CODE(0x005080b0, nfs::render::DrainModelReferences);
NFS_BIND_CODE(0x005083b0, nfs::render::SceneModel::DrainSolidReferences);
NFS_DIAGNOSTIC_CODE(0x005083b0, nfs::render::SceneModel::DrainSolidReferences);
NFS_BIND_CODE(0x00885fc0, nfs::render::InitializePendingReferences);
NFS_DIAGNOSTIC_CODE(0x00885fc0, nfs::render::InitializePendingReferences);
NFS_BIND_CODE(0x00885fe0, nfs::render::InitializeRelocatedReferences);
NFS_DIAGNOSTIC_CODE(0x00885fe0, nfs::render::InitializeRelocatedReferences);
