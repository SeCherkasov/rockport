#pragma once

#include "core/opaque.h"

#include <cstddef>
#include <cstdint>

namespace nfs::car {

struct CarPartCullGeometry {
    struct Direction {
        float xyz[3];
        std::uint32_t unk_0c;
    };

    struct __attribute__((may_alias)) Row {
        std::uint32_t partIndex;
        const char* name;
        std::uint32_t kind;
        volatile int directionCount;
        Direction directions[3];
        float planeLimits[3];
        std::uint32_t unk_4c;
    };

    static constexpr unsigned rowCount = 11;
    static constexpr unsigned rowStride = sizeof(Row);

    // The comparison build reads the stock image; native builds own these rows.
    static unsigned RowAddress(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        const auto base = reinterpret_cast<unsigned>(rows_);
#else
        constexpr unsigned base = 0x00905040u;
#endif
        return base + index * rowStride;
    }

    static Row& UncheckedRow(unsigned index) {
        return *reinterpret_cast<Row*>(RowAddress(index));
    }

    static unsigned char* CountCell(unsigned index) {
        return ::nfs::OpaqueAt<unsigned char>(RowAddress(index) + offsetof(Row, directionCount));
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static Row rows_[rowCount];
#endif
};
static_assert(sizeof(CarPartCullGeometry::Direction) == 0x10);
static_assert(CarPartCullGeometry::rowStride == 0x50);
static_assert(CarPartCullGeometry::rowCount * CarPartCullGeometry::rowStride == 0x370);
static_assert(offsetof(CarPartCullGeometry::Row, name) == 0x04);
static_assert(offsetof(CarPartCullGeometry::Row, kind) == 0x08);
static_assert(offsetof(CarPartCullGeometry::Row, directionCount) == 0x0c);
static_assert(offsetof(CarPartCullGeometry::Row, directions) == 0x10);
static_assert(offsetof(CarPartCullGeometry::Row, planeLimits) == 0x40);
static_assert(offsetof(CarPartCullGeometry::Row, unk_4c) == 0x4c);

}  // namespace nfs::car
