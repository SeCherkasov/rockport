#pragma once

#include "game/car/physics/simplerigidbody.h"

namespace nfs::car {
class SimpleBodyContactTable {
public:
    static SimpleBodyContactRow* Row(unsigned index) {
        return reinterpret_cast<SimpleBodyContactRow*>(
            Address() + index * sizeof(SimpleBodyContactRow));
    }
    static void Seed();
    static void Clear();

private:
    static constexpr unsigned capacity = 96;
    static constexpr unsigned rowWords = sizeof(SimpleBodyContactRow) / sizeof(unsigned);
    static constexpr unsigned seedWords = 2;
    static constexpr unsigned tailWords = capacity * rowWords - seedWords;
    static_assert(tailWords == 0x23e);
    static unsigned Address() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<unsigned>(rows_);
#else
        return 0x009378D0u;
#endif
    }
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static SimpleBodyContactRow rows_[capacity];
#endif
};
}  // namespace nfs::car
