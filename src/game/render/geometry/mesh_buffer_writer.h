#pragma once

namespace nfs::render {
struct MeshBuffer;
struct MeshSource;
struct MeshBufferWriterEntries;

class MeshBufferWriter final {
public:
    static void Append(MeshBuffer&, void* const* source, const void* matrix);

private:
    struct Arguments;
    static void AppendBorrowed(MeshBuffer&, Arguments&);
    static void WriteIndices(MeshBuffer&, const MeshSource&);
    static void WriteVertices(MeshBuffer&, const MeshSource&, Arguments&);
    static void WriteIndex(MeshBuffer&, const unsigned short*&, unsigned bias);
    static void WritePosition(MeshBuffer&, const unsigned* words);
    friend struct MeshBufferWriterEntries;
};

}  // namespace nfs::render
