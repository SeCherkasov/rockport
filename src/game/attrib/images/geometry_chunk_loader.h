#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::attrib {

struct __attribute__((may_alias)) GeometryChunk {
    unsigned identifier;
    volatile unsigned payload_bytes;
};
static_assert(sizeof(GeometryChunk) == 8);
static_assert(offsetof(GeometryChunk, payload_bytes) == 4);

// Serialized element prefix used by the geometry loader. Unknown words keep
// their position; native shader/material objects remain external boundaries.
struct __attribute__((may_alias)) GeometryElement {
    unsigned char unk_00[0x30];
    volatile unsigned shader_index;
    void* volatile shader;
    unsigned char unk_38[0x14];
    volatile unsigned vertex_data;
    volatile unsigned vertex_bytes;
    void* volatile vertex_buffer;
    volatile unsigned vertex_count;
    unsigned unk_5c;
    char* volatile name;
    void* volatile material;
};
static_assert(sizeof(GeometryElement) == 0x68);
static_assert(offsetof(GeometryElement, shader_index) == 0x30);
static_assert(offsetof(GeometryElement, shader) == 0x34);
static_assert(offsetof(GeometryElement, vertex_data) == 0x4c);
static_assert(offsetof(GeometryElement, vertex_bytes) == 0x50);
static_assert(offsetof(GeometryElement, vertex_buffer) == 0x54);
static_assert(offsetof(GeometryElement, vertex_count) == 0x58);
static_assert(offsetof(GeometryElement, name) == 0x60);
static_assert(offsetof(GeometryElement, material) == 0x64);

struct __attribute__((may_alias)) GeometryNode {
    GeometryNode* volatile next;
    GeometryNode* volatile previous;
    unsigned unk_08;
    volatile signed char field_0c;
    unsigned char unk_0d[3];
    volatile int element_count;
    GeometryElement* volatile elements;
    unsigned unk_18;
    unsigned unk_1c;
    volatile unsigned field_20;
    volatile unsigned index_data;
    void* volatile index_buffer;
    volatile unsigned index_count;
};
static_assert(sizeof(GeometryNode) == 0x30);
static_assert(offsetof(GeometryNode, previous) == 4);
static_assert(offsetof(GeometryNode, field_0c) == 0xc);
static_assert(offsetof(GeometryNode, element_count) == 0x10);
static_assert(offsetof(GeometryNode, elements) == 0x14);
static_assert(offsetof(GeometryNode, field_20) == 0x20);
static_assert(offsetof(GeometryNode, index_data) == 0x24);
static_assert(offsetof(GeometryNode, index_buffer) == 0x28);
static_assert(offsetof(GeometryNode, index_count) == 0x2c);

// Only the first word of the containing ObjectPackage object is observed here.
struct __attribute__((may_alias)) GeometryTarget {
    GeometryNode* volatile geometry;
};
static_assert(sizeof(GeometryTarget) == 4);
static_assert(offsetof(GeometryTarget, geometry) == 0);

class GeometryChunkLoader final {
public:
    static int NFS_THISCALL Load(GeometryTarget* target, GeometryChunk* block);

private:
    struct LoadState;
    static void Run(void* payload);
    static void Cleanup(void* payload);
    static void CleanupOne(void* payload);
};

}  // namespace nfs::attrib
