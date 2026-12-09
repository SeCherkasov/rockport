#include "core/original.h"
#include "game/stl/legacy/xlen.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"

// 0x006E3BC0, 301 bytes. vector::reserve(n) once more. stl/vectorreserve.cpp
// holds the same member for the four-byte element and its comment holds the
// reasoning; this is that function with a twelve-byte element.
//
// The width is read off the arithmetic and nothing else. Every count in the
// body is a signed division of a pointer difference by twelve -- the
// `imul 0x2AAAAAAB; sar edx,1` and its sign correction, three times over --
// and every size is `lea r,[r+r*2]; shl r,2`. The guard at the head is against
// 0x15555555, which is 0xFFFFFFFF/12: max_size() for this element and nothing
// else.
//
// The zero-count arm the four-byte and forty-four-byte copies carry is not
// here, and it is not missing either: the test above it is `jae`, so a count
// of zero has already returned by the time the block is asked for.
//
// The copy is 0x006DA000, ours as stl::CopyTriples -- three words is the same
// twelve bytes. The original hands it five arguments and the callee reads
// three; the two extra are the vector and the count left over in registers,
// and cdecl means passing three is the same call.
//
// _Xlen here is 0x006E3270, ours as ThrowLengthError<0x0089290C, 0x12>, which
// is what ThrowVectorTooLong spells.
//
// The SEH frame is not reproduced. It stands over the block between the
// allocation and the three stores -- its funclet at 0x006E3CD4 hands the fresh
// block back to the pool if a copy throws -- and this module is built without
// unwinding, for the reason stl/xlen.cpp writes out.

namespace nfs::stl {

// stl/sortshapes.cpp: a half-open range of twelve-byte elements copied one at
// a time, three words each.
unsigned char* CopyTriples(unsigned char* first, unsigned char* last,
                           unsigned char* out);

namespace {

// The same three pointers game/stl/vectors/vector.h names, over an element this file
// does not know the shape of.
struct Vector12 {
    void* allocator;        // +0x00  std::allocator, empty, never read
    unsigned char* first;   // +0x04  _First
    unsigned char* last;    // +0x08  _Last
    unsigned char* end;     // +0x0c  _End
};

constexpr unsigned kElement = 0xcu;
constexpr unsigned kMaxSize = 0x15555555u;

// size() and capacity(), with the null guard the original spells out: an empty
// vector answers zero without subtracting anything.
unsigned Count(const unsigned char* base, const unsigned char* end) {
    return base != nullptr ? static_cast<unsigned>((end - base) / kElement)
                           : 0u;
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CopyTriplesFn = decltype(::nfs::stl::CopyTriples);

// The vector is taken as a void pointer and cast inside: naming the local
// structure in the signature would put the anonymous namespace into the
// mangled name, and make abi looks the symbol up by name.
void NFS_THISCALL Reserve12_6e3bc0(void* vector, unsigned count) {
    Vector12* const self = static_cast<Vector12*>(vector);

    if (count > kMaxSize) {
        ::nfs::stl::ThrowVectorTooLong();
    }
    if (Count(self->first, self->end) >= count) {
        return;
    }

    unsigned char* const buffer = static_cast<unsigned char*>(
        memory::PoolAlloc(count * kElement, nullptr));
    ::nfs::Named<CopyTriplesFn>(&::nfs::stl::CopyTriples)(self->first, self->last, buffer);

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

NFS_BIND_CODE(0x006e3bc0, nfs::stl::Reserve12_6e3bc0);
NFS_DIAGNOSTIC_CODE(0x006e3bc0, nfs::stl::Reserve12_6e3bc0);
