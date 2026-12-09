#pragma once
#include "game/file/bfile_records.h"

namespace nfs::file {
class BFileCache {
public:
    static CacheEntry* Touch(const char* name);
    static CacheEntry* ConstructEntry(void* storage, const char* name,
                                     void* backend, unsigned lengthBits);
    static CacheEntry* Create(const char* name, void* backend, unsigned lengthBits);
    static void DestroyEntry(CacheEntry* entry);
    static bool EvictOne();
    static void EvictUnused();
    static void Drop(const char* name);
};
}  // namespace nfs::file
