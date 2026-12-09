#include "game/stl/legacy/xlen.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

// vector::reserve(n) at the two element widths the earlier batches did not
// reach: forty bytes at 0x0077F970 (308 bytes) and forty-eight at 0x0077FBB0
// (312). Both are thiscall with `ret 0x4` and one stack argument.
//
// The shape is stl/vectorreserve44.cpp's and its comment holds the reasoning:
// the test is against capacity and not size, so reserving less than is already
// there is not a shrink; the block is asked for only when the count is
// non-zero; the elements are copied into the new block before the old one is
// freed; and the free is handed a size in bytes, because both bodies go
// straight to the pool at 0x005D0370 rather than through the allocator.
//
// The width is not read off a structure, it is read off the arithmetic:
//
//   width   max_size    distance divide           element scale
//   40      0x06666666  `imul 0x66666667; sar 4`  `lea r,[r+r*4]; shl r,3`
//   48      0x05555555  `imul 0x2AAAAAAB; sar 3`  `lea r,[r+r*2]; shl r,4`
//
// and the literal each body compares the count against at its head is that
// max_size, which is the second, independent reading of the same number.
//
// The two copies, 0x00772790 and 0x007727C0, are both ours as
// stl::CopyElements -- ten and twelve words are the same forty and forty-eight
// bytes. The original hands each five arguments and the callee reads three;
// the two extra are the vector and the count left over in a register, and
// cdecl means passing three is the same call. Both _Xlen entries, 0x0077D4A0
// and 0x0077D580, are ours as ThrowLengthError<0x0089290C, 0x12>, which is
// what ThrowVectorTooLong spells.
//
// Neither SEH frame is reproduced. Each funclet -- 0x0077FA8B and 0x0077FCCF --
// hands the fresh block back on a throw this module cannot produce; see
// stl/xlen.cpp.

namespace nfs::stl {

// stl/sortshapes.cpp: a half-open range copied element by element, each
// element `Words` words wide.
template <unsigned Words>
unsigned char* CopyElements(unsigned char* first, unsigned char* last,
                            unsigned char* out);

namespace {

// The same three pointers game/stl/vectors/vector.h names, over an element this file
// does not know the shape of.
struct WideVector {
    void* allocator;        // +0x00  std::allocator, empty, never read
    unsigned char* first;   // +0x04
    unsigned char* last;    // +0x08
    unsigned char* end;     // +0x0c
};

// size() and capacity(), with the STL's own null guard: an empty vector
// answers zero without subtracting anything.
template <unsigned Words>
unsigned Count(const unsigned char* base, const unsigned char* end) {
    return base != nullptr
               ? static_cast<unsigned>((end - base) / (Words * 4u))
               : 0u;
}

template <unsigned Words, unsigned MaxSize>
void NFS_THISCALL ReserveWide(void* vector, unsigned count) {
    constexpr unsigned kElement = Words * 4u;
    WideVector* const self = static_cast<WideVector*>(vector);

    if (count > MaxSize) {
        ::nfs::stl::ThrowVectorTooLong();
    }
    if (Count<Words>(self->first, self->end) >= count) {
        return;
    }

    unsigned char* const buffer =
        count != 0u ? static_cast<unsigned char*>(
                          memory::PoolAlloc(count * kElement, nullptr))
                    : nullptr;
    CopyElements<Words>(self->first, self->last, buffer);

    const unsigned size = Count<Words>(self->first, self->last);
    if (self->first != nullptr) {
        memory::PoolFree(self->first,
                         Count<Words>(self->first, self->end) * kElement,
                         nullptr);
    }
    self->end = buffer + count * kElement;
    self->last = buffer + size * kElement;
    self->first = buffer;
}

}  // namespace

// The vector is taken as a void pointer and cast inside: naming the local
// structure in the signature would put the anonymous namespace into the
// mangled name, and make abi looks the symbol up by name.

// 0x0077F970, 308 bytes. Forty-byte element.
void NFS_THISCALL Reserve40_77f970(void* vector, unsigned count) {
    ReserveWide<0xau, 0x06666666u>(vector, count);
}

// 0x0077FBB0, 312 bytes. Forty-eight-byte element.
void NFS_THISCALL Reserve48_77fbb0(void* vector, unsigned count) {
    ReserveWide<0xcu, 0x05555555u>(vector, count);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0077f970, nfs::stl::Reserve40_77f970);
NFS_DIAGNOSTIC_CODE(0x0077f970, nfs::stl::Reserve40_77f970);
NFS_BIND_CODE(0x0077fbb0, nfs::stl::Reserve48_77fbb0);
NFS_DIAGNOSTIC_CODE(0x0077fbb0, nfs::stl::Reserve48_77fbb0);
