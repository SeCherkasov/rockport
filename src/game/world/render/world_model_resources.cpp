#include "game/world/render/world_model.h"
#include "game/render/models/scene_model.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::world {

namespace {
using Word = unsigned __attribute__((may_alias));

// Only the model pointer of the selected 16-byte tree entry is observed here.
struct __attribute__((may_alias)) SelectedModel {
    void* volatile model;
};
struct __attribute__((may_alias)) TextureArguments {
    void* volatile table;
    unsigned volatile count;
};
struct __attribute__((may_alias)) BoundingBoxArguments {
    void* volatile minimum;
    void* volatile maximum;
};
static_assert(offsetof(TextureArguments, count) == 4);
static_assert(sizeof(TextureArguments) == 8);
static_assert(offsetof(BoundingBoxArguments, maximum) == 4);
static_assert(sizeof(BoundingBoxArguments) == 8);

void* SelectedRenderModel(WorldModel& owner) {
    void* const primary = owner.primaryModel;
    if (primary != nullptr) return primary;
    void* const tree = owner.selectionTree;
    if (tree == nullptr) return nullptr;
    const unsigned index = static_cast<const volatile unsigned&>(owner.selectedNode);
    const unsigned entry = reinterpret_cast<unsigned>(tree) + ((index + 1u) << 4);
    return reinterpret_cast<SelectedModel*>(entry)->model;
}

void ClearPoint(void* point) {
    auto* const words = static_cast<volatile Word*>(point);
    words[0] = 0u;
    words[1] = 0u;
    words[2] = 0u;
}
}  // namespace

void WorldModel::AttachReplacementTextureTable(
        void* const volatile& table, const volatile unsigned& count) {
    void* const heldTable = table;
    void* const primary = primaryModel;
    const unsigned heldCount = count;
    if (primary != nullptr) {
        static_cast<render::SceneModel*>(primary)->AttachReplacementTextureTable(heldTable, heldCount);
    }
    void* const secondary = secondaryModel;
    if (secondary != nullptr) {
        static_cast<render::SceneModel*>(secondary)->AttachReplacementTextureTable(heldTable, heldCount);
    }
}

void WorldModel::GetLocalBoundingBox(
        void* const volatile& minimum, void* const volatile& maximum) {
    (void)GetLocalBoundingBoxArgument(minimum, maximum);
}

unsigned WorldModel::GetLocalBoundingBoxArgument(
        void* const volatile& minimum, void* const volatile& maximum) {
    void* const model = SelectedRenderModel(*this);
    if (model != nullptr) {
        void* const capturedMaximum = maximum;
        void* const capturedMinimum = minimum;
        return static_cast<unsigned>(
            static_cast<render::SceneModel*>(model)->GetBoundingBox(capturedMinimum, capturedMaximum));
    }
    void* const capturedMinimum = minimum;
    ClearPoint(capturedMinimum);
    // The first three stores may overwrite the caller's second pointer cell.
    void* const capturedMaximum = maximum;
    ClearPoint(capturedMaximum);
    return reinterpret_cast<unsigned>(capturedMaximum);
}

struct WorldModelResourceEntries {
    __attribute__((used, noinline)) static void Attach(
            WorldModel* owner, TextureArguments& arguments) {
        owner->AttachReplacementTextureTable(arguments.table, arguments.count);
    }
    __attribute__((used, noinline)) static unsigned BoundingBox(
            WorldModel* owner, BoundingBoxArguments& arguments) {
        return owner->GetLocalBoundingBoxArgument(arguments.minimum, arguments.maximum);
    }
};

// Keep both original physical argument cells, including the legacy pointer-
// shaped count word. The public operation names that word as unsigned.
__attribute__((naked, noinline)) void NFS_THISCALL
WorldModel_AttachReplacementTextureTable(
        [[maybe_unused]] void* self, [[maybe_unused]] void* table,
        [[maybe_unused]] void* count) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&WorldModelResourceEntries::Attach));
}

__attribute__((naked, noinline)) void NFS_THISCALL WorldModel_GetLocalBoundingBox(
        [[maybe_unused]] void* self, [[maybe_unused]] void* minimum,
        [[maybe_unused]] void* maximum) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&WorldModelResourceEntries::BoundingBox));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0073b8a0, nfs::world::WorldModel_AttachReplacementTextureTable);
NFS_DIAGNOSTIC_CODE(0x0073b8a0, nfs::world::WorldModel_AttachReplacementTextureTable);
NFS_BIND_CODE(0x0073b940, nfs::world::WorldModel_GetLocalBoundingBox);
NFS_DIAGNOSTIC_CODE(0x0073b940, nfs::world::WorldModel_GetLocalBoundingBox);
