#include "game/render/models/scene_model.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::render {
namespace {
struct __attribute__((may_alias)) TextureArguments {
    void* volatile table;
    unsigned volatile count;
    unsigned unused;
};
struct __attribute__((may_alias)) BoundsArguments {
    void* volatile minimum;
    void* volatile maximum;
};
struct __attribute__((may_alias)) SavedSlotsArgument {
    void** volatile slots;
};
static_assert(sizeof(TextureArguments) == 12);
static_assert(offsetof(TextureArguments, count) == 4);
static_assert(sizeof(BoundsArguments) == 8);

}

struct SceneModelEntries {
    __attribute__((used, noinline)) static void Attach(SceneModel* model,
                                              TextureArguments& arguments) {
        model->AttachReplacementTextureTableArguments(arguments.table, arguments.count);
    }
    __attribute__((used, noinline)) static int Bounds(SceneModel* model,
                                             BoundsArguments& arguments) {
        return model->BoundingBoxArguments(arguments.minimum, arguments.maximum);
    }
    __attribute__((used, noinline)) static void Apply(SceneModel* model,
                                             SavedSlotsArgument& argument) {
        model->ApplyReplacementTextureArguments(argument.slots);
    }
    __attribute__((used, noinline)) static void Restore(SceneModel* model,
                                               SavedSlotsArgument& argument) {
        model->RestoreReplacementTextureArguments(argument.slots);
    }
};

void NFS_THISCALL Init_506af0(void* self, unsigned key) {
    static_cast<SceneModel*>(self)->Initialize(key);
}
void NFS_THISCALL SceneModel::ResetStorage(void* storage) {
    static_cast<SceneModel*>(storage)->ResetBinding();
}
void NFS_THISCALL SceneModel::ReleaseStorage(void* storage) {
    static_cast<SceneModel*>(storage)->Release();
}

// Retain the original physical argument cells for operations that can mutate
// aliased caller storage before reading the next argument.
__attribute__((naked, noinline)) void NFS_THISCALL AttachTable_4fb6e0(
        [[maybe_unused]] void* self, [[maybe_unused]] unsigned table,
        [[maybe_unused]] unsigned count, [[maybe_unused]] int unused) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $12"
                 :: "i"(&SceneModelEntries::Attach));
}
__attribute__((naked, noinline)) void NFS_THISCALL eModel_RestoreReplacementTextureTable(
        [[maybe_unused]] void* self, [[maybe_unused]] void** slots) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&SceneModelEntries::Restore));
}
}

namespace nfs::file {
void NFS_THISCALL Reparent_5014c0(void* self, void* solid) {
    static_cast<render::SceneModel*>(self)->ConnectSolid(solid);
}
void NFS_THISCALL Detach_501520(void* self) {
    static_cast<render::SceneModel*>(self)->DetachSolid();
}
void NFS_THISCALL eModel_ReconnectSolid(void* self, unsigned resourceContext) {
    static_cast<render::SceneModel*>(self)->ReconnectSolid(
        reinterpret_cast<void*>(resourceContext));
}
void NFS_THISCALL eModel_ReplaceLightMaterial(void* self, unsigned key, void* material) {
    static_cast<render::SceneModel*>(self)->ReplaceLightMaterial(key, material);
}
__attribute__((naked, noinline)) void NFS_THISCALL eModel_ApplyReplacementTextureTable(
        [[maybe_unused]] void* self, [[maybe_unused]] void** slots) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&render::SceneModelEntries::Apply));
}
}

namespace nfs::world {
__attribute__((naked, noinline)) int NFS_THISCALL eModel_GetBoundingBox(
        [[maybe_unused]] void* self, [[maybe_unused]] void* minimum,
        [[maybe_unused]] void* maximum) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&render::SceneModelEntries::Bounds));
}
}

namespace nfs::render {
// Native construction also returns the original ECX in EAX.
void* NFS_THISCALL ResetSceneModelEntry(void* storage) {
    SceneModel::ResetStorage(storage);
    return storage;
}
}

NFS_BIND_CODE(0x00410d20, nfs::render::ResetSceneModelEntry);
NFS_DIAGNOSTIC_CODE(0x00410d20, nfs::render::ResetSceneModelEntry);
NFS_BIND_CODE(0x004fb6e0, nfs::render::AttachTable_4fb6e0);
NFS_DIAGNOSTIC_CODE(0x004fb6e0, nfs::render::AttachTable_4fb6e0);
NFS_BIND_CODE(0x004fb710, nfs::render::eModel_RestoreReplacementTextureTable);
NFS_DIAGNOSTIC_CODE(0x004fb710, nfs::render::eModel_RestoreReplacementTextureTable);
// The old destructor entry is a tail jump here, including from native unwind.
NFS_BIND_CODE(0x00410d30, nfs::render::SceneModel::ReleaseStorage);
NFS_DIAGNOSTIC_CODE(0x00410d30, nfs::render::SceneModel::ReleaseStorage);
NFS_BIND_CODE(0x00501480, nfs::render::SceneModel::ReleaseStorage);
NFS_DIAGNOSTIC_CODE(0x00501480, nfs::render::SceneModel::ReleaseStorage);
NFS_BIND_CODE(0x005014c0, nfs::file::Reparent_5014c0);
NFS_DIAGNOSTIC_CODE(0x005014c0, nfs::file::Reparent_5014c0);
NFS_BIND_CODE(0x00501520, nfs::file::Detach_501520);
NFS_DIAGNOSTIC_CODE(0x00501520, nfs::file::Detach_501520);
NFS_BIND_CODE(0x00501570, nfs::world::eModel_GetBoundingBox);
NFS_DIAGNOSTIC_CODE(0x00501570, nfs::world::eModel_GetBoundingBox);
NFS_BIND_CODE(0x00501640, nfs::file::eModel_ReplaceLightMaterial);
NFS_DIAGNOSTIC_CODE(0x00501640, nfs::file::eModel_ReplaceLightMaterial);
NFS_BIND_CODE(0x00504ee0, nfs::file::eModel_ReconnectSolid);
NFS_DIAGNOSTIC_CODE(0x00504ee0, nfs::file::eModel_ReconnectSolid);
NFS_BIND_CODE(0x00504f70, nfs::file::eModel_ApplyReplacementTextureTable);
NFS_DIAGNOSTIC_CODE(0x00504f70, nfs::file::eModel_ApplyReplacementTextureTable);
NFS_BIND_CODE(0x00506af0, nfs::render::Init_506af0);
NFS_DIAGNOSTIC_CODE(0x00506af0, nfs::render::Init_506af0);
