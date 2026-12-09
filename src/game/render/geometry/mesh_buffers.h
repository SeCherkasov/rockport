#pragma once

#include <cstddef>

namespace nfs::memory { struct SlotPool; }

namespace nfs::render {
struct SceneView;
struct MeshBufferEntries;
struct MeshBufferListEntries;

struct __attribute__((may_alias)) MeshBufferLink {
    MeshBufferLink* volatile next;
    MeshBufferLink* volatile previous;
};

// Proven prefix of the pooled mesh object. Its allocation size is not inferred.
struct __attribute__((may_alias)) MeshBuffer {
    void* volatile dispatch;
    unsigned char unknown04[0xc];
    MeshBufferLink link;
    unsigned volatile modelKey;
    unsigned char unknown1c[4];
    float volatile colour[4];
    int volatile indexCount;
    void* volatile indices;
    void* volatile indexData;
    unsigned volatile indexCapacity;
    unsigned volatile vertexCount;
    void* volatile vertexData;
    void* volatile vertices;
    unsigned volatile vertexCapacity;
};
static_assert(sizeof(MeshBufferLink) == 8);
static_assert(offsetof(MeshBuffer, link) == 0x10);
static_assert(offsetof(MeshBuffer, modelKey) == 0x18);
static_assert(offsetof(MeshBuffer, colour) == 0x20);
static_assert(offsetof(MeshBuffer, indexCount) == 0x30);
static_assert(offsetof(MeshBuffer, indices) == 0x34);
static_assert(offsetof(MeshBuffer, indexData) == 0x38);
static_assert(offsetof(MeshBuffer, indexCapacity) == 0x3c);
static_assert(offsetof(MeshBuffer, vertexCount) == 0x40);
static_assert(offsetof(MeshBuffer, vertexData) == 0x44);
static_assert(offsetof(MeshBuffer, vertices) == 0x48);
static_assert(offsetof(MeshBuffer, vertexCapacity) == 0x4c);

class MeshBuffers final {
public:
    static MeshBuffer& Initialize(MeshBuffer&, unsigned modelKey,
        const volatile unsigned& indexCapacity, const volatile unsigned& vertexCapacity);
    static void Lock(MeshBuffer&);
    static void Draw(MeshBuffer&);
    static void Unlock(MeshBuffer&);
    static void Release(MeshBuffer&);
    static MeshBuffer* Destroy(MeshBuffer&, const volatile unsigned& flags);

private:
    static void AssignColour(MeshBuffer&);
};

struct __attribute__((may_alias)) MeshBufferKey {
    unsigned char unknown00[0xc];
    unsigned volatile modelKey;
};

struct __attribute__((may_alias)) MeshBufferListState {
    MeshBufferLink head;
    memory::SlotPool* volatile pool;
};
static_assert(sizeof(MeshBufferListState) == 0xc);
static_assert(offsetof(MeshBufferListState, pool) == 8);

class MeshBufferList final {
public:
    static MeshBufferListState* Create();
    static MeshBufferListState& Initialize(MeshBufferListState&);
    static void Shutdown(MeshBufferListState&);
    static MeshBufferListState* Destroy(MeshBufferListState&, const volatile unsigned& flags);
    static void Clear(MeshBufferLink& head);
    static void Draw(MeshBufferLink& head, SceneView& view);
    static void Remove(MeshBufferLink& head, const MeshBufferKey& key);
    static void Append(MeshBufferLink& head, MeshBuffer& object);

private:
    struct Construction;
    struct HeapConstruction;
    static void InitializeAllocatedList(void*);
    static void ReleaseUnbuiltList(void*);
    static void CreatePoolAndCallbacks(void*);
    static void UnwindConstruction(void*);
    static void ClosePool(void*);
    static void ClearAfterPool(void*);
    struct DrawArguments;
    static void DrawBorrowed(MeshBufferLink&, DrawArguments&);
    static void Begin(void* shader, DrawArguments&);
    static void DrawObjects(MeshBufferLink&);
    static void End(void* shader);
    friend struct MeshBufferEntries;
};

}  // namespace nfs::render
