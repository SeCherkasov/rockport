#include "game/file/archives/chunk_registration.h"
#include "core/hook.h"
#include "game/render/models/scene_model.h"
#include "game/render/scene/scene_view.h"

#include "core/field.h"
#include <cstddef>

namespace nfs::render {
void* NFS_THISCALL Find_4fbac0(void* self, unsigned key);
void NFS_THISCALL SplitHomogeneous_4fb940(void* self, void* first, void* second);
}
namespace nfs::file {
namespace {
struct __attribute__((may_alias)) ModelReference {
    unsigned char unk_00[0xc];
    void* model;
};
struct __attribute__((may_alias)) ModelRecords {
    unsigned char unk_00[0x1b];
    signed char count;
    unsigned char unk_1c[0x64];
    unsigned char* records;
};
static_assert(offsetof(ModelReference, model) == 0xc);
static_assert(offsetof(ModelRecords, count) == 0x1b);
static_assert(offsetof(ModelRecords, records) == 0x80);
void ClearBounds(void* destination) {
    // Four ordered word writes, rather than a wider store: the outputs may
    // overlap each other or the referring object in the original interface.
    for (unsigned offset = 0; offset != 16; offset += 4)
        ::nfs::StoreWord<unsigned>(destination, offset, 0);
}
}
__attribute__((naked, noipa))
void NFS_THISCALL ChunkModelReference::Forward(void*, unsigned) {
    // Both paths of native 501560 return through RET4 after testing the model.
    asm volatile("movl 0xc(%%ecx), %%ecx\n	testl %%ecx, %%ecx\n	ret $4"
        : : : "ecx", "cc", "memory");
}
int NFS_THISCALL ChunkModelReference::SplitBounds(void* self, void* first, void* second) {
    void* const model = static_cast<ModelReference*>(self)->model;
    if (model != nullptr) {
        ::nfs::render::SplitHomogeneous_4fb940(model, first, second);
        return 1;
    }
    ClearBounds(first);
    ClearBounds(second);
    return 0;
}
void* NFS_THISCALL ChunkModelReference::NextRecord(void* self, void* probe) {
    auto* const model = static_cast<ModelRecords*>(static_cast<ModelReference*>(self)->model);
    if (model == nullptr) return nullptr;
    unsigned char* const base = model->records;
    const int count = model->count;
    if (base == nullptr || count == 0) return nullptr;
    if (probe == nullptr) return base;
    const unsigned value = reinterpret_cast<unsigned>(probe);
    if (value < reinterpret_cast<unsigned>(base)) return nullptr;
    const unsigned end = static_cast<unsigned>((count * 5 - 5) * 16) +
                         reinterpret_cast<unsigned>(base);
    if (value >= end) return nullptr;
    return reinterpret_cast<void*>(value + 0x50u);
}
void* NFS_THISCALL ChunkModelReference::FindRecord(void* self, unsigned key) {
    void* const model = static_cast<ModelReference*>(self)->model;
    if (model == nullptr) return nullptr;
    return ::nfs::render::Find_4fbac0(model, key);
}
void* NFS_THISCALL ChunkModelReference::QueryBounds(void* self, void* owner, unsigned mode) {
    alignas(16) unsigned char second[16];
    alignas(16) unsigned char first[16];
    static_cast<::nfs::render::SceneModel*>(owner)->GetBoundingBox(first, second);
    const int classification = static_cast<render::SceneView*>(self)->ClassifyBounds(
        first, second, reinterpret_cast<const void*>(mode));
    // This entry retains its existing pointer-shaped classification word.
    return reinterpret_cast<void*>(static_cast<unsigned>(classification));
}
int NFS_THISCALL ChunkModelReference::HasBounds(void* self, void* owner, unsigned mode) {
    return QueryBounds(self, owner, mode) != nullptr ? 1 : 0;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x00732790, nfs::file::ChunkModelReference::HasBounds);
NFS_DIAGNOSTIC_CODE(0x00732790, nfs::file::ChunkModelReference::HasBounds);

NFS_BIND_CODE(0x00501560, nfs::file::ChunkModelReference::Forward);
NFS_DIAGNOSTIC_CODE(0x00501560, nfs::file::ChunkModelReference::Forward);
NFS_BIND_CODE(0x005015f0, nfs::file::ChunkModelReference::SplitBounds);
NFS_DIAGNOSTIC_CODE(0x005015f0, nfs::file::ChunkModelReference::SplitBounds);
NFS_BIND_CODE(0x00501680, nfs::file::ChunkModelReference::NextRecord);
NFS_DIAGNOSTIC_CODE(0x00501680, nfs::file::ChunkModelReference::NextRecord);
NFS_BIND_CODE(0x005016d0, nfs::file::ChunkModelReference::FindRecord);
NFS_DIAGNOSTIC_CODE(0x005016d0, nfs::file::ChunkModelReference::FindRecord);
NFS_BIND_CODE(0x00502860, nfs::file::ChunkModelReference::QueryBounds);
NFS_DIAGNOSTIC_CODE(0x00502860, nfs::file::ChunkModelReference::QueryBounds);
