#pragma once

#include "core/original.h"

namespace nfs::attrib {

struct TypeEntry {
    unsigned key;
    void* handler;
};
static_assert(sizeof(TypeEntry) == 8);
static_assert(__builtin_offsetof(TypeEntry, key) == 0);
static_assert(__builtin_offsetof(TypeEntry, handler) == 4);

struct TypeRegistry {
    TypeEntry* items;
    unsigned capacity;
    unsigned count;

    TypeRegistry* Initialize(unsigned capacity);
    void ReleaseStorage();
    static TypeRegistry* Delete(TypeRegistry* registry, unsigned flags);
    static TypeRegistry* Acquire();
    static void Shutdown();
};
static_assert(sizeof(TypeRegistry) == 0x0c);
static_assert(__builtin_offsetof(TypeRegistry, items) == 0);
static_assert(__builtin_offsetof(TypeRegistry, capacity) == 4);
static_assert(__builtin_offsetof(TypeRegistry, count) == 8);

inline unsigned TypeKeyOf(const TypeRegistry* types, unsigned index) {
    return index < types->count ? types->items[index].key : 0u;
}

TypeRegistry* NFS_THISCALL ReserveTypes(TypeRegistry* self, unsigned capacity);
TypeRegistry* InitTypes();
void* NFS_THISCALL DestructTypes(TypeRegistry* self, unsigned flags);
void ShutdownTypes();

}  // namespace nfs::attrib
