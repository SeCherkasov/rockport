#pragma once

#include <cstddef>

namespace nfs::world {

// Published RN node records have a variable list of WORD segment indexes at +12.
struct __attribute__((packed, may_alias)) RoadJunction {
    unsigned char unk_00[0x10];
    unsigned char connectionCount;
    unsigned char unk_11;
    unsigned char unk_12[0x0e];

    unsigned short SegmentIndex(unsigned slot) const {
        using Half = unsigned short __attribute__((may_alias));
        const unsigned address = reinterpret_cast<unsigned>(this) + 0x12u + slot * 2u;
        return *reinterpret_cast<const volatile Half*>(address);
    }
};

// Only the connection and classification fields of each 22-byte RN segment.
struct __attribute__((packed, may_alias)) RoadSegmentConnection {
    unsigned short startNode;
    unsigned short endNode;
    unsigned char unk_04[4];
    unsigned short code;
    unsigned char flags;
    unsigned char unk_0b[0x0b];

    unsigned short EndNode(int end) const {
        using Half = unsigned short __attribute__((may_alias));
        const unsigned address = reinterpret_cast<unsigned>(this)
            + static_cast<unsigned>(end) * 2u;
        return *reinterpret_cast<const volatile Half*>(address);
    }
};
static_assert(sizeof(RoadJunction) == 0x20);
static_assert(offsetof(RoadJunction, connectionCount) == 0x10);
static_assert(offsetof(RoadJunction, unk_12) == 0x12);
static_assert(sizeof(RoadSegmentConnection) == 0x16);
static_assert(offsetof(RoadSegmentConnection, code) == 8);
static_assert(offsetof(RoadSegmentConnection, flags) == 0x0a);

} // namespace nfs::world
