#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

// Ring heads contain only these two links, not the remaining node fields.
struct SearchNodeLink {
    SearchNodeLink* volatile next;
    SearchNodeLink* volatile previous;
};

// Witnessed prefix through byte 0x11. Its trailing padding says nothing
// about the pool's allocation extent; no sizeof-based allocation is implied.
struct SearchNode {
    SearchNodeLink links;
    volatile short parent_slot;
    volatile short incoming_link;
    volatile short road_index;
    volatile unsigned short travelled_cost;
    volatile unsigned short estimated_cost;

    // Physical thiscall: five raw stack words, EAX self, RET20.
    static SearchNode* NFS_THISCALL Setup(SearchNode* self, SearchNode* parent,
                                         const void* road, int link,
                                         float cost, float estimate);
};

static_assert(sizeof(SearchNodeLink) == 8);
static_assert(offsetof(SearchNodeLink, next) == 0);
static_assert(offsetof(SearchNodeLink, previous) == 4);
static_assert(offsetof(SearchNode, links) == 0);
static_assert(offsetof(SearchNode, parent_slot) == 8);
static_assert(offsetof(SearchNode, incoming_link) == 0xa);
static_assert(offsetof(SearchNode, road_index) == 0xc);
static_assert(offsetof(SearchNode, travelled_cost) == 0xe);
static_assert(offsetof(SearchNode, estimated_cost) == 0x10);

} // namespace nfs::world
