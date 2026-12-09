#pragma once
#include "core/original.h"

namespace nfs::containers {
struct __attribute__((may_alias)) PackedGroupRelocationArguments {
    unsigned mode;
    void* pages;
    void** target;
    unsigned flat;
};
struct __attribute__((may_alias)) PackedGroupResolveArguments {
    void* group;
    unsigned flag;
    unsigned flat;
};
static_assert(sizeof(PackedGroupRelocationArguments) == 16);
static_assert(sizeof(PackedGroupResolveArguments) == 12);

// Resolves a packed node tree through a page map or a flat relocation base.
class PackedGroupRelocation {
public:
    static void* NFS_THISCALL RelocateNode(void* node, void* pages);
    static void* Apply(unsigned mode, void* pages, void** target, unsigned flat);
    static void* ApplyIncoming(const volatile PackedGroupRelocationArguments* arguments);
    static void* Resolve(void* group, unsigned flag, unsigned flat);
    static void* ResolveIncoming(volatile PackedGroupResolveArguments* arguments);
};
}  // namespace nfs::containers
