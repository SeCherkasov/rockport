#include "game/containers/word_record_range.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/stl/legacy/xlen.h"
#include "game/stl/algorithms/fillrecords.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/fast_memory.h"
#include "core/original_data/shared/objects.h"

// vector<T>::insert(where, count, value) -- _Insert_n -- over a thirty-two
// byte element: 0x00434BF0 (708 bytes) and 0x00436210 (630), both in zAI.obj.
// Both are thiscall with `ret 0xC`, and both are the shape game/stl/vectors/vector.h
// writes out for the four-byte element; its comment holds the reasoning, and
// stl/vectorinsertwide.cpp holds the same body at forty and forty-eight bytes.
//
// The width is read off twice and both readings agree: every distance is
// `sar 5`, and the constant each body compares its size against is
// 0x07FFFFFF, which is 0xFFFFFFFF / 32.
//
// The thirteen functions the two reach, all of them already ours:
//
//   0x00434BF0         0x00436210         what it is
//   0x00434380         0x00435A60         _Xlen
//   0x0041E4D0         0x0041E380         uninitialized_copy
//   0x00425B50         0x00425A80         uninitialized_fill_n
//   0x0040D640         0x0040C730         allocator::deallocate
//   0x004302C0         0x004301F0         vector::_Ufill
//   0x0041D520         0x0040E7E0         fill
//   0x0040F070         0x0041D430         copy_backward
//   0x005D29D0         0x005D29D0         the pool's allocate
//
// The two fill targets have individually checked cdecl three-word contracts
// and use their declarations in fillrecords.h. Other address bindings still
// need their own boundary evidence. _Xlen uses the non-returning shared body.
//
// The two extra arguments to copy and fill are omitted: the cdecl callees do
// not read them. In two of those pushes the original reuses `where` or
// `count * 32` as the tag word, which is why the disassembly looks like it
// passes them twice.
//
// Two differences between the two bodies are not the width, and both are
// handed over as template arguments:
//
//   * 0x00434BF0 tests the wanted size before it asks the pool and leaves the
//     buffer null when it is nought (0x00434CE9); 0x00436210 asks for nought
//     bytes instead (0x004362E0).
//   * the tag pushed with the size is nought for 0x00434BF0 and the string at
//     0x00890F10 for 0x00436210.
//
// One difference is dropped rather than reproduced: before the deallocate,
// 0x00434D88 walks the old elements from _First to _Last in steps of 0x20 and
// does nothing to any of them. That is MSVC's _Destroy over an element whose
// destructor is empty; the loop has no effect and no call in it, and writing
// it out would only give GCC something to delete.
//
// The SEH frame is not reproduced. Its funclet -- 0x004363A2 and its twin --
// hands the fresh block back to the pool if a copy constructor throws on the
// growing path, and this module is built without unwinding. See stl/xlen.cpp.

namespace nfs::stl {
namespace {

// The three pointers game/stl/vectors/vector.h names, over an element this file does
// not know the shape of.
struct Vector32 {
    void* allocator;        // +0x00  std::allocator, empty, never read
    unsigned char* first;   // +0x04  _First
    unsigned char* last;    // +0x08  _Last
    unsigned char* end;     // +0x0c  _End
};

constexpr unsigned kElement = 0x20u;
constexpr unsigned kWords = 8u;
constexpr unsigned kMaxSize = 0x07ffffffu;
constexpr auto kPool = NFS_DATA_LOCATION(fastMemoryPool);

// uninitialized_copy: cdecl, the answer is one past the last written.
using UcopyFn = unsigned char*(unsigned char* first, unsigned char* last,
                               unsigned char* dest);
// uninitialized_fill_n: cdecl, three words.
using Fill425a80Fn = void*(void* dest, unsigned count, const void* value);
using Fill425b50Fn = void*(void* dest, unsigned count, const void* value);
// vector::_Ufill: the fill above with `dest + count * 32` worked out by the
// caller rather than taken from the fill's answer. Same ecx, same silence.
using UfillFn = void* NFS_STDCALL(void* dest, unsigned count,
                                  const void* value);
// std::fill and std::copy_backward over the element. Both cdecl.
using FillRangeFn = void(void* first, void* last, const void* value);

unsigned Count(const unsigned char* base, const unsigned char* end) {
    return base != nullptr
               ? static_cast<unsigned>((end - base) / kElement)
               : 0u;
}

// The distance from `where` to the end, which the original computes without
// the null guard: `where` came in as an argument.
unsigned Distance(const unsigned char* from, const unsigned char* to) {
    return static_cast<unsigned>((to - from) / kElement);
}

template <unsigned AllocTag, unsigned GuardZero, bool UseWordRecords,
          unsigned FillNAt, unsigned UfillAt,
          unsigned FillRangeAt>
void NFS_THISCALL Insert32(void* vector, unsigned char* where, unsigned count,
                           const void* value) {
    static_assert(FillNAt == 0x00425a80u || FillNAt == 0x00425b50u,
                  "Only the individually checked fill targets are supported");
    Vector32* const self = static_cast<Vector32*>(vector);
    const auto copy = [](unsigned char* first, unsigned char* last,
                         unsigned char* destination) -> unsigned char* {
        if constexpr (UseWordRecords) {
            return reinterpret_cast<unsigned char*>(
                ::nfs::containers::WordRecordRange<8>::CopyForward(
                    reinterpret_cast<unsigned*>(first),
                    reinterpret_cast<unsigned*>(last),
                    reinterpret_cast<unsigned*>(destination)));
        } else {
            return ::nfs::CodeAt<UcopyFn>(0x0041e380u)(first, last, destination);
        }
    };

    // The element is lifted out before the capacity is even read, which is the
    // order the original uses and the reason it can be done at all: `value` is
    // allowed to point into the storage that is about to move.
    unsigned held[kWords];
    for (unsigned word = 0u; word < kWords; ++word) {
        held[word] = static_cast<const unsigned*>(value)[word];
    }

    const unsigned capacity = Count(self->first, self->end);
    if (count == 0u) {
        return;
    }
    if (kMaxSize - Count(self->first, self->last) < count) {
        ::nfs::stl::ThrowVectorTooLong();
    }

    if (capacity < Count(self->first, self->last) + count) {
        // Grow by half, unless that overflows max_size, in which case start
        // from nothing; then take whatever is actually needed if it is more.
        unsigned wanted = kMaxSize - capacity / 2u < capacity
                              ? 0u
                              : capacity + capacity / 2u;
        if (wanted < Count(self->first, self->last) + count) {
            wanted = Count(self->first, self->last) + count;
        }

        unsigned char* buffer = nullptr;
        if (GuardZero == 0u || wanted != 0u) {
            buffer = static_cast<unsigned char*>(
                ::nfs::memory::FastMemAlloc(
                    reinterpret_cast<::nfs::memory::FastMem*>(NFS_LOCATION_ADDRESS(kPool)), wanted * kElement,
                    reinterpret_cast<const char*>([]() -> unsigned { { static_assert(AllocTag == 0x00890f10u); return NFS_AT(stlPoolTag); } }())));
        }

        unsigned char* const hole =
            copy(self->first, where, buffer);
        if constexpr (FillNAt == 0x00425a80u) {
            ::nfs::Named<Fill425a80Fn>(&::nfs::stl::FillRecords_425a80)(
                hole, count, held);
        } else {
            ::nfs::Named<Fill425b50Fn>(&::nfs::stl::FillRecords_425b50)(
                hole, count, held);
        }
        copy(where, self->last, hole + count * kElement);

        // The size is read again here rather than reused, exactly as the
        // original reads it again: nothing above has touched the fields.
        const unsigned filled = Count(self->first, self->last) + count;
        if (self->first != nullptr) {
            using Storage = memory::FastMem::ArrayStorage<kElement>;
            const unsigned oldCapacity = Count(self->first, self->end);
            if constexpr (AllocTag == 0x00890f10u) {
                Storage::ReleaseTagged(self->first, oldCapacity);
            } else {
                Storage::Release(self->first, oldCapacity);
            }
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
        copy(where, self->last, where + count * kElement);
        ::nfs::CodeAt<UfillFn>(UfillAt)(
            self->last, count - Distance(where, self->last), held);

        unsigned char* const old_last = self->last;
        self->last = old_last + count * kElement;
        if constexpr (FillRangeAt == 0x0041d520u) {
            ::nfs::containers::WordRecordRange<8>::Fill(where, old_last, held);
        } else {
            ::nfs::CodeAt<FillRangeFn>(FillRangeAt)(where, old_last, held);
        }
        return;
    }

    // The tail is at least as long as the run. Its last `count` elements are
    // constructed past the old end, the rest slides up over itself, and the
    // hole that opens at `where` is assigned into.
    unsigned char* const last = self->last;
    self->last = copy(last - count * kElement, last, last);
    ::nfs::containers::WordRecordRange<8>::MoveBackward(
        where, last - count * kElement, last);
    if constexpr (FillRangeAt == 0x0041d520u) {
        ::nfs::containers::WordRecordRange<8>::Fill(
            where, where + count * kElement, held);
    } else {
        ::nfs::CodeAt<FillRangeFn>(FillRangeAt)(where, where + count * kElement,
                                              held);
    }
}

}  // namespace

// 0x00436210, 630 bytes. The pool is asked even for nought bytes, and the tag
// is the string at 0x00890F10.
void NFS_THISCALL InsertN32_436210(void* vector, unsigned char* where,
                                   unsigned count, const void* value) {
    Insert32<0x00890f10u, 0u, false, 0x00425a80u, 0x004301f0u,
             0x0040e7e0u>(vector, where, count,
                                                    value);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00436210, nfs::stl::InsertN32_436210);
NFS_DIAGNOSTIC_CODE(0x00436210, nfs::stl::InsertN32_436210);
