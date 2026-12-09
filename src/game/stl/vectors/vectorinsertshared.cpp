#include "game/memory/pools/fast_memory.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/containers/word_range.h"
#include "game/memory/runtime_memory.h"
#include "game/stl/legacy/xlen.h"
#include "game/stl/vectors/spare_ref_nodes.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* FillShared_5d54a0(void* out, unsigned count, void* holder);
void* NFS_STDCALL FillThenEnd_5d5fc0(void* out, unsigned count, void* holder);
}  // namespace nfs::stl



// vector<T>::insert(where, count, value) -- _Insert_n -- at 0x005D6E40, 686
// bytes, thiscall with `ret 0xC`. The frame, the guards and the three paths
// are the ones game/stl/vectors/vector.h writes out and stl/vectorinsert32.cpp repeats
// at thirty-two bytes; that file's comment holds the reasoning. Two things
// make this copy its own body rather than another width of the same template.
//
// The element is four bytes, but it is not a word: it is a counted handle.
// The first thing the original does, before it has looked at a single field,
// is take the pointer out of the argument and raise the count it points at
// (0x005D6E64..0x005D6E71), and the last thing it does on every path -- the
// empty one included -- is lower that count again and hand the block back
// when it reaches nought (0x005D70CE). So the local copy of the element that
// every _Insert_n keeps is here a copy that owns something, and the copies and
// fills below are the counted ones: 0x005D4EB0 raises a count per element,
// 0x005D5470 lowers one. The width alone would not say that.
//
// The buffer is asked for even when nothing is wanted -- there is no test
// against nought before 0x005D6F2B -- and the tag beside the size is the
// image's "STL" at 0x00890F10.
//
// The nine functions it reaches, all of them ours:
//
//   0x005D6670  _Xlen, "vector<T> too long"
//   0x005D29D0  the pool's allocate
//   0x005D4EB0  uninitialized_copy, counted
//   0x005D54A0  uninitialized_fill_n, counted
//   0x005D5470  destroy over the range, counted
//   0x005D1290  allocator::deallocate
//   0x005D5FC0  vector::_Ufill
//   0x005CDA70  std::fill, now containers::FillWordRange
//   0x005D1530  std::copy_backward
//
// The calls below retain their established boundaries. std::fill now uses
// containers::FillWordRange directly; _Xlen retains its named boundary.
//
// The tag words the original pushes past the real arguments of each copy, fill
// and destroy are omitted: the cdecl callees do not read them.
// In several of those pushes the original
// reuses `where` as the tag word, which is why the disassembly looks like it
// passes it twice.
//
// The SEH frame (scope table 0x00874A68, the trylevel written 0, 1, 0 and 3)
// is not reproduced: the module is built without unwinding. Its two funclets,
// 0x005D6FE3 and 0x005D7076, destroy what was built and rethrow.

namespace nfs::stl {
namespace {

constexpr unsigned kElement = 0x4u;
constexpr unsigned kMaxSize = 0x3fffffffu;
constexpr auto kPool = NFS_DATA_LOCATION(fastMemoryPool);
constexpr auto kStlTag = NFS_DATA_LOCATION(stlPoolTag);  // "STL"

// uninitialized_copy over the counted handle: cdecl, the answer is one past
// the last written.
using UcopyFn = unsigned char*(unsigned char* first, unsigned char* last,
                               unsigned char* dest);
// uninitialized_fill_n over the counted handle: cdecl, three words. The third
// is the address of the held handle, not the handle.
using FillNFn = void*(void* dest, unsigned count, void* holder);
// destroy over a range of counted handles: cdecl, two words.
using DestroyFn = void(void* first, void* last);
// allocator::deallocate: the count is in elements. The original hands the
// vector over in ecx and the target does not read it.
using FreeFn = void NFS_STDCALL(void* block, unsigned count);
// vector::_Ufill: the fill above with `dest + count * 4` worked out by the
// caller rather than taken from the fill's answer. Same ecx, same silence.
using UfillFn = void* NFS_STDCALL(void* dest, unsigned count, void* holder);
// std::copy_backward over the element, cdecl.
using CopyBackFn = void*(void* first, void* last, void* dest);
// operator delete, reached by a relay. cdecl, one word.
using ReleaseFn = void* (void* block);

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

}  // namespace

void NFS_THISCALL InsertNShared_5d6e40(void* vector, unsigned char* where,
                                       unsigned count, void* const* value) {
    auto* const self = static_cast<FastCountedHandleVector*>(vector);

    // The handle is taken and its count raised before a single field is read,
    // which is the order the original uses and the reason it can be done at
    // all: `value` is allowed to point into the storage that is about to move.
    void* const held = *value;
    ++*static_cast<unsigned*>(held);

    const unsigned capacity = Count(self->first, self->end);
    if (count != 0u) {
        if (kMaxSize - Count(self->first, self->last) < count) {
            ::nfs::stl::ThrowVectorTooLong();
        }

        if (capacity < Count(self->first, self->last) + count) {
            // Grow by half, unless that overflows max_size, in which case
            // start from nothing; then take whatever is needed if it is more.
            unsigned wanted = kMaxSize - capacity / 2u < capacity
                                  ? 0u
                                  : capacity + capacity / 2u;
            if (wanted < Count(self->first, self->last) + count) {
                wanted = Count(self->first, self->last) + count;
            }

            const unsigned bytes = wanted * kElement;
            unsigned char* const buffer = static_cast<unsigned char*>(
                ::nfs::memory::FastMemAlloc(
                    reinterpret_cast<::nfs::memory::FastMem*>(NFS_LOCATION_ADDRESS(kPool)), bytes,
                    reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kStlTag))));

            unsigned char* const hole =
                ::nfs::CodeAt<UcopyFn>(0x005d4eb0u)(self->first, where,
                                                    buffer);
            ::nfs::Named<FillNFn>(&::nfs::stl::FillShared_5d54a0)(hole, count,
                                                const_cast<void**>(&held));
            // The hole the fill was handed, advanced by the caller rather
            // than taken from the fill's answer: 0x005D6F72 works it out with
            // `lea eax,[eax+ebx*4]` off the saved pointer.
            ::nfs::CodeAt<UcopyFn>(0x005d4eb0u)(where, self->last,
                                                hole + count * kElement);

            // The size is read again here rather than reused, exactly as the
            // original reads it again: nothing above has touched the fields.
            const unsigned filled = Count(self->first, self->last) + count;
            if (self->first != nullptr) {
                ::nfs::CodeAt<DestroyFn>(0x005d5470u)(self->first,
                                                      self->last);
                ::nfs::CodeAt<FreeFn>(0x005d1290u)(
                    self->first, Count(self->first, self->end));
            }

            self->end = buffer + bytes;
            self->last = buffer + filled * kElement;
            self->first = buffer;
        } else if (Distance(where, self->last) < count) {
            // The tail is shorter than the run being inserted. It moves up
            // into raw storage; the part of the run that lands past the old
            // end is constructed there, and only the part that lands inside
            // the old elements is assigned.
            ::nfs::CodeAt<UcopyFn>(0x005d4eb0u)(where, self->last,
                                                where + count * kElement);
            ::nfs::Named<UfillFn>(&::nfs::stl::FillThenEnd_5d5fc0)(
                self->last, count - Distance(where, self->last),
                const_cast<void**>(&held));

            unsigned char* const old_last = self->last;
            self->last = old_last + count * kElement;
            ::nfs::containers::FillWordRange(
                reinterpret_cast<unsigned*>(where), reinterpret_cast<unsigned*>(old_last),
                reinterpret_cast<const unsigned*>(&held));
        } else {
            // The tail is at least as long as the run. Its last `count`
            // elements are constructed past the old end, the rest slides up
            // over itself, and the hole that opens at `where` is assigned to.
            unsigned char* const last = self->last;
            self->last = ::nfs::CodeAt<UcopyFn>(0x005d4eb0u)(
                last - count * kElement, last, last);
            ::nfs::CodeAt<CopyBackFn>(0x005d1530u)(
                where, last - count * kElement, last);
            ::nfs::containers::FillWordRange(
                reinterpret_cast<unsigned*>(where),
                reinterpret_cast<unsigned*>(where + count * kElement),
                reinterpret_cast<const unsigned*>(&held));
        }
    }

    // The local copy goes out of scope here, on every path including the one
    // that did nothing at all.
    if (--*static_cast<unsigned*>(held) == 0u) {
        ::nfs::memory::runtime::Release(held);
    }
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x005d6e40, nfs::stl::InsertNShared_5d6e40);
NFS_DIAGNOSTIC_CODE(0x005d6e40, nfs::stl::InsertNShared_5d6e40);
