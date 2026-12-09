#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::stl {

// Storage passed to the counted-handle reserve, insert and release entries.
struct FastCountedHandleVector {
    std::uint32_t allocatorStorage;
    unsigned char* first;
    unsigned char* last;
    unsigned char* end;
};
static_assert(sizeof(FastCountedHandleVector) == 0x10);
static_assert(offsetof(FastCountedHandleVector, first) == 0x04);
static_assert(offsetof(FastCountedHandleVector, last) == 0x08);
static_assert(offsetof(FastCountedHandleVector, end) == 0x0c);

class SpareRefNodes {
public:
    static FastCountedHandleVector& Storage() noexcept {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return storage_;
#else
        return *reinterpret_cast<FastCountedHandleVector*>(0x0091ddacu);
#endif
    }

    static bool IsStocked() noexcept { return StockedSlot() != 0; }
    static void MarkStocked() noexcept { StockedSlot() = 1; }

private:
    static volatile std::uint8_t& StockedSlot() noexcept {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return stocked_;
#else
        return *reinterpret_cast<volatile std::uint8_t*>(0x0091dd99u);
#endif
    }

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static FastCountedHandleVector storage_;
    static volatile std::uint8_t stocked_;
#endif
};

}  // namespace nfs::stl
