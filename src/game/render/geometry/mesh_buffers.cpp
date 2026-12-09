#include "game/render/shaders/xbox360_parameters.h"
#include "platform/render/materials.h"
#include "game/render/original_data/render_historical_records.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/geometry/mesh_buffers.h"
#include "game/render/scene/scene_view.h"
#include "game/memory/pools/objpool.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return At<T>(reinterpret_cast<void*>(address), 0);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}
void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }
void* DispatchTable() { return reinterpret_cast<void*>(NFS_AT(meshBufferDispatch)); }
MeshBuffer* Owner(MeshBufferLink* link) {
    return link ? reinterpret_cast<MeshBuffer*>(reinterpret_cast<unsigned char*>(link) -
                                               offsetof(MeshBuffer, link)) : nullptr;
}
float PaletteValue(unsigned address) {
    const long double value = Global<float>(address);
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st");
    return result;
}
using ShaderAction = void NFS_THISCALL(void*);
using DeleteObject = void* NFS_THISCALL(void*, unsigned);
}  // namespace

MeshBuffer& MeshBuffers::Initialize(MeshBuffer& object, unsigned modelKey,
        const volatile unsigned& indexCapacity, const volatile unsigned& vertexCapacity) {
    using namespace ::nfs::platform::render;
    object.modelKey = modelKey;
    const unsigned vertices = vertexCapacity;
    object.vertexCapacity = vertices;
    object.dispatch = DispatchTable();
    object.indexCount = 0;
    CreateBuffer(Device(), vertices * 12u, false, const_cast<void**>(&object.vertices));
    // Native reads the second argument only after vertex allocation returns.
    const unsigned indices = indexCapacity;
    object.indexCapacity = indices;
    CreateBuffer(Device(), indices * 2u, false, const_cast<void**>(&object.indices));
    AssignColour(object);
    return object;
}

void MeshBuffers::AssignColour(MeshBuffer& object) {
    unsigned count = Global<unsigned>(NFS_AT(bss_0098856C));
    if (static_cast<int>(count) % 8 == 7) ++count;
    if (static_cast<int>(count) % 8 == 0) ++count;
    for (unsigned component = 0; component != 3; ++component)
        object.colour[component] = PaletteValue((count & (1u << component))
            ? NFS_AT(sharedUnitAndBaseInterface) : NFS_AT(sharedFloatZero));
    Global<unsigned>(NFS_AT(bss_0098856C)) = count + 1u;
    At<unsigned>(&object, 0x2c) = 0x3f800000u;
}

void MeshBuffers::Lock(MeshBuffer& object) {
    void* const indices = object.indices;
    object.indexCount = 0;
    object.indexData = nullptr;
    object.vertexCount = 0;
    object.vertexData = nullptr;
    if (indices != nullptr)
        ::nfs::platform::render::MapBuffer(indices, 0, 0, const_cast<void**>(&object.indexData), ::nfs::platform::render::MapAccess::Write);
    void* const vertices = object.vertices;
    if (vertices != nullptr)
        ::nfs::platform::render::MapBuffer(vertices, 0, 0, const_cast<void**>(&object.vertexData), ::nfs::platform::render::MapAccess::Write);
}

void MeshBuffers::Draw(MeshBuffer& object) {
    using namespace ::nfs::platform::render;
    void* const vertices = object.vertices;
    if (vertices == nullptr || object.indices == nullptr) return;
    SetStreamSource(Device(), 0, vertices, 0, 12);
    if (object.indexCount == 0) return;
    void* const indices = object.indices;
    SetIndices(Device(), indices);
    const int count = object.indexCount;
    void* const device = Device();
    const unsigned verticesInUse = object.vertexCount;
    SubmitIndexed(device, ::nfs::platform::render::gpu::Primitive::Triangles, 0, 0, (static_cast<unsigned>(count / 3)) * 3u, 0, verticesInUse);
}

void MeshBuffers::Unlock(MeshBuffer& object) {
    void* const indices = object.indices;
    if (indices != nullptr) ::nfs::platform::render::UnlockBuffer(indices);
    void* const vertices = object.vertices;
    object.indexData = nullptr;
    if (vertices != nullptr) ::nfs::platform::render::UnlockBuffer(vertices);
    object.vertexData = nullptr;
}

void MeshBuffers::Release(MeshBuffer& object) {
    void* const vertices = object.vertices;
    object.dispatch = DispatchTable();
    if (vertices != nullptr) ::nfs::platform::render::ReleaseObject(vertices);
    void* const indices = object.indices;
    if (indices != nullptr) ::nfs::platform::render::ReleaseObject(indices);
}

MeshBuffer* MeshBuffers::Destroy(MeshBuffer& object, const volatile unsigned& flags) {
    Release(object);
    if ((flags & 1u) != 0) {
        void* const manager = Global<void*>(NFS_AT(bss_00982D10));
        auto* const pool = At<::nfs::memory::ObjPool*>(manager, 8);
        ::nfs::memory::ObjPool::ReleaseObjectTo(pool, &object);
    }
    return &object;
}

struct __attribute__((may_alias)) MeshBufferList::DrawArguments {
    SceneView* volatile view;
};

void MeshBufferList::Begin(void* shader, DrawArguments& arguments) {
    using namespace ::nfs::platform::render;
    Slot<ShaderAction>(shader, 4)(shader);
    void* const declaration = At<void*>(shader, 0x4c);
    SetVertexDeclaration(Device(), declaration);
    unsigned passes;
    ::nfs::render::BeginMaterialWithXbox360Parameters(At<Material*>(shader, 0x48), &passes, 0);
    BeginMaterialPass(At<Material*>(shader, 0x48), 0);
    SceneView* const view = arguments.view;
    FrameMatrices::Publish(DefaultWorldTransform(),
                               At<int>(view, 4));
    CommitMaterial(At<Material*>(shader, 0x48));
}

void MeshBufferList::DrawObjects(MeshBufferLink& head) {
    MeshBuffer* const end = Owner(&head);
    MeshBuffer* object = Owner(head.next);
    while (object != end) {
        MeshBuffers::Draw(*object);
        if (Global<unsigned char>(NFS_AT(bss_00988570)) != 0) break;
        object = Owner(object->link.next);
    }
}

void MeshBufferList::End(void* shader) {
    using namespace ::nfs::platform::render;
    EndMaterialPass(At<Material*>(shader, 0x48));
    Slot<ShaderAction>(shader, 8)(shader);
    EndMaterial(At<Material*>(shader, 0x48));
    void* const device = Device();
    Global<void*>(NFS_AT(bss_00982C80)) = nullptr;
    SetPipelineProperty(device, gpu::PipelineProperty::Cull, static_cast<unsigned>(gpu::CullMode::Clockwise));
}

void MeshBufferList::DrawBorrowed(MeshBufferLink& head, DrawArguments& arguments) {
    if (head.next == &head) return;
    const bool shadows = Global<unsigned>(NFS_AT(bss_00982C08)) != 0;
    void* shader = ShaderRegistry::ReadVolatile(20);
    if (!shadows) shader = ShaderRegistry::ReadVolatile(29);
    Global<void*>(NFS_AT(bss_00982C80)) = shader;
    Begin(shader, arguments);
    DrawObjects(head);
    End(shader);
}

void MeshBufferList::Draw(MeshBufferLink& head, SceneView& view) {
    DrawArguments arguments{&view};
    DrawBorrowed(head, arguments);
}

void MeshBufferList::Append(MeshBufferLink& head, MeshBuffer& object) {
    MeshBufferLink* const node = &object.link;
    MeshBufferLink* const previous = head.previous;
    previous->next = node;
    head.previous = node;
    node->previous = previous;
    node->next = &head;
}

void MeshBufferList::Remove(MeshBufferLink& head, const MeshBufferKey& key) {
    MeshBuffer* const end = Owner(&head);
    MeshBuffer* object = Owner(head.next);
    while (object != end) {
        if (object->modelKey == key.modelKey) {
            MeshBufferLink* const next = object->link.next;
            MeshBufferLink* const previous = object->link.previous;
            previous->next = next;
            next->previous = previous;
            Slot<DeleteObject>(object, 0)(object, 1);
            return;
        }
        object = Owner(object->link.next);
    }
}

struct MeshBufferEntries {
    struct __attribute__((may_alias)) InitializeArguments {
        unsigned volatile modelKey;
        unsigned volatile indexCapacity;
        unsigned volatile vertexCapacity;
    };
    __attribute__((used, noinline)) static void* Initialize(
            MeshBuffer* object, InitializeArguments* arguments) {
        const unsigned key = arguments->modelKey;
        return &MeshBuffers::Initialize(*object, key, arguments->indexCapacity,
                                       arguments->vertexCapacity);
    }
    __attribute__((used, noinline)) static void* Destroy(
            MeshBuffer* object, const volatile unsigned* flags) {
        return MeshBuffers::Destroy(*object, *flags);
    }
    __attribute__((used, noinline)) static void DrawList(
            MeshBufferLink* head, MeshBufferList::DrawArguments* arguments) {
        MeshBufferList::DrawBorrowed(*head, *arguments);
    }
};

__attribute__((naked, noinline)) void* NFS_THISCALL ConstructMeshBuffers_6d7b30(
        [[maybe_unused]] void* self, [[maybe_unused]] unsigned modelKey,
        [[maybe_unused]] unsigned indices, [[maybe_unused]] unsigned vertices) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $12"
                 :: "i"(&MeshBufferEntries::Initialize));
}
void NFS_THISCALL LockMeshBuffers_6c9810(void* self) {
    MeshBuffers::Lock(*static_cast<MeshBuffer*>(self));
}
void NFS_THISCALL DrawMeshBuffers_6c9aa0(void* self) {
    MeshBuffers::Draw(*static_cast<MeshBuffer*>(self));
}
void NFS_THISCALL TearDownObject_6d7c10(void* self) {
    MeshBuffers::Release(*static_cast<MeshBuffer*>(self));
}
__attribute__((naked, noinline)) void* NFS_THISCALL DestroyObject_6dc3c0(
        [[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&MeshBufferEntries::Destroy));
}
__attribute__((naked, noinline)) void NFS_THISCALL DrawMeshList_6d7f70(
        [[maybe_unused]] void* self, [[maybe_unused]] void* view) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&MeshBufferEntries::DrawList));
}
void NFS_THISCALL RemoveMeshBuffers_6d7f10(void* self, void* key) {
    MeshBufferList::Remove(*static_cast<MeshBufferLink*>(self),
                           *static_cast<MeshBufferKey*>(key));
}
}  // namespace nfs::render

NFS_BIND_CODE(0x006d7b30, nfs::render::ConstructMeshBuffers_6d7b30);
NFS_DIAGNOSTIC_CODE(0x006d7b30, nfs::render::ConstructMeshBuffers_6d7b30);
NFS_BIND_CODE(0x006c9810, nfs::render::LockMeshBuffers_6c9810);
NFS_DIAGNOSTIC_CODE(0x006c9810, nfs::render::LockMeshBuffers_6c9810);
NFS_BIND_CODE(0x006c9aa0, nfs::render::DrawMeshBuffers_6c9aa0);
NFS_DIAGNOSTIC_CODE(0x006c9aa0, nfs::render::DrawMeshBuffers_6c9aa0);
NFS_BIND_CODE(0x006d7c10, nfs::render::TearDownObject_6d7c10);
NFS_DIAGNOSTIC_CODE(0x006d7c10, nfs::render::TearDownObject_6d7c10);
NFS_BIND_CODE(0x006dc3c0, nfs::render::DestroyObject_6dc3c0);
NFS_DIAGNOSTIC_CODE(0x006dc3c0, nfs::render::DestroyObject_6dc3c0);
NFS_BIND_CODE(0x006d7f70, nfs::render::DrawMeshList_6d7f70);
NFS_DIAGNOSTIC_CODE(0x006d7f70, nfs::render::DrawMeshList_6d7f70);
NFS_BIND_CODE(0x006d7f10, nfs::render::RemoveMeshBuffers_6d7f10);
NFS_DIAGNOSTIC_CODE(0x006d7f10, nfs::render::RemoveMeshBuffers_6d7f10);
