#include "game/memory/pools/fast_memory.h"
#include "core/original.h"
#include "game/stl/legacy/xlen.h"
#include "game/stl/algorithms/fillrecords.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"

// 0x006E3400, 741 bytes. vector<T>::insert(where, count, value) -- _Insert_n --
// over twelve-byte elements, one instantiation.
//
// The shape is the one game/stl/vectors/vector.h writes out for the four-byte element,
// and its comment holds the reasoning: the value is copied into a local before
// anything moves, because the caller may hand in a reference into the vector's
// own storage; then three cases, in the order the original tests them.
//
// What the element width changes, and nothing else does: max_size() is
// 0xFFFFFFFF/12 = 0x15555555 rather than /4, every distance is
// `imul 0x2AAAAAAB; sar edx,1` with its sign correction rather than `sar 2`,
// and the element has a copy constructor, so uninitialized_copy and
// uninitialized_fill_n are reached in their general five-argument form instead
// of the three-argument specialisation. The two extra arguments are the vector
// and the dispatch tag, the callee reads neither, and cdecl means passing
// three is the same call.
//
// All nine functions this instantiation calls are already ours:
//
//   0x006E3270  _Xlen                  ThrowVectorTooLong
//   0x006DA040  uninitialized_copy     stl::CopyTriples
//   0x006DD990  uninitialized_fill_n   msvc::FillThreeWordRecords
//   0x006E28C0  vector::_Ufill         shape19::FillBlocksThenEnd<0xC, Fill>
//   0x006CEA30  fill                   stl::FillTriples
//   0x006CEB40  copy_backward          stl::CopyBackward12
//   0x006CC3F0  allocator::deallocate  memory::FastMem::ReleaseTaggedTripleWordArray
//   0x005D29D0  the pool's allocate    memory::PoolAlloc
//   0x006CC1D0  vector::size           shape::SizeOfRange<4, 8, 0xC>
//
// so every call below is a call to a name. The last of the nine is the one
// place this body differs from vector.h beyond the width: MSVC left size()
// as a call on the one path that grows the buffer and inlined it on the three
// others. It is the same subtraction with the same null guard as Count here,
// and it is written as that subtraction rather than as a call to a template
// that lives in a debt file.
//
// Two arms the four-byte family carries are absent here, and neither is
// missing. There is no `wanted != 0` guard before the allocation: by the time
// that path is taken, wanted is at least size + count and count is at least
// one. And there is no zero guard before the deallocate: the original tests
// _First against null itself, right above it.
//
// The SEH frame is not reproduced. Its funclets -- 0x006E35E1 at the head of
// the grown buffer and the state word the body walks through 0, 2 and -1 --
// hand the fresh block back to the pool if a copy constructor throws, and this
// module is built without unwinding. See stl/xlen.cpp.

namespace nfs::shape19 {
// stl/fillblocksthenend.cpp: vector::_Ufill -- the fill above, and the end
// of what it filled worked out by the caller rather than taken from its
// answer. The vector goes in ecx and is not read, which is why the shape is
// stdcall.
template <unsigned Elem, void* (*Target)(void*, unsigned, const void*)>
void* NFS_STDCALL FillBlocksThenEnd(void* dest, unsigned count,
                                    const void* value);
}  // namespace nfs::shape19

namespace nfs::stl {

// stl/sortshapes.cpp: a half-open range of twelve-byte elements copied one at
// a time.
unsigned char* CopyTriples(unsigned char* first, unsigned char* last,
                           unsigned char* out);

// stl/heapshapes.cpp: the twelve-byte element, and the two range shapes over
// it. The type is named there at namespace scope so that these two keep
// external linkage; only the name is needed here.
struct Triple;
Triple* FillTriples(Triple* first, Triple* last, const Triple* value);
Triple* CopyBackward12(Triple* first, Triple* last, Triple* dest_end);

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

// size() and capacity(), with the null guard the original spells out four
// separate times inside this one body.
unsigned Count(const unsigned char* base, const unsigned char* end) {
    return base != nullptr ? static_cast<unsigned>((end - base) / kElement)
                           : 0u;
}

// The distance from `where` to the end, which the original computes without
// the null guard the other three distances carry: `where` came in as an
// argument and the caller has already dereferenced it.
unsigned Distance(const unsigned char* from, const unsigned char* to) {
    return static_cast<unsigned>((to - from) / kElement);
}

Triple* AsTriple(unsigned char* p) { return reinterpret_cast<Triple*>(p); }
const Triple* AsTriple(const unsigned* p) {
    return reinterpret_cast<const Triple*>(p);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CopyBackward12Fn = decltype(::nfs::stl::CopyBackward12);
using CopyTriplesFn = decltype(::nfs::stl::CopyTriples);
using FillTriplesFn = decltype(::nfs::stl::FillTriples);

// The vector is taken as a void pointer and cast inside: naming the local
// structure in the signature would put the anonymous namespace into the
// mangled name, and make abi looks the symbol up by name.
void NFS_THISCALL InsertN12_6e3400(void* vector, unsigned char* where,
                                   unsigned count, const void* value) {
    Vector12* const self = static_cast<Vector12*>(vector);

    // The three words are lifted out before the capacity is even read, which
    // is the order the original uses and the reason it can be done at all:
    // `value` is allowed to point into the storage that is about to move.
    unsigned held[3];
    held[0] = static_cast<const unsigned*>(value)[0];
    held[1] = static_cast<const unsigned*>(value)[1];
    held[2] = static_cast<const unsigned*>(value)[2];

    const unsigned capacity = Count(self->first, self->end);
    if (count == 0u) {
        return;
    }
    if (kMaxSize - Count(self->first, self->last) < count) {
        ::nfs::stl::ThrowVectorTooLong();
    }

    const unsigned size = Count(self->first, self->last);
    if (capacity < size + count) {
        // Grow by half, unless that overflows max_size, in which case start
        // from nothing; then take whatever is actually needed if it is more.
        unsigned wanted = kMaxSize - capacity / 2u < capacity
                              ? 0u
                              : capacity + capacity / 2u;
        if (wanted < size + count) {
            wanted = size + count;
        }

        unsigned char* const buffer = static_cast<unsigned char*>(
            memory::PoolAlloc(wanted * kElement, nullptr));

        unsigned char* const hole = ::nfs::Named<CopyTriplesFn>(&::nfs::stl::CopyTriples)(
            self->first, where, buffer);
        ::nfs::stl::FillThreeWordRecords(hole, count, held);
        ::nfs::Named<CopyTriplesFn>(&::nfs::stl::CopyTriples)(where, self->last,
                                           hole + count * kElement);

        // The size is read again here rather than reused, exactly as the
        // original reads it again: nothing above has touched the fields.
        const unsigned filled = Count(self->first, self->last) + count;
        if (self->first != nullptr) {
            ::nfs::memory::FastMem::ReleaseTaggedTripleWordArray(self->first,
                                     Count(self->first, self->end));
        }

        self->end = buffer + wanted * kElement;
        self->last = buffer + filled * kElement;
        self->first = buffer;
        return;
    }

    if (Distance(where, self->last) < count) {
        // The tail is shorter than the run being inserted. It moves up into
        // raw storage; the part of the run that lands past the old end is
        // constructed there, and only the part that lands inside the old
        // elements is assigned.
        ::nfs::Named<CopyTriplesFn>(&::nfs::stl::CopyTriples)(where, self->last,
                                           where + count * kElement);
        ::nfs::shape19::FillBlocksThenEnd<kElement, &::nfs::stl::FillThreeWordRecords>(
            self->last, count - Distance(where, self->last), held);

        unsigned char* const old_last = self->last;
        self->last = old_last + count * kElement;
        ::nfs::Named<FillTriplesFn>(&::nfs::stl::FillTriples)(AsTriple(where), AsTriple(old_last),
                                           AsTriple(held));
        return;
    }

    // The tail is at least as long as the run. Its last `count` elements are
    // constructed past the old end, the rest slides up over itself, and the
    // hole that opens at `where` is assigned into.
    unsigned char* const last = self->last;
    self->last = ::nfs::Named<CopyTriplesFn>(&::nfs::stl::CopyTriples)(last - count * kElement,
                                                    last, last);
    ::nfs::Named<CopyBackward12Fn>(&::nfs::stl::CopyBackward12)(AsTriple(where),
                                          AsTriple(last - count * kElement),
                   AsTriple(last));
    ::nfs::Named<FillTriplesFn>(&::nfs::stl::FillTriples)(AsTriple(where),
                                       AsTriple(where + count * kElement),
                AsTriple(held));
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006e3400, nfs::stl::InsertN12_6e3400);
NFS_DIAGNOSTIC_CODE(0x006e3400, nfs::stl::InsertN12_6e3400);
