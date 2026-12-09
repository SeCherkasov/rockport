#pragma once

#include "game/containers/word_vector.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::stl {

inline constexpr unsigned kVectorMaxSize = Vector::kMaxSize;
inline unsigned Span(const unsigned* first, const unsigned* last) {
    return Vector::Span(first, last);
}

// The eight functions an instantiation of insert() reaches out to. Six of them
// are ordinary free functions the linker never folded, so each instantiation
// has its own copy of each; the two that take the vector are members. They are
// passed as template arguments rather than being called by address, so that
// every call below is a call to a name and `make abi` can still see the
// addresses of the ones that are not ours yet.
template <auto XlenFn, auto CopyFn, auto FillFn, auto FreeFn, auto UcopyFn,
          auto UfillFn, auto FillRangeFn, auto CopyBackwardFn>
struct VectorOps {
    // _Xlen: builds a std::string and throws length_error. It never returns and
    // it is never ours — this module has no unwinding.
    static void NFS_THISCALL Xlen(Vector* self) { XlenFn(self); }

    // uninitialized_copy and uninitialized_fill_n, in the outer form that takes
    // the allocator and a dispatch tag. Neither cdecl callee reads those extras.
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* dest) {
        return CopyFn(first, last, dest);
    }
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return FillFn(dest, count, value);
    }

    // The allocator's deallocate. It takes a count of elements, not bytes.
    static void Free(void* block, unsigned count) { FreeFn(block, count); }

    // vector::_Ucopy and vector::_Ufill, the members that wrap the two above.
    static unsigned* Ucopy(Vector* self, unsigned* first, unsigned* last,
                           unsigned* dest) {
        return UcopyFn(self, first, last, dest);
    }
    static unsigned* Ufill(Vector* self, unsigned* dest, unsigned count,
                           const unsigned* value) {
        return UfillFn(self, dest, count, value);
    }

    // fill() and copy_backward() over an already-constructed range.
    static unsigned* FillRange(unsigned* first, unsigned* last,
                               const unsigned* value) {
        return FillRangeFn(first, last, value);
    }
    static void* CopyBackward(const unsigned* first, const unsigned* last,
                              unsigned char* dest_end) {
        return CopyBackwardFn(first, last, dest_end);
    }
};

// vector::_Ucopy and vector::_Ufill: the two members that stand between
// insert() and the free functions that do the work.
//
// Neither uses the vector. They are members only because the STL routes
// uninitialized_copy and uninitialized_fill_n through the allocator, and the
// allocator here is the empty std::allocator — so what the original passes on
// is a pointer to the vector and a dispatch tag, and the callee reads neither.
// The tag is the four bytes the original reserves with `push ecx` and then
// clears the low byte of, which is what an empty class value-initialised on the
// stack looks like.
//
// _Ufill returns the end of what it filled; the original computes that itself
// rather than taking the fill's return value.
template <auto CopyFn>
unsigned* NFS_THISCALL Ucopy(Vector*, unsigned* first, unsigned* last,
                             unsigned* dest) {
    return CopyFn(first, last, dest);
}

template <auto FillFn>
unsigned* NFS_THISCALL Ufill(Vector*, unsigned* dest, unsigned count,
                             const unsigned* value) {
    FillFn(dest, count, value);
    return dest + count;
}

template <class Ops>
void NFS_THISCALL InsertN(Vector* self, unsigned* where, unsigned count,
                          const unsigned* value) {
    self->Insert<Ops>(where, count, value);
}

}  // namespace nfs::stl
