#pragma once

#include <cstddef>

namespace nfs::frontend {

struct ShapeMemoryAllocator {
    const void* volatile table;
    unsigned volatile references;

    static ShapeMemoryAllocator& Shared();
    void Initialize();
    void RestoreBaseTable();
};

static_assert(offsetof(ShapeMemoryAllocator, references) == 4);
static_assert(sizeof(ShapeMemoryAllocator) == 8);

}  // namespace nfs::frontend
