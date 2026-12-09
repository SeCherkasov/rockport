#pragma once

#include <cstddef>

namespace nfs::render {

struct __attribute__((may_alias)) ReplacementTextureRecord {
    unsigned originalKey;
    unsigned replacementKey;
    unsigned textureAddress;
};

static_assert(offsetof(ReplacementTextureRecord, textureAddress) == 8);
static_assert(sizeof(ReplacementTextureRecord) == 12);

// A model holds one registration; the table's storage belongs to its caller.
// Registrations share the original 16-bit reference count and record count.
class ReplacementTextureTables {
public:
    static void Add(void* table, unsigned short count);
    static void Remove(void* table);
    static void Invalidate(unsigned textureAddress);
    static void Rebase();
};

}  // namespace nfs::render
