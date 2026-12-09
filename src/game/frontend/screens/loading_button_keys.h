#pragma once

#include "core/original.h"

namespace nfs::frontend {

struct LoadingButtonKeys {
    static constexpr unsigned rows = 17;
    static constexpr unsigned columns = 5;

    static const volatile unsigned* Cell(unsigned row, unsigned column) {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<const volatile unsigned*>(
            0x0091d278u + (row * columns + column) * sizeof(unsigned));
#else
        if (row >= rows || column >= columns) return &noKey;
        return &keys[row][column];
#endif
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static inline constinit unsigned keys[rows][columns]{};
    static_assert(sizeof(keys) == 0x154);
    static constexpr unsigned noKey = 0;
#endif
};

}  // namespace nfs::frontend
