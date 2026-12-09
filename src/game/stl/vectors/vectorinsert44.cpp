#include "game/containers/word_record_range.h"
#include "game/stl/legacy/xlen.h"
#include "game/stl/algorithms/fillrecords.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"

// 0x007110B0, 749 bytes. vector<T>::insert(where, count, value) -- _Insert_n --
// over forty-four-byte elements, one instantiation.
//
// The shape is the one game/stl/vectors/vector.h writes out for the four-byte element,
// and its comment holds the reasoning. What the width changes: max_size() is
// 0xFFFFFFFF/0x2C = 0x05D1745D, every distance is `imul 0x2E8BA2E9; sar edx,3`
// with its sign correction, every size is `imul r,r,0x2C`, and the value is
// lifted into the frame by `rep movsd` of eleven words rather than one `mov`.
// The element has a copy constructor, so uninitialized_copy and
// uninitialized_fill_n come in their five-argument form; the two extra
// arguments are the vector and the dispatch tag, the callee reads neither, and
// cdecl means passing three is the same call.
//
// All nine functions it calls are already ours:
//
//   0x00710370  _Xlen                  ThrowVectorTooLong
//   0x00703B10  uninitialized_copy     stl::CopyElements<0xB>
//   0x00706BD0  uninitialized_fill_n   msvc::FillElevenWordRecords
//   0x0070B5B0  vector::_Ufill         shape21::FillRecordsOurs
//   0x00703610  fill                   shape2::FillBlocks<0xB>
//   0x00706A60  copy_backward          containers::WordRecordRange<11>::MoveBackward
//   0x00702960  allocator::deallocate  shape3::FreeCount<0x2C>
//   0x005D29D0  the pool's allocate    memory::PoolAlloc
//   0x004B68C0  vector::size           shape::SizeOfRange<4, 8, 0x2C>
//
// so every call below is a call to a name. The last of the nine is the one
// place the body differs from vector.h beyond the width: MSVC left size() as a
// call on the one path that grows the buffer and inlined it on the three
// others. It is the same subtraction with the same null guard as Count here,
// and it is written as that subtraction rather than as a call to a template
// that lives in a debt file.
//
// Unlike the twelve-byte instantiation in stl/vectorinsert12.cpp, this one does
// carry the `wanted != 0` guard before the allocation, and the tag it hands the
// pool is null rather than 0x00890F10. Both are read off the bytes; neither is
// a choice.
//
// The deallocate is guarded on _First twice over -- once by the original, right
// above the call, and once inside FreeCount itself. The outer guard is kept
// because it is the original's.
//
// The SEH frame is not reproduced. Its funclet at 0x0071129F hands the fresh
// block back to the pool if a copy constructor throws, and this module is built
// without unwinding. See stl/xlen.cpp.

namespace nfs::shape2 {
// stl/fillblocks.cpp: [first,last) filled with copies of an
// eleven-word block.
template <unsigned Words>
void FillBlocks(unsigned* first, unsigned* last, const unsigned* from);
}  // namespace nfs::shape2

namespace nfs::shape3 {
// stl/freecount.cpp (also in dead/rangecallifbig.cpp): count * Size
// bytes returned to the pool. The vector in ecx is not read.
template <unsigned Size>
void NFS_STDCALL FreeCount(void* block, unsigned count);
}  // namespace nfs::shape3

namespace nfs::shape21 {
// audio/destroythenrelease.cpp: vector::_Ufill -- the fill above, and the
// end of what it filled worked out by the caller rather than taken from its
// answer.
void* NFS_STDCALL FillRecordsOurs(void* dest, unsigned count, void* value);
}  // namespace nfs::shape21

namespace nfs::stl {

// stl/sortshapes.cpp: a half-open range copied element by element, each
// element eleven words wide.
template <unsigned Words>
unsigned char* CopyElements(unsigned char* first, unsigned char* last,
                            unsigned char* out);

namespace {

// The same three pointers game/stl/vectors/vector.h names, over an element this file
// does not know the shape of.
struct Vector44 {
    void* allocator;        // +0x00  std::allocator, empty, never read
    unsigned char* first;   // +0x04  _First
    unsigned char* last;    // +0x08  _Last
    unsigned char* end;     // +0x0c  _End
};

constexpr unsigned kElement = 0x2cu;
constexpr unsigned kMaxSize = 0x05d1745du;

// size() and capacity(), with the null guard the original spells out five
// separate times inside this one body.
unsigned Count(const unsigned char* base, const unsigned char* end) {
    return base != nullptr ? static_cast<unsigned>((end - base) / kElement)
                           : 0u;
}

// The distance from `where` to the end, which the original computes without
// that guard: `where` came in as an argument and the caller has already
// dereferenced it.
unsigned Distance(const unsigned char* from, const unsigned char* to) {
    return static_cast<unsigned>((to - from) / kElement);
}

unsigned* AsWords(unsigned char* p) { return reinterpret_cast<unsigned*>(p); }

}  // namespace

// The vector is taken as a void pointer and cast inside: naming the local
// structure in the signature would put the anonymous namespace into the
// mangled name, and make abi looks the symbol up by name.
void NFS_THISCALL InsertN44_7110b0(void* vector, unsigned char* where,
                                   unsigned count, const void* value) {
    Vector44* const self = static_cast<Vector44*>(vector);

    // The eleven words are lifted out before the capacity is even read, which
    // is the order the original uses and the reason it can be done at all:
    // `value` is allowed to point into the storage that is about to move.
    unsigned held[11];
    for (unsigned word = 0u; word < 11u; ++word) {
        held[word] = static_cast<const unsigned*>(value)[word];
    }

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

        unsigned char* const buffer =
            wanted != 0u ? static_cast<unsigned char*>(
                               memory::PoolAlloc(wanted * kElement, nullptr))
                         : nullptr;

        unsigned char* const hole = CopyElements<0xbu>(self->first, where,
                                                       buffer);
        ::nfs::stl::FillElevenWordRecords(hole, count, held);
        CopyElements<0xbu>(where, self->last, hole + count * kElement);

        // The size is read again here rather than reused, exactly as the
        // original reads it again: nothing above has touched the fields.
        const unsigned filled = Count(self->first, self->last) + count;
        if (self->first != nullptr) {
            ::nfs::shape3::FreeCount<kElement>(self->first,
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
        CopyElements<0xbu>(where, self->last, where + count * kElement);
        ::nfs::shape21::FillRecordsOurs(self->last,
                                        count - Distance(where, self->last),
                                        held);

        unsigned char* const old_last = self->last;
        self->last = old_last + count * kElement;
        ::nfs::shape2::FillBlocks<0xbu>(AsWords(where), AsWords(old_last),
                                        held);
        return;
    }

    // The tail is at least as long as the run. Its last `count` elements are
    // constructed past the old end, the rest slides up over itself, and the
    // hole that opens at `where` is assigned into.
    unsigned char* const last = self->last;
    self->last = CopyElements<0xbu>(last - count * kElement, last, last);
    ::nfs::containers::WordRecordRange<11>::MoveBackward(where, last - count * kElement,
                                            last);
    ::nfs::shape2::FillBlocks<0xbu>(AsWords(where),
                                    AsWords(where + count * kElement), held);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x007110b0, nfs::stl::InsertN44_7110b0);
NFS_DIAGNOSTIC_CODE(0x007110b0, nfs::stl::InsertN44_7110b0);
