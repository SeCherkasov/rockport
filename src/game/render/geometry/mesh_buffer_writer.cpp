#include "game/render/geometry/mesh_buffer_writer.h"
#include "game/render/geometry/mesh_buffers.h"
#include "game/render/geometry/mesh_source.h"
#include "game/render/shaders/shader_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);
}  // namespace nfs::math

namespace nfs::render {
struct __attribute__((may_alias)) MeshBufferWriter::Arguments {
    void* const* volatile source;
    const void* volatile matrix;
};

namespace {
template<class T> volatile T& WordAt(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

bool IsStreamKeySupported(int key) {
    return static_cast<unsigned>(key) < ShaderRegistry::SlotCount;
}

const MeshStreamDescription& Stream(int key) {
    return *reinterpret_cast<const MeshStreamDescription*>(
        ShaderRegistry::ReadVolatile(static_cast<unsigned>(key)));
}
}  // namespace

void MeshBufferWriter::WriteIndex(MeshBuffer& object,
        const unsigned short*& source, unsigned bias) {
    const unsigned value = *source;
    auto* const cursor = static_cast<unsigned short*>(object.indexData);
    const unsigned base = WordAt<unsigned short>(&object, offsetof(MeshBuffer, vertexCount));
    ++source;
    WordAt<unsigned short>(cursor, 0) = static_cast<unsigned short>(value + bias + base);
    // The write can alias the object; advance its published cursor, not a snapshot.
    object.indexData = static_cast<unsigned short*>(object.indexData) + 1;
}

void MeshBufferWriter::WriteIndices(MeshBuffer& object, const MeshSource& source) {
    unsigned bias = 0;
    const MeshPart* previous = nullptr;
    if (source.partCount <= 0) return;
    unsigned offset = 0;
    int index = 0;
    do {
        const auto& part = *reinterpret_cast<const MeshPart*>(
            reinterpret_cast<const unsigned char*>(source.parts) + offset);
        if (part.vertexBytes != 0) {
            if (previous) {
                const MeshStreamDescription* const stream = previous->stream;
                bias += previous->vertexBytes / stream->stride;
            }
            previous = &part;
        }
        const unsigned short* indices = source.indices + part.indexOffset;
        const unsigned triangles = part.triangleCount;
        const unsigned emitted = triangles * 3u;
        if (triangles != 0) {
            unsigned triangle = 0;
            do {
                WriteIndex(object, indices, bias);
                WriteIndex(object, indices, bias);
                WriteIndex(object, indices, bias);
                ++triangle;
            } while (triangle < part.triangleCount);
        }
        object.indexCount = static_cast<int>(static_cast<unsigned>(object.indexCount) + emitted);
        offset += sizeof(MeshPart);
        ++index;
    } while (index < source.partCount);
}

void MeshBufferWriter::WritePosition(MeshBuffer& object, const unsigned* words) {
    // Keep MOV semantics: no extra floating-point load, rounding or NaN conversion.
    WordAt<unsigned>(object.vertexData, 0) = words[0];
    auto* cursor = static_cast<unsigned char*>(object.vertexData) + 4;
    object.vertexData = cursor;
    WordAt<unsigned>(cursor, 0) = words[1];
    cursor = static_cast<unsigned char*>(object.vertexData) + 4;
    object.vertexData = cursor;
    WordAt<unsigned>(cursor, 0) = words[2];
    cursor = static_cast<unsigned char*>(object.vertexData) + 4;
    const unsigned count = object.vertexCount;
    object.vertexData = cursor;
    object.vertexCount = count + 1u;
}

void MeshBufferWriter::WriteVertices(MeshBuffer& object, const MeshSource& source,
        Arguments& arguments) {
    if (source.partCount <= 0) return;
    int lastKey = -1;
    unsigned offset = 0;
    int index = 0;
    do {
        const auto& part = *reinterpret_cast<const MeshPart*>(
            reinterpret_cast<const unsigned char*>(source.parts) + offset);
        const int key = part.streamKey;
        if (lastKey != key) {
            const unsigned bytes = part.vertexBytes;
            lastKey = key;
            if (bytes != 0 && IsStreamKeySupported(key)) {
                const unsigned char* vertex = part.vertexData;
                unsigned remaining = bytes / part.stream->stride;
                const unsigned stride = Stream(key).stride;
                if (static_cast<int>(remaining) > 0) {
                    do {
                        // The transform writes four words, even though the mesh stores three.
                        unsigned placed[4];
                        ::nfs::math::eMulVector3(placed, arguments.matrix, vertex);
                        WritePosition(object, placed);
                        vertex += stride;
                        --remaining;
                    } while (remaining != 0);
                }
            }
        }
        offset += sizeof(MeshPart);
        ++index;
    } while (index < source.partCount);
}

void MeshBufferWriter::AppendBorrowed(MeshBuffer& object, Arguments& arguments) {
    if (object.indexData == nullptr || object.vertexData == nullptr) return;
    const auto& source = *static_cast<const MeshSource*>(*arguments.source);
    WriteIndices(object, source);
    WriteVertices(object, source, arguments);
}

void MeshBufferWriter::Append(MeshBuffer& object, void* const* source,
        const void* matrix) {
    Arguments arguments{source, matrix};
    AppendBorrowed(object, arguments);
}

struct MeshBufferWriterEntries {
    static void Append(MeshBuffer* object, void* arguments) {
        MeshBufferWriter::AppendBorrowed(*object,
            *static_cast<MeshBufferWriter::Arguments*>(arguments));
    }
};

// Native 0x006C9860: thiscall2/RET8. The matrix word is re-read for each transform.
__attribute__((naked, noinline)) void NFS_THISCALL EmitMesh_6c9860(
        [[maybe_unused]] void* self, [[maybe_unused]] void* const* source,
        [[maybe_unused]] const void* matrix) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&MeshBufferWriterEntries::Append));
}
}  // namespace nfs::render

NFS_BIND_CODE(0x006c9860, nfs::render::EmitMesh_6c9860);
NFS_DIAGNOSTIC_CODE(0x006c9860, nfs::render::EmitMesh_6c9860);
