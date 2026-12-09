#include "game/runtime/locale/name_text.h"
#include "game/world/scenery/shadow_mesh_builder.h"
#include "game/render/geometry/mesh_buffers.h"
#include "game/render/geometry/mesh_buffer_writer.h"
#include "game/render/geometry/mesh_source.h"
#include "game/memory/pools/slotpool.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
void* NFS_THISCALL UnpackShortRowsToMatrix(const void* self, void* result);
}
namespace nfs::world {
bool IsKnownName_73d4e0(unsigned key);

namespace {
using namespace ::nfs::render;

struct __attribute__((may_alias)) ShadowMaterial {
    unsigned char unknown00[0x55];
    unsigned char volatile excluded;
};
struct __attribute__((may_alias)) ShadowMaterialSlot {
    unsigned unknown00;
    const ShadowMaterial* volatile material;
};
struct __attribute__((may_alias)) ShadowMesh {
    const MeshSource* volatile source;
    unsigned char unknown04[0x28];
    const ShadowMaterialSlot* volatile materials;
    unsigned char unknown30[0x70];
    char name[1];
};
static_assert(offsetof(ShadowMesh, materials) == 0x2c);
static_assert(offsetof(ShadowMesh, name) == 0xa0);

struct __attribute__((may_alias)) ShadowMeshLink {
    unsigned char unknown00[0xc];
    ShadowMesh* volatile mesh;
};
struct __attribute__((may_alias)) ShadowMeshModel {
    unsigned char unknown00[0x18];
    unsigned volatile key;
    unsigned char unknown1c[0xc];
    ShadowMeshLink* volatile meshLink;
    unsigned char unknown2c[0x1c];
};
static_assert(sizeof(ShadowMeshModel) == 72);
static_assert(offsetof(ShadowMeshModel, meshLink) == 0x28);

struct __attribute__((may_alias)) ShadowMeshInstance {
    unsigned char unknown00[0x18];
    unsigned volatile flags;
    unsigned char unknown1c[4];
    unsigned volatile positionX;
    float volatile positionY;
    float volatile positionZ;
    unsigned char unknown2c[0x12];
    short volatile modelIndex;
};
static_assert(sizeof(ShadowMeshInstance) == 0x40);
static_assert(offsetof(ShadowMeshInstance, modelIndex) == 0x3e);

struct alignas(16) PlacementMatrix { unsigned words[16]; };

template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
MeshBufferListState& CurrentList() {
    return *Global<MeshBufferListState*>(NFS_AT(bss_00982D10));
}

void SetPosition(PlacementMatrix& matrix, const ShadowMeshInstance& instance) {
    // Native y/z use FLD/FSTP (including their exception/NaN semantics), x uses MOV.
    asm volatile("flds %3\n\tflds %4\n\tmovl %5,%%eax\n\tfxch\n\t"
                 "fstps %0\n\tfstps %1\n\tmovl %%eax,%2"
        : "=m"(matrix.words[13]), "=m"(matrix.words[14]), "=m"(matrix.words[12])
        : "m"(instance.positionY), "m"(instance.positionZ), "m"(instance.positionX)
        : "eax", "st", "st(1)", "memory");
    matrix.words[15] = 0x3f800000u;
}
}  // namespace

struct __attribute__((may_alias)) ShadowMeshSection {
    unsigned char unknown00[0xc];
    unsigned volatile modelKey;
    unsigned char unknown10[8];
    const ShadowMeshModel* volatile models;
    unsigned char unknown1c[4];
    ShadowMeshInstance* volatile instances;
    int volatile instanceCount;
};
static_assert(offsetof(ShadowMeshSection, modelKey) == 0xc);
static_assert(offsetof(ShadowMeshSection, models) == 0x18);
static_assert(offsetof(ShadowMeshSection, instances) == 0x20);
static_assert(offsetof(ShadowMeshSection, instanceCount) == 0x24);

struct ShadowMeshBuilder::Selection {
    ShadowMeshInstance* instances[0x1000];
    ShadowMesh* meshes[0x1000];
    int count = 0;
    unsigned indices = 0;
    unsigned vertices = 0;
};

struct ShadowMeshBuilder::BufferConstruction {
    void* storage;
    ShadowMeshSection& section;
    const unsigned& indices;
    const unsigned& vertices;
    MeshBuffer* result;
};

bool ShadowMeshBuilder::Measure(void* storage, unsigned& indices, unsigned& vertices) {
    auto& mesh = *static_cast<ShadowMesh*>(storage);
    const MeshSource& source = *mesh.source;
    const int count = source.partCount;
    if (count <= 0) return false;
    const MeshPart* part = source.parts;
    unsigned localIndices = 0;
    unsigned localVertices = 0;
    for (int index = 0; index < count; ++index, ++part) {
        localIndices += part->indexCount;
        const unsigned bytes = part->vertexBytes;
        if (bytes != 0) localVertices += bytes / part->stream->stride;
        const int kind = part->streamKey;
        if (kind != 0 && kind != 3 && kind != 5 && kind != 1 && kind != 6)
            return false;
        const unsigned materialIndex = part->materialIndex;
        const ShadowMaterial* const material = mesh.materials[materialIndex].material;
        if (material == nullptr || material->excluded == 1) return false;
    }
    indices += localIndices;
    vertices += localVertices;
    return true;
}

void ShadowMeshBuilder::Select(ShadowMeshSection& section, Selection& selection) {
    if (section.instanceCount <= 0) return;
    int index = 0;
    unsigned offset = 0;
    do {
        auto& instance = *reinterpret_cast<ShadowMeshInstance*>(
            reinterpret_cast<unsigned char*>(section.instances) + offset);
        const short modelIndex = instance.modelIndex;
        const ShadowMeshModel& model = section.models[modelIndex];
        if (!IsKnownName_73d4e0(model.key)) {
            const unsigned flags = instance.flags;
            if ((flags & 0x40000000u) == 0 && (flags & 0x300000u) != 0) {
                ShadowMeshLink* const link = model.meshLink;
                if (link != nullptr) {
                    ShadowMesh* const mesh = link->mesh;
                    if (mesh != nullptr) {
                        if (Measure(mesh, selection.indices, selection.vertices)) {
                            selection.instances[selection.count] = &instance;
                            selection.meshes[selection.count] = mesh;
                            ++selection.count;
                        }
                        if (runtime::LocaleNameText::ComparePrefix(mesh->name,
                                reinterpret_cast<const char*>(NFS_AT(rdata_008AFB78)), 6) == 0)
                            instance.flags = instance.flags | 0x10u;
                    }
                }
            }
        }
        ++index;
        offset += sizeof(ShadowMeshInstance);
    } while (index < section.instanceCount);
}

void ShadowMeshBuilder::ConstructBuffer(void* payload) {
    auto& construction = *static_cast<BufferConstruction*>(payload);
    if (construction.storage != nullptr)
        construction.result = &MeshBuffers::Initialize(
            *static_cast<MeshBuffer*>(construction.storage), construction.section.modelKey,
            construction.indices, construction.vertices);
    construction.storage = nullptr;
}

void ShadowMeshBuilder::ReleaseUnbuiltBuffer(void* payload) {
    auto& construction = *static_cast<BufferConstruction*>(payload);
    if (construction.storage != nullptr) {
        auto* const pool = CurrentList().pool;
        memory::ObjPool::ReleaseObjectTo(reinterpret_cast<memory::ObjPool*>(pool), construction.storage);
    }
}

void ShadowMeshBuilder::WriteSelected(Selection& selection, void* storage) {
    auto& buffer = *static_cast<MeshBuffer*>(storage);
    for (int index = 0; index < selection.count; ++index) {
        ShadowMeshInstance& instance = *selection.instances[index];
        PlacementMatrix matrix;
        math::UnpackShortRowsToMatrix(&instance, &matrix);
        SetPosition(matrix, instance);
        MeshBufferWriter::Append(buffer,
            reinterpret_cast<void* const*>(selection.meshes[index]), &matrix);
        instance.flags = instance.flags | 0x4000000u;
    }
}

void ShadowMeshBuilder::Build(MeshBufferLink& destination, ShadowMeshSection& section) {
    Selection selection;
    Select(section, selection);
    if (static_cast<int>(selection.indices) <= 0 ||
        static_cast<int>(selection.vertices) <= 0 ||
        Global<int>(NFS_AT(data_00901830)) <= 0) return;
    // Both capacities are held across allocation, like native EDI/ESI.
    const unsigned indices = selection.indices;
    const unsigned vertices = selection.vertices;
    void* const storage = CurrentList().pool->Allocate();
    BufferConstruction construction{storage, section, indices, vertices, nullptr};
    // Only the constructor is protected; native deactivates cleanup before Lock.
    platform::RunWithRuntimeCleanup(ConstructBuffer, ReleaseUnbuiltBuffer, &construction);
    MeshBuffer& buffer = *construction.result;
    MeshBuffers::Lock(buffer);
    WriteSelected(selection, &buffer);
    MeshBuffers::Unlock(buffer);
    MeshBufferList::Append(destination, buffer);
}

void NFS_THISCALL BuildMeshBuffers_6d7c40(void* self, void* section) {
    ShadowMeshBuilder::Build(*static_cast<MeshBufferLink*>(self),
                            *static_cast<ShadowMeshSection*>(section));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x006d7c40, nfs::world::BuildMeshBuffers_6d7c40);
NFS_DIAGNOSTIC_CODE(0x006d7c40, nfs::world::BuildMeshBuffers_6d7c40);
