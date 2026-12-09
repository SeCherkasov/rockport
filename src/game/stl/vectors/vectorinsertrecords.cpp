#include "game/memory/pools/fast_memory.h"
#include "game/containers/word_record_range.h"
#include "game/stl/legacy/xlen.h"
#include "game/stl/algorithms/fillrecords.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

// 0x00437210 (826 bytes), 0x00437A70 (758 bytes) and 0x00436F10 (758 bytes):
// three more instantiations of
// vector<T>::insert(where, count, value) -- _Insert_n -- one over a twenty-eight
// byte element and one over a twelve-byte one.
//
// The algorithm is the one game/stl/vectors/vector.h writes out for the four-byte
// element and game/stl/vectors/vectorinsert12.cpp writes out for 0x006E3400, and the
// reasoning in both holds here unchanged: the value is lifted into a local
// before anything moves, because the caller is allowed to hand in a reference
// into the vector's own storage, and then three cases in the order the original
// tests them.
//
// The two bodies differ only in the element width and in which copy of each
// helper MSVC instantiated beside them, so the body below is written once and
// the width and the nine helpers are handed to it through an Ops class -- the
// same shape vector.h uses for its VectorOps. What the width changes, and
// nothing else does: max_size() is 0xFFFFFFFF/28 = 0x9249249 against
// 0xFFFFFFFF/12 = 0x15555555; every distance is the signed magic multiply the
// original spells out (`imul 0x92492493; add edx,edi; sar edx,4` against
// `imul 0x2AAAAAAB; sar edx,1`); and the lifted value is seven words against
// three.
//
// All eighteen functions the two instantiations reach are already ours:
//
//   0x00435C70 / 0x00435DC0  _Xlen                 stl::ThrowLengthError<...>
//   0x0040F5D0 / 0x0040F630  uninitialized_copy    containers::WordRecordRange<7>::CopyForward,
//                                                  stl::CopyTriples
//   0x0041DD40 / 0x0041DDA0  uninitialized_fill_n  stl::FillRecords_41dd40,
//                                                  msvc::FillThreeWordRecords
//   0x0042D2D0 / 0x0042D300  vector::_Ufill        shape21::FillRecordsTagged,
//                                                  shape19::FillBlocksThenEnd
//   0x0041D620 / 0x0040E9A0  fill                  containers::WordRecordRange<7>::Fill,
//                                                  stl::FillTriples
//   0x0040F170 / 0x0040F200  copy_backward         containers::WordRecordRange<7>::MoveBackward,
//                                                  stl::CopyBackward12
//   0x0040CAC0 / 0x0040CD00  allocator::deallocate shape3::FreeCount<0x1c>,
//                                                  memory::FastMem::ReleaseTripleWordArray
//   0x0040BB30 / 0x0040BBC0  vector::size          shape25::CountRecords<4,8>,
//                                                  shape::SizeOfRange<4,8,0xc>
//   0x005D29D0               the pool's allocate   memory::PoolAlloc
//
// Both twelve-byte instantiations use the same typed range operations. The
// retail copy, fill and backward-move targets are pairwise byte-identical.
//
// size() is the one place the original is inconsistent with itself, and the
// inconsistency is reproduced rather than smoothed over: MSVC inlined the
// subtraction at the four places that only read it and left the fifth -- the
// one that settles how big the new buffer has to be -- as a call. Both spellings
// are below, each where the original has it.
//
// Two arms are present here that 0x006E3400 does without, and both are the
// original's: `wanted != 0` is tested before the allocation (0x0043734B and
// 0x00437B74), and _First is tested before the deallocate (0x004373F0 and
// 0x00437C15).
//
// The SEH frame is not reproduced. Its funclets -- 0x0043743F and 0x00437C62 at
// the head of the grown buffer, and the state word each body walks through 0, 2
// and -1 -- hand the fresh block back to the pool if a copy constructor throws,
// and this module is built without unwinding. See stl/xlen.cpp.

namespace nfs::stl {
// stl/recordscan.cpp: seven words written `count` times.
void* FillRecords_41dd40(void* destination, unsigned count, const void* source);
}  // namespace nfs::stl

namespace nfs::shape3 {
// stl/freecount.cpp (identical copy in dead/rangecallifbig.cpp): count *
// Size bytes back to the pool.
template <unsigned Size>
void NFS_STDCALL FreeCount(void* block, unsigned count);
}  // namespace nfs::shape3

namespace nfs::shape25 {
// stl/copywordsbackward.cpp: how many twenty-eight byte records lie between two
// fields of the holder, zero when the first of them is null.
template <unsigned Begin, unsigned End>
int NFS_THISCALL CountRecords(void* self);
}  // namespace nfs::shape25

namespace nfs::shape {
// world/rangeshapes.cpp: the same count over an arbitrary stride.
template <unsigned Begin, unsigned End, unsigned Stride>
int NFS_THISCALL SizeOfRange(void* self);
}  // namespace nfs::shape

namespace nfs::shape21 {
// stl/copywordsbackward.cpp: vector::_Ufill over the record -- the fill
// reached by address in its five-argument form, and the end of what it
// filled worked out by the caller. The vector goes in ecx and is not read,
// which is why the shape is stdcall.
template <unsigned Elem, unsigned Target>
void* NFS_STDCALL FillRecordsTagged(void* dest, unsigned count, void* value);
}  // namespace nfs::shape21

namespace nfs::shape19 {
// stl/fillblocksthenend.cpp: the same _Ufill, with the fill reached by name.
template <unsigned Elem, void* (*Target)(void*, unsigned, const void*)>
void* NFS_STDCALL FillBlocksThenEnd(void* dest, unsigned count,
                                    const void* value);
}  // namespace nfs::shape19

namespace nfs::stl {

// stl/sortshapes.cpp: a half-open range of twelve-byte elements copied one at
// a time.
unsigned char* CopyTriples(unsigned char* first, unsigned char* last,
                           unsigned char* out);

// stl/heapshapes.cpp: the twelve-byte element and the two range shapes over it.
struct Triple;
Triple* FillTriples(Triple* first, Triple* last, const Triple* value);
Triple* CopyBackward12(Triple* first, Triple* last, Triple* dest_end);

// The three pointers game/stl/vectors/vector.h names, over an element this file does
// not know the shape of. It stays at namespace scope rather than in an
// anonymous one only so that nothing in the signature below has to name it.
struct RecordVector {
    void* allocator;        // +0x00  std::allocator, empty, never read
    unsigned char* first;   // +0x04  _First
    unsigned char* last;    // +0x08  _Last
    unsigned char* end;     // +0x0c  _End
};

// The twenty-eight byte element: 0x00437210 and the eight helpers beside it.
//
// The class is named here rather than in an anonymous namespace because it goes
// into the mangled name of the replacement, and `make abi` looks that name up
// in the module.
struct InsertOps28 {
    static constexpr unsigned kElement = 0x1cu;
    static constexpr unsigned kWords = 7u;
    // 0xFFFFFFFF / 28, the constant the original compares against at 0x004372B7
    static constexpr unsigned kMaxSize = 0x9249249u;

    static void LiftValue(unsigned* held, const unsigned* value) {
        held[0] = value[0];
        held[1] = value[1];
        held[2] = value[2];
        held[3] = value[3];
        held[4] = value[4];
        held[5] = value[5];
        held[6] = value[6];
    }

    static int Size(void* self) {
        return ::nfs::shape25::CountRecords<0x4u, 0x8u>(self);
    }

    static unsigned char* Ucopy(unsigned char* first, unsigned char* last,
                                unsigned char* dest) {
        return reinterpret_cast<unsigned char*>(::nfs::containers::WordRecordRange<7>::CopyForward(
            reinterpret_cast<unsigned*>(first),
            reinterpret_cast<unsigned*>(last),
            reinterpret_cast<unsigned*>(dest)));
    }

    static void UfillN(unsigned char* dest, unsigned count,
                       const unsigned* value) {
        ::nfs::stl::FillRecords_41dd40(dest, count, value);
    }

    static void Ufill(unsigned char* dest, unsigned count, unsigned* value) {
        ::nfs::shape21::FillRecordsTagged<0x1cu, 0x41dd40u>(dest, count, value);
    }

    static void FillRange(unsigned char* first, unsigned char* last,
                          const unsigned* value) {
        ::nfs::containers::WordRecordRange<7>::Fill(first, last, value);
    }

    static void CopyBackward(unsigned char* first, unsigned char* last,
                             unsigned char* dest_end) {
        ::nfs::containers::WordRecordRange<7>::MoveBackward(first, last, dest_end);
    }

    static void Free(void* block, unsigned count) {
        ::nfs::shape3::FreeCount<0x1cu>(block, count);
    }
};

using CopyTriplesFn = decltype(CopyTriples);
using FillTriplesFn = decltype(FillTriples);
using CopyBackward12Fn = decltype(CopyBackward12);

// Shared policy for the twelve-byte records at 0x00437A70 and 0x00436F10.
struct InsertOps12 {
    static constexpr unsigned kElement = 0xcu;
    static constexpr unsigned kWords = 3u;
    // 0xFFFFFFFF / 12, the constant at 0x00437AF2
    static constexpr unsigned kMaxSize = 0x15555555u;

    static void LiftValue(unsigned* held, const unsigned* value) {
        held[0] = value[0];
        held[1] = value[1];
        held[2] = value[2];
    }

    static int Size(void* self) {
        return ::nfs::shape::SizeOfRange<0x4u, 0x8u, 0xcu>(self);
    }

    static unsigned char* Ucopy(unsigned char* first, unsigned char* last,
                                unsigned char* dest) {
        return ::nfs::Named<CopyTriplesFn>(&CopyTriples)(first, last, dest);
    }

    static void UfillN(unsigned char* dest, unsigned count,
                       const unsigned* value) {
        ::nfs::stl::FillThreeWordRecords(
            dest, count, value);
    }

    static void Ufill(unsigned char* dest, unsigned count, unsigned* value) {
        ::nfs::shape19::FillBlocksThenEnd<0xcu, &::nfs::stl::FillThreeWordRecords>(
            dest, count, value);
    }

    static void FillRange(unsigned char* first, unsigned char* last,
                          const unsigned* value) {
        ::nfs::Named<FillTriplesFn>(&FillTriples)(
            reinterpret_cast<Triple*>(first), reinterpret_cast<Triple*>(last),
            reinterpret_cast<const Triple*>(value));
    }

    static void CopyBackward(unsigned char* first, unsigned char* last,
                             unsigned char* dest_end) {
        ::nfs::Named<CopyBackward12Fn>(&CopyBackward12)(
            reinterpret_cast<Triple*>(first), reinterpret_cast<Triple*>(last),
            reinterpret_cast<Triple*>(dest_end));
    }

    static void Free(void* block, unsigned count) {
        ::nfs::memory::FastMem::ReleaseTripleWordArray(block, count);
    }
};

// Keep the original compatibility entry as a separate instantiation.
struct InsertOps12Ca : InsertOps12 {};

namespace {

// size() and capacity(), with the null guard the original spells out four
// separate times inside each of these two bodies.
template <class Ops>
unsigned Count(const unsigned char* base, const unsigned char* end) {
    return base != nullptr
               ? static_cast<unsigned>((end - base) / Ops::kElement)
               : 0u;
}

// The distance from `where` to the end, which the original computes without
// that guard: `where` came in as an argument and the caller has already
// dereferenced it.
template <class Ops>
unsigned Distance(const unsigned char* from, const unsigned char* to) {
    return static_cast<unsigned>((to - from) / Ops::kElement);
}

}  // namespace

// The vector is taken as a void pointer and cast inside, so that the signature
// names nothing that could move.
template <class Ops>
void NFS_THISCALL InsertNRecords(void* vector, unsigned char* where,
                                 unsigned count, const void* value) {
    RecordVector* const self = static_cast<RecordVector*>(vector);

    // Lifted before the capacity is even read, which is the order the original
    // uses and the reason it can be done at all: `value` is allowed to point
    // into the storage that is about to move.
    unsigned held[Ops::kWords];
    Ops::LiftValue(held, static_cast<const unsigned*>(value));

    const unsigned capacity = Count<Ops>(self->first, self->end);
    if (count == 0u) {
        return;
    }
    if (Ops::kMaxSize - Count<Ops>(self->first, self->last) < count) {
        ::nfs::stl::ThrowVectorTooLong();
    }

    const unsigned size = Count<Ops>(self->first, self->last);
    if (capacity < size + count) {
        // Grow by half, unless that overflows max_size, in which case start
        // from nothing; then take whatever is actually needed if it is more.
        // The test reads size() out of the fields, the correction calls it --
        // that is how the original has it, and the two answers are the same.
        unsigned wanted = Ops::kMaxSize - capacity / 2u < capacity
                              ? 0u
                              : capacity + capacity / 2u;
        if (wanted < Count<Ops>(self->first, self->last) + count) {
            wanted = static_cast<unsigned>(Ops::Size(self)) + count;
        }

        unsigned char* const buffer =
            wanted != 0u ? static_cast<unsigned char*>(::nfs::memory::PoolAlloc(
                               wanted * Ops::kElement, nullptr))
                         : nullptr;

        unsigned char* const hole = Ops::Ucopy(self->first, where, buffer);
        Ops::UfillN(hole, count, held);
        Ops::Ucopy(where, self->last, hole + count * Ops::kElement);

        // Read again rather than reused, exactly as the original reads it
        // again: nothing above has touched the fields.
        const unsigned filled = Count<Ops>(self->first, self->last) + count;
        if (self->first != nullptr) {
            Ops::Free(self->first, Count<Ops>(self->first, self->end));
        }

        self->end = buffer + wanted * Ops::kElement;
        self->last = buffer + filled * Ops::kElement;
        self->first = buffer;
        return;
    }

    if (Distance<Ops>(where, self->last) < count) {
        // The tail is shorter than the run being inserted. It moves up into
        // raw storage; the part of the run that lands past the old end is
        // constructed there, and only the part that lands inside the old
        // elements is assigned.
        Ops::Ucopy(where, self->last, where + count * Ops::kElement);
        Ops::Ufill(self->last, count - Distance<Ops>(where, self->last), held);

        unsigned char* const old_last = self->last;
        self->last = old_last + count * Ops::kElement;
        Ops::FillRange(where, old_last, held);
        return;
    }

    // The tail is at least as long as the run. Its last `count` elements are
    // constructed past the old end, the rest slides up over itself, and the
    // hole that opens at `where` is assigned into.
    unsigned char* const last = self->last;
    self->last = Ops::Ucopy(last - count * Ops::kElement, last, last);
    Ops::CopyBackward(where, last - count * Ops::kElement, last);
    Ops::FillRange(where, where + count * Ops::kElement, held);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00437210, nfs::stl::InsertNRecords<nfs::stl::InsertOps28>);
NFS_DIAGNOSTIC_CODE(0x00437210, nfs::stl::InsertNRecords<nfs::stl::InsertOps28>);
NFS_BIND_CODE(0x00437a70, nfs::stl::InsertNRecords<nfs::stl::InsertOps12>);
NFS_DIAGNOSTIC_CODE(0x00437a70, nfs::stl::InsertNRecords<nfs::stl::InsertOps12>);
NFS_BIND_CODE(0x00436f10, nfs::stl::InsertNRecords<nfs::stl::InsertOps12Ca>);
NFS_DIAGNOSTIC_CODE(0x00436f10, nfs::stl::InsertNRecords<nfs::stl::InsertOps12Ca>);
