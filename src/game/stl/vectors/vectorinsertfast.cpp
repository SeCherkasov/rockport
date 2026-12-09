#include "game/memory/pools/fast_memory.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/containers/word_range.h"
#include "game/memory/byte_memory.h"
#include "game/stl/vectors/vector.h"

#include "game/stl/legacy/xlen.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_STDCALL CopyThenAdvance_594880(const void* first, const void* last, void* out);
}  // namespace nfs::frontend
namespace nfs::sweep08 {
}  // namespace nfs::sweep08



// 0x005AAC30 -- vector<T>::insert(where, count, value) for a vector whose
// storage comes out of gFastMem under a name, and whose grow path copies with
// the CRT's memmove instead of the copy loop the other twenty-three
// instantiations use.
//
// thiscall with three stack words and `ret 0xc`. The three cases and the order
// they are tested in are the ones vector.h spells out: not enough capacity, so
// the whole vector moves to a new buffer with the hole already in it; enough
// capacity but fewer elements after `where` than are being inserted; and
// enough of both.
//
// Two things set it apart from the template and are the reason it is written
// out rather than instantiated.
//
// The buffer is taken unconditionally -- there is no `wanted != 0` arm, so a
// zero-length request goes to the allocator as a zero-length request -- and it
// carries the name at 0x00890F10, which the pool keeps for its own accounting.
//
// The front of the vector is carried over by 0x007C4840, the CRT's memmove,
// with a byte count rather than by an element loop, and the answer of that
// memmove is the buffer it was given; the hole is that answer plus the same
// byte count. The tail behind the hole is carried the same way, from the end
// of what the fill left. The fill itself is the member, 0x0059C500, which is
// still the game's.
//
// The length guard is the STL's own: a vector of four-byte elements tops out
// at a quarter of the address space, and past that _Xlen throws. It never
// returns, which is why it is called by name -- `[[noreturn]]` is what keeps
// GCC from growing a return path the original does not have.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005D29D0 -- ours, nfs::memory::FastMemAlloc. thiscall, three stack words.

// 0x004B7280 -- ours, nfs::memory::FastMem::ReleaseTaggedDwordArray. stdcall over two words; the
// original leaves the vector in ecx and the callee never looks at it.

// 0x007C4840 -- the CRT's memmove. cdecl, three stack words.

// 0x0059C500 -- vector::_Ufill, still the game's. thiscall, three stack words,
// `ret 0xc`; the answer is the end of what it filled.
using UfillFn = unsigned* NFS_THISCALL(void* self, unsigned* dest,
                                       unsigned count, const unsigned* value);

// 0x00594880 -- ours, nfs::frontend::CopyThenAdvance_594880, the free function
// behind uninitialized_copy. stdcall, three stack words.
using UcopyFn = void* NFS_STDCALL(const void* first, const void* last,
                                  void* dest);

// 0x0058B880 -- ours, ::nfs::containers::MoveWordsBackward: copy_backward. cdecl.

constexpr auto kPool = NFS_DATA_LOCATION(fastMemoryPool);   // gFastMem
constexpr auto kName = NFS_DATA_LOCATION(stlPoolTag);   // the name the block is booked under

inline void* Pool() { return reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kPool)); }
inline void* Name() { return reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kName)); }

inline unsigned char* Bytes(void* p) {
    return static_cast<unsigned char*>(p);
}

}  // namespace

void NFS_THISCALL InsertNThroughPool_5aac30(Vector* self, unsigned* where,
                                            unsigned count,
                                            const unsigned* value) {
    // The caller may hand a reference into the vector's own storage, and that
    // storage is about to move or be written over.
    const unsigned held = *value;

    unsigned* const base = self->first;
    const unsigned capacity = Span(base, self->end);

    if (count == 0u) {
        return;
    }

    if (kVectorMaxSize - Span(base, self->last) < count) {
        ThrowVectorTooLong();
    }

    if (capacity < Span(base, self->last) + count) {
        unsigned wanted = kVectorMaxSize - capacity / 2u < capacity
                              ? 0u
                              : capacity + capacity / 2u;
        if (wanted < Span(base, self->last) + count) {
            wanted = Span(base, self->last) + count;
        }

        const unsigned bytes = wanted * 4u;
        void* const buffer =
            ::nfs::memory::FastMemAlloc(static_cast<::nfs::memory::FastMem*>(Pool()), bytes, static_cast<const char*>(Name()));

        unsigned* const begin = self->first;
        const unsigned front =
            static_cast<unsigned>(where - begin) * 4u;
        void* const carried =
            ::nfs::memory::Copy(buffer, begin, front);

        unsigned* const hole =
            reinterpret_cast<unsigned*>(Bytes(carried) + front);
        unsigned* const filled =
            ::nfs::CodeAt<UfillFn>(0x0059c500u)(self, hole, count, &held);

        const unsigned tail =
            static_cast<unsigned>(self->last - where) * 4u;
        ::nfs::memory::Copy(filled, where, tail);

        // Read again rather than reused, exactly as the original reads it
        // again: nothing above has touched the fields.
        unsigned* const old = self->first;
        const unsigned total = Span(old, self->last) + count;
        if (old != nullptr) {
            ::nfs::memory::FastMem::ReleaseTaggedDwordArray(old, Span(old, self->end));
        }

        self->end = reinterpret_cast<unsigned*>(Bytes(buffer) + bytes);
        self->last = reinterpret_cast<unsigned*>(Bytes(buffer) + total * 4u);
        self->first = static_cast<unsigned*>(buffer);
        return;
    }

    unsigned* const last = self->last;
    const unsigned bytes = count * 4u;

    if (static_cast<unsigned>(last - where) < count) {
        // The tail is shorter than the run being inserted: part of the run
        // lands past the old end and is constructed there.
        ::nfs::Named<UcopyFn>(&::nfs::frontend::CopyThenAdvance_594880)(where, last, Bytes(where) + bytes);

        unsigned* const standing = self->last;
        const unsigned already = static_cast<unsigned>(standing - where);
        ::nfs::CodeAt<UfillFn>(0x0059c500u)(self, standing, count - already,
                                            &held);

        unsigned* const moved =
            reinterpret_cast<unsigned*>(Bytes(self->last) + bytes);
        self->last = moved;
        ::nfs::containers::FillWordRange(
            where, reinterpret_cast<unsigned*>(Bytes(moved) - bytes), &held);
        return;
    }

    // The tail is at least as long as the run: its last `count` elements are
    // constructed past the old end, the rest slides up over itself, and the
    // hole that opens at `where` is assigned into.
    unsigned* const opened =
        reinterpret_cast<unsigned*>(Bytes(last) - bytes);
    self->last = static_cast<unsigned*>(
        ::nfs::Named<UcopyFn>(&::nfs::frontend::CopyThenAdvance_594880)(opened, last, last));
    ::nfs::containers::MoveWordsBackward(where, opened, Bytes(last));
    ::nfs::containers::FillWordRange(
        where, reinterpret_cast<unsigned*>(Bytes(where) + bytes), &held);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x005aac30, nfs::stl::InsertNThroughPool_5aac30);
NFS_DIAGNOSTIC_CODE(0x005aac30, nfs::stl::InsertNThroughPool_5aac30);
