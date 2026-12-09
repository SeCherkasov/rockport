#pragma once

#include <cstddef>

namespace nfs::render {

// File-backed mesh records. Unused bytes retain their original layout.
struct __attribute__((may_alias)) MeshStreamDescription {
    unsigned char unknown00[8];
    unsigned volatile stride;
};

struct __attribute__((may_alias)) MeshPart {
    unsigned char unknown00[0x18];
    unsigned char volatile materialIndex;
    unsigned char unknown19[0x17];
    int volatile streamKey;
    const MeshStreamDescription* volatile stream;
    unsigned char unknown38[8];
    unsigned volatile triangleCount;
    unsigned volatile indexOffset;
    unsigned char unknown48[4];
    const unsigned char* volatile vertexData;
    unsigned volatile vertexBytes;
    unsigned char unknown54[8];
    unsigned volatile indexCount;
    unsigned char unknown60[8];
};
static_assert(sizeof(MeshPart) == 0x68);
static_assert(offsetof(MeshPart, materialIndex) == 0x18);
static_assert(offsetof(MeshPart, streamKey) == 0x30);
static_assert(offsetof(MeshPart, stream) == 0x34);
static_assert(offsetof(MeshPart, triangleCount) == 0x40);
static_assert(offsetof(MeshPart, indexOffset) == 0x44);
static_assert(offsetof(MeshPart, vertexData) == 0x4c);
static_assert(offsetof(MeshPart, vertexBytes) == 0x50);
static_assert(offsetof(MeshPart, indexCount) == 0x5c);

struct __attribute__((may_alias)) MeshSource {
    unsigned char unknown00[0x10];
    int volatile partCount;
    const MeshPart* volatile parts;
    unsigned char unknown18[0xc];
    const unsigned short* volatile indices;
};
static_assert(offsetof(MeshSource, partCount) == 0x10);
static_assert(offsetof(MeshSource, parts) == 0x14);
static_assert(offsetof(MeshSource, indices) == 0x24);

}  // namespace nfs::render
