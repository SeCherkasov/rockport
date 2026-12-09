#include "game/stl/vectors/vector.h"

#include "game/stl/legacy/xlen.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"

// 0x00712300, 300 bytes. vector::reserve(n) once more, and the only thing
// that separates it from the twenty-one in stl/vectorreserve.cpp is the width
// of the element: forty-four bytes rather than four.
//
// The width is not read off a structure, it is read off the arithmetic. Every
// count in the body is a signed division of a pointer difference by 0x2C --
// `imul 0x2E8BA2E9; sar edx,3` and the sign correction, three times over --
// and every size is a multiplication by 0x2C. The guard at the head is against
// 0x05D1745D, which is 0xFFFFFFFF/0x2C: max_size() for this element and
// nothing else.
//
// Everything above that follows stl/vectorreserve.cpp and its reasoning:
// the test is against capacity and not size, so reserving less than is already
// there is not a shrink; the block is asked for only when the count is
// non-zero; the elements are copied into the new block before the old one is
// freed; and the free is handed a size in bytes because this call goes
// straight to the pool rather than through the allocator.
//
// The copy is 0x00706D10, ours as stl::CopyElements<0xb> -- eleven words is
// the same forty-four bytes. The original hands it five arguments and the
// callee reads three; the two extra are the vector and the count left over in
// a register, and cdecl means passing three is the same call.
//
// _Xlen here is 0x00710370, ours as ThrowLengthError<0x0089290C, 0x12>, which
// is exactly what ThrowVectorTooLong spells. The original's SEH frame is not
// reproduced, for the reason stl/xlen.cpp writes out: the funclet it names is
// compiled against the original's own stack layout, and this module has no
// unwinding.

namespace nfs::stl {

// stl/sortshapes.cpp: a half-open range copied element by element, each
// element `Words` words wide.
template <unsigned Words>
unsigned char* CopyElements(unsigned char* first, unsigned char* last,
                            unsigned char* out);

namespace {

// The same three pointers game/stl/vectors/vector.h names, over an element this file
// does not know the shape of. Kept separate from Vector because that one types
// its pointers on the four-byte element.
struct WideVector {
    void* allocator;        // +0x00  std::allocator, empty, never read
    unsigned char* first;   // +0x04
    unsigned char* last;    // +0x08
    unsigned char* end;     // +0x0c
};

constexpr unsigned kElement = 0x2cu;
constexpr unsigned kMaxSize = 0x05d1745du;

// size() and capacity(), with the STL's own null guard: an empty vector
// answers zero without subtracting anything.
unsigned Count(const unsigned char* base, const unsigned char* end) {
    return base != nullptr
               ? static_cast<unsigned>((end - base) / kElement)
               : 0u;
}

}  // namespace

// The vector is taken as a void pointer and cast inside: naming the local
// structure in the signature would put the anonymous namespace into the
// mangled name, and make abi looks the symbol up by name.
void NFS_THISCALL Reserve44_712300(void* vector, unsigned count) {
    WideVector* const self = static_cast<WideVector*>(vector);

    if (count > kMaxSize) {
        ::nfs::stl::ThrowVectorTooLong();
    }
    if (Count(self->first, self->end) >= count) {
        return;
    }

    unsigned char* const buffer =
        count != 0 ? static_cast<unsigned char*>(
                         memory::PoolAlloc(count * kElement, nullptr))
                   : nullptr;
    CopyElements<0xbu>(self->first, self->last, buffer);

    const unsigned size = Count(self->first, self->last);
    if (self->first != nullptr) {
        memory::PoolFree(self->first, Count(self->first, self->end) * kElement,
                         nullptr);
    }
    self->end = buffer + count * kElement;
    self->last = buffer + size * kElement;
    self->first = buffer;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00712300, nfs::stl::Reserve44_712300);
NFS_DIAGNOSTIC_CODE(0x00712300, nfs::stl::Reserve44_712300);
