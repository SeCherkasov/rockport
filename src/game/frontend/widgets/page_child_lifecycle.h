#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::frontend {

// Only the linkage prefix is shared by the two circular rings in 5305B0.
// This prefix and the byte at item+0x49 do not establish a complete child type.
struct __attribute__((may_alias)) FEPageChildLink {
    FEPageChildLink* next;
    FEPageChildLink* previous;
};

struct __attribute__((may_alias)) FEPageChildPrefix {
    unsigned table;
    FEPageChildLink links;
};

inline FEPageChildPrefix* PageChildFromLink(FEPageChildLink* link) {
    return link != nullptr
        ? reinterpret_cast<FEPageChildPrefix*>(reinterpret_cast<std::uintptr_t>(link) - 4u)
        : nullptr;
}

static_assert(sizeof(FEPageChildLink) == 8);
static_assert(sizeof(FEPageChildPrefix) == 0xc);
static_assert(offsetof(FEPageChildPrefix, table) == 0);
static_assert(offsetof(FEPageChildPrefix, links) == 4);
static_assert(offsetof(FEPageChildLink, next) == 0);
static_assert(offsetof(FEPageChildLink, previous) == 4);

}  // namespace nfs::frontend
