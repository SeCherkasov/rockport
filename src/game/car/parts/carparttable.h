#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::car {

// A loaded catalogue node, not the static database sentinel. The lookup at
// 0x00747CD8/DB reads its part count/base; 0x00747DB4 follows the next link.
// 0x00756B79/7B initializes the two links. Other table payloads stay opaque.
struct CarPartTablePrefix {
    void* next;
    void* previous;
    unsigned char unk_08[0x2c];
    void* parts;
    std::uint32_t part_count;
};
static_assert(sizeof(void*) == 4);
static_assert(offsetof(CarPartTablePrefix, next) == 0x00);
static_assert(offsetof(CarPartTablePrefix, previous) == 0x04);
static_assert(offsetof(CarPartTablePrefix, parts) == 0x34);
static_assert(offsetof(CarPartTablePrefix, part_count) == 0x38);
static_assert(sizeof(CarPartTablePrefix) == 0x3c);

// Original IMUL/ADD/LEA uses 32-bit address arithmetic even for a corrupt
// count or a cursor at the end of the address space. This is not a bound.
inline unsigned char* CarPartAddress(void* base, std::uint32_t offset) {
    return reinterpret_cast<unsigned char*>(
        reinterpret_cast<std::uint32_t>(base) + offset);
}

}  // namespace nfs::car
