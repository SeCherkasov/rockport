#pragma once

namespace nfs::render { struct MeshBufferLink; }

namespace nfs::world {
struct ShadowMeshSection;

class ShadowMeshBuilder final {
public:
    static void Build(render::MeshBufferLink& destination, ShadowMeshSection&);

private:
    struct Selection;
    struct BufferConstruction;
    static void Select(ShadowMeshSection&, Selection&);
    static bool Measure(void* mesh, unsigned& indices, unsigned& vertices);
    static void ConstructBuffer(void*);
    static void ReleaseUnbuiltBuffer(void*);
    static void WriteSelected(Selection&, void* buffer);
};
}  // namespace nfs::world
