#pragma once

#include <cstddef>

namespace nfs::frontend {

struct FEPackageFactory {
    const char* name;
    void (*handler)();

    static FEPackageFactory* FindByHash(unsigned hash);
};
static_assert(sizeof(FEPackageFactory) == 8);
static_assert(offsetof(FEPackageFactory, handler) == 4);

}  // namespace nfs::frontend
