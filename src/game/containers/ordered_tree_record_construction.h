#pragma once

#include "game/containers/ordered_tree.h"

namespace nfs::containers {

using OrderedTreeRecordWord = unsigned __attribute__((may_alias));

struct __attribute__((may_alias)) OrderedTreeRecordValue {
    volatile OrderedTreeRecordWord first;
    volatile OrderedTreeRecordWord second;
};

// Borrowed original argument cells: later reads may overlap earlier stores.
struct __attribute__((may_alias)) OrderedTreeRecordConstruction {
    OrderedTreeLinks* volatile left;
    OrderedTreeLinks* volatile parent;
    OrderedTreeLinks* volatile right;
    const volatile OrderedTreeRecordValue* volatile value;
    volatile unsigned char color;
    unsigned char padding[3];
};

// The common two-word record prefix, not an allocation-size claim.
struct __attribute__((may_alias)) OrderedTreeRecord {
    OrderedTreeLinks links;
    OrderedTreeRecordValue value;
    volatile unsigned char color;
    volatile unsigned char isEnd;

    OrderedTreeRecord* ConstructFrom(
        const volatile OrderedTreeRecordConstruction& incoming);
};

static_assert(sizeof(OrderedTreeRecordValue) == 0x8);
static_assert(sizeof(OrderedTreeRecordConstruction) == 0x14);
static_assert(offsetof(OrderedTreeRecordConstruction, parent) == 0x4);
static_assert(offsetof(OrderedTreeRecordConstruction, right) == 0x8);
static_assert(offsetof(OrderedTreeRecordConstruction, value) == 0xc);
static_assert(offsetof(OrderedTreeRecordConstruction, color) == 0x10);
static_assert(offsetof(OrderedTreeRecord, value) == 0xc);
static_assert(offsetof(OrderedTreeRecord, color) == 0x14);
static_assert(offsetof(OrderedTreeRecord, isEnd) == 0x15);
static_assert(sizeof(OrderedTreeRecord) == 0x18);

} // namespace nfs::containers
