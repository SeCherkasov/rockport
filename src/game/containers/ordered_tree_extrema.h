#pragma once

#include "game/containers/ordered_tree.h"

namespace nfs::containers {

// Only the one-byte sentinel position belongs to this policy. It does not
// establish the payload type, allocation size, or complete node layout.
enum class OrderedTreeNilByte : unsigned {
    Byte0F = 0x0f, Byte11 = 0x11, Byte15 = 0x15, Byte19 = 0x19,
    Byte1D = 0x1d, Byte21 = 0x21, Byte25 = 0x25, Byte29 = 0x29
};

struct OrderedTreeExtremumReply {
    OrderedTreeLinks* end;
    unsigned char marker;
};
static_assert(offsetof(OrderedTreeExtremumReply, end) == 0);
static_assert(offsetof(OrderedTreeExtremumReply, marker) == 4);
static_assert(sizeof(OrderedTreeExtremumReply) == 8);

class OrderedTreeExtrema {
public:
    static OrderedTreeLinks* Minimum(OrderedTreeLinks* node, OrderedTreeNilByte nil);
    static OrderedTreeLinks* Maximum(OrderedTreeLinks* node, OrderedTreeNilByte nil);

    // The native fronts additionally publish the terminating link and marker.
    static OrderedTreeLinks* __attribute__((force_align_arg_pointer))
        MinimumWithReply(OrderedTreeLinks*, OrderedTreeNilByte, OrderedTreeExtremumReply*);
    static OrderedTreeLinks* __attribute__((force_align_arg_pointer))
        MaximumWithReply(OrderedTreeLinks*, OrderedTreeNilByte, OrderedTreeExtremumReply*);
};

struct OrderedTreeExtremaEntries {
    template<unsigned Identity> static OrderedTreeLinks* Minimum(OrderedTreeLinks*);
    template<unsigned Identity> static OrderedTreeLinks* Maximum(OrderedTreeLinks*);
};
template<> OrderedTreeLinks* OrderedTreeExtremaEntries::Minimum<0x005df8f0>(OrderedTreeLinks*);
template<> OrderedTreeLinks* OrderedTreeExtremaEntries::Maximum<0x005e0200>(OrderedTreeLinks*);
}  // namespace nfs::containers
