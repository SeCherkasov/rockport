#include "game/containers/pair_range.h"
#include "core/hook.h"
#include "core/original.h"

#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/xlen.h"

// vector::reserve(n) over the eight-byte element: 0x004382F0, 0x00438430,
// 0x0050B720, 0x00682D70 and 0x00711F30.
//
// All five instances use PairRange::CopyForward with the same three consumed
// words. The trailing allocator and dispatch tag are unread by that operation.
//
// The limit is half the one the four-byte element gets: 0x1FFFFFFF elements
// of eight bytes rather than 0x3FFFFFFF of four.
//
// The exception frame is not reproduced. It stands over the block between the
// allocation and the three stores, and this module is built without unwinding.

namespace nfs::stl {

// stl/rangeops.cpp
struct Pair;

namespace {

struct Vector8 {
    void*          allocator;  // +0x00  std::allocator, empty, never read
    unsigned char* first;      // +0x04  _First
    unsigned char* last;       // +0x08  _Last
    unsigned char* end;        // +0x0c  _End
};

// max_size() for an eight-byte element: 0xFFFFFFFF / 8.
constexpr unsigned kVector8MaxSize = 0x1fffffffu;

// size() and capacity(), with the null guard the original spells out.
unsigned Span8(const unsigned char* base, const unsigned char* end) {
    return base != nullptr ? static_cast<unsigned>((end - base) / 8) : 0u;
}

Pair* AsPair(unsigned char* p) { return reinterpret_cast<Pair*>(p); }

}  // namespace

void NFS_THISCALL Reserve8(Vector8* self, unsigned count) {
    if (count > kVector8MaxSize) {
        ::nfs::stl::ThrowVectorTooLong();
    }
    if (Span8(self->first, self->end) >= count) {
        return;
    }

    unsigned char* const buffer =
        count != 0u ? static_cast<unsigned char*>(
                          memory::PoolAlloc(count * 8u, nullptr))
                    : nullptr;
    ::nfs::containers::PairRange::CopyForward(AsPair(self->first), AsPair(self->last),
                              AsPair(buffer));

    const unsigned size = Span8(self->first, self->last);
    if (self->first != nullptr) {
        memory::PoolFree(self->first, Span8(self->first, self->end) * 8u,
                         nullptr);
    }
    self->end = buffer + count * 8u;
    self->last = buffer + size * 8u;
    self->first = buffer;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x004382f0, nfs::stl::Reserve8);
NFS_DIAGNOSTIC_CODE(0x004382f0, nfs::stl::Reserve8);
NFS_BIND_CODE(0x00438430, nfs::stl::Reserve8);
NFS_DIAGNOSTIC_CODE(0x00438430, nfs::stl::Reserve8);
NFS_BIND_CODE(0x0050b720, nfs::stl::Reserve8);
NFS_DIAGNOSTIC_CODE(0x0050b720, nfs::stl::Reserve8);
NFS_BIND_CODE(0x00682d70, nfs::stl::Reserve8);
NFS_DIAGNOSTIC_CODE(0x00682d70, nfs::stl::Reserve8);
NFS_BIND_CODE(0x00711f30, nfs::stl::Reserve8);
NFS_DIAGNOSTIC_CODE(0x00711f30, nfs::stl::Reserve8);
