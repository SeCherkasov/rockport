#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::attrib { struct UGroup; }
namespace nfs::containers {
struct __attribute__((may_alias)) PackedGroupPlanePolicy {
    unsigned flags;
    unsigned high;
    unsigned low;
};
// Native mutates the low byte of the original planes argument while packing.
struct __attribute__((may_alias)) PackedGroupLayoutArguments {
    void* object;
    unsigned* headerBytes;
    unsigned* blockBytes;
    PackedGroupPlanePolicy* planes;
};
static_assert(sizeof(PackedGroupPlanePolicy) == 12);
static_assert(sizeof(PackedGroupLayoutArguments) == 16);
static_assert(offsetof(PackedGroupLayoutArguments, planes) == 12);

class PackedGroupImage {
public:
    static void NFS_THISCALL WriteFlatRecord(void* record, const void* source,
        unsigned payload);
    // Tree operations also serve the original thiscall entry points.
    [[gnu::noipa]] static unsigned NFS_THISCALL MeasureTree(void* node, unsigned* payloadBytes);
    [[gnu::noipa]] static unsigned NFS_THISCALL FlattenTree(void* node, unsigned out,
        unsigned index, unsigned extra);
    [[gnu::noipa]] static unsigned NFS_THISCALL PackTreePlane(void* node, unsigned origin,
        unsigned cursor, unsigned kind, unsigned align, unsigned flag);

    static unsigned Measure(attrib::UGroup* source);
    static unsigned Pack(attrib::UGroup* source, void* object, unsigned* headerBytes,
                          unsigned* blockBytes, PackedGroupPlanePolicy* planes);
    static unsigned PackIncoming(attrib::UGroup* source,
                                 volatile PackedGroupLayoutArguments* arguments);
};
}  // namespace nfs::containers
