#pragma once
#include <cstddef>
#include <cstdint>
namespace nfs::stl {
// Runtime header only; dynamically loaded tree nodes have separate provenance.
struct StaticTreeHeader {
    std::uint8_t unk_00[4];
    void* field_04;
    std::uint32_t field_08;
};
static_assert(offsetof(StaticTreeHeader, field_04) == 4);
static_assert(offsetof(StaticTreeHeader, field_08) == 8);
static_assert(sizeof(StaticTreeHeader) == 12);
}  // namespace nfs::stl
