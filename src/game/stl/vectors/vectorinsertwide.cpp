#include "game/containers/word_record_range.h"
#include "game/stl/legacy/xlen.h"
#include "game/stl/algorithms/fillrecords.h"

#include "core/hook.h"
#include "game/memory/pools/fast_memory.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

// vector<T>::insert(where, count, value) -- _Insert_n -- over two element
// widths the earlier batches did not reach: forty bytes at 0x0077DA30 (755
// bytes) and forty-eight at 0x0077E8A0 (761). Both are thiscall with `ret 0xc`
// and three stack arguments, and both are the shape game/stl/vectors/vector.h writes
// out for the four-byte element; its comment holds the reasoning and
// stl/vectorinsert44.cpp holds the same body at a third width.
//
// The two are one body apart from the width, so the width is a template
// argument here rather than a second copy. What it changes, and where it is
// read off:
//
//   width   max_size   distance divide            element scale
//   40      0x06666666 `imul 0x66666667; sar 4`   `lea r,[r+r*4]; shl r,3`
//   48      0x05555555 `imul 0x2AAAAAAB; sar 3`   `lea r,[r+r*2]; shl r,4`
//
// and the two 0x6666666 / 0x5555555 literals the bodies compare against are
// those max_size values, which is the second, independent reading of the same
// number.
//
// The nine functions each reaches, and which of them are already ours:
//
//   forty              forty-eight        what it is
//   0x0077D4A0         0x0077D580         _Xlen                      (ours)
//   0x00694E60         0x00769710         vector::size               (ours)
//   0x0076C160         0x0076C190         uninitialized_copy         (ours)
//   0x00772610         0x00772640         uninitialized_fill_n       (ours)
//   0x00769C90         0x00769DB0         allocator::deallocate      (ours)
//   0x0076BBD0         0x0076BC70         fill                       (ours)
//   0x00772440         0x00772530         copy_backward              (ours)
//   0x005D29D0         0x005D29D0         the pool's allocate        (ours)
//   0x0077C810         0x0077C840         vector::_Ufill             (not ours)
//
// _Ufill is the one that stays a call by address. It is forty-two bytes -- the
// fill above with `dest + count * width` worked out by the caller rather than
// taken from the fill's answer -- and it is reached by `mov ecx,ebx; call`,
// so it is spelled thiscall here with the vector handed over. Neither body
// reads the vector; passing it is what the original does.
//
// The two extra arguments to copy and fill are omitted: the cdecl callees do
// not read them. The original sometimes reuses `where` as the tag word,
// which is why the disassembly looks like it
// passes it twice.
//
// The SEH frame is not reproduced. Its funclet -- 0x0077DC21 and 0x0077EA97 --
// hands the fresh block back to the pool if a copy constructor throws on the
// growing path, and this module is built without unwinding. See stl/xlen.cpp.
//
// One note on the growing path that is not the width: at 0x0077DB23 and
// 0x0077E995 MSVC left vector::size() as a call where the same subtraction is
// inlined everywhere else in both bodies. That call is kept as a call, because
// both of its targets are ours and calling them by name is what keeps the call
// structure the original's.

namespace nfs::shape {
// world/rangeshapes.cpp: (end - begin) / Stride, nought while begin is null.
template <unsigned Begin, unsigned End, unsigned Stride>
int NFS_THISCALL SizeOfRange(void* self);
}  // namespace nfs::shape

namespace nfs::shape2 {
// stl/fillblocks.cpp: [first,last) filled with copies of a block.
template <unsigned Count>
void FillBlocks(unsigned* first, unsigned* last, const unsigned* from);
}  // namespace nfs::shape2

namespace nfs::shape4 {
// stl/allocthreefields.cpp: `count * 5 << Shift` bytes back to the
// small-block pool.
template <unsigned Shift, unsigned Tag>
void NFS_STDCALL FreeFiveScaled(void* block, unsigned count);
}  // namespace nfs::shape4

namespace nfs::stl {

// stl/sortshapes.cpp: a half-open range copied element by element.
template <unsigned Words>
unsigned char* CopyElements(unsigned char* first, unsigned char* last,
                            unsigned char* out);

namespace {

// The three pointers game/stl/vectors/vector.h names, over an element this file does
// not know the shape of.
struct WideVector {
    void* allocator;        // +0x00  std::allocator, empty, never read
    unsigned char* first;   // +0x04  _First
    unsigned char* last;    // +0x08  _Last
    unsigned char* end;     // +0x0c  _End
};

// vector::_Ufill, reached by address. thiscall, `ret 0xc`, answering
// `dest + count * width`.
using UfillFn = void* NFS_THISCALL(void*, unsigned char*, unsigned,
                                   const void*);

template <unsigned Words>
unsigned Count(const unsigned char* base, const unsigned char* end) {
    return base != nullptr
               ? static_cast<unsigned>((end - base) / (Words * 4u))
               : 0u;
}

// The distance from `where` to the end, which the original computes without
// the null guard: `where` came in as an argument.
template <unsigned Words>
unsigned Distance(const unsigned char* from, const unsigned char* to) {
    return static_cast<unsigned>((to - from) / (Words * 4u));
}

inline unsigned* AsWords(unsigned char* p) {
    return reinterpret_cast<unsigned*>(p);
}

// The one body. Words is the element in four-byte words, MaxSize is
// 0xFFFFFFFF/(Words*4) as the original spells it, Ufill is the address of the
// forty-two-byte helper, and the rest are the names the two instantiations
// hand over.
template <unsigned Words, unsigned MaxSize, unsigned Ufill, auto SizeFn,
          auto CopyFn, auto FillNFn, auto FreeFn, auto FillRangeFn,
          auto CopyBackFn>
void NFS_THISCALL InsertWide(void* vector, unsigned char* where, unsigned count,
                             const void* value) {
    constexpr unsigned kElement = Words * 4u;
    WideVector* const self = static_cast<WideVector*>(vector);

    // The element is lifted out before the capacity is even read, which is the
    // order the original uses and the reason it can be done at all: `value` is
    // allowed to point into the storage that is about to move.
    unsigned held[Words];
    for (unsigned word = 0u; word < Words; ++word) {
        held[word] = static_cast<const unsigned*>(value)[word];
    }

    const unsigned capacity = Count<Words>(self->first, self->end);
    if (count == 0u) {
        return;
    }
    if (MaxSize - Count<Words>(self->first, self->last) < count) {
        ::nfs::stl::ThrowVectorTooLong();
    }

    const unsigned size = Count<Words>(self->first, self->last);
    if (capacity < size + count) {
        // Grow by half, unless that overflows max_size, in which case start
        // from nothing; then take whatever is actually needed if it is more.
        unsigned wanted = MaxSize - capacity / 2u < capacity
                              ? 0u
                              : capacity + capacity / 2u;
        if (wanted < size + count) {
            wanted = static_cast<unsigned>(SizeFn(self)) + count;
        }

        unsigned char* const buffer =
            wanted != 0u ? static_cast<unsigned char*>(
                               memory::PoolAlloc(wanted * kElement, nullptr))
                         : nullptr;

        unsigned char* const hole = CopyFn(self->first, where, buffer);
        FillNFn(hole, count, held);
        CopyFn(where, self->last, hole + count * kElement);

        // The size is read again here rather than reused, exactly as the
        // original reads it again: nothing above has touched the fields.
        const unsigned filled = Count<Words>(self->first, self->last) + count;
        if (self->first != nullptr) {
            FreeFn(self->first, Count<Words>(self->first, self->end));
        }

        self->end = buffer + wanted * kElement;
        self->last = buffer + filled * kElement;
        self->first = buffer;
        return;
    }

    if (Distance<Words>(where, self->last) < count) {
        // The tail is shorter than the run being inserted. It moves up into
        // raw storage; the part of the run that lands past the old end is
        // constructed there, and only the part that lands inside the old
        // elements is assigned.
        CopyFn(where, self->last, where + count * kElement);
        ::nfs::CodeAt<UfillFn>(Ufill)(
            self, self->last, count - Distance<Words>(where, self->last), held);

        unsigned char* const old_last = self->last;
        self->last = old_last + count * kElement;
        FillRangeFn(AsWords(where), AsWords(old_last), held);
        return;
    }

    // The tail is at least as long as the run. Its last `count` elements are
    // constructed past the old end, the rest slides up over itself, and the
    // hole that opens at `where` is assigned into.
    unsigned char* const last = self->last;
    self->last = CopyFn(last - count * kElement, last, last);
    CopyBackFn(where, last - count * kElement, last);
    FillRangeFn(AsWords(where), AsWords(where + count * kElement), held);
}

}  // namespace

// 0x0077DA30, 755 bytes. Forty-byte element.
void NFS_THISCALL InsertN40_77da30(void* vector, unsigned char* where,
                                   unsigned count, const void* value) {
    InsertWide<0xau, 0x06666666u, 0x0077c810u,
               ::nfs::shape::SizeOfRange<0x4u, 0x8u, 0x28u>,
               ::nfs::stl::CopyElements<0xau>, ::nfs::stl::FillTenWordRecords,
               ::nfs::shape4::FreeFiveScaled<0x3u, 0x0u>,
               ::nfs::shape2::FillBlocks<0xau>,
               ::nfs::containers::WordRecordRange<10>::MoveBackward>(vector, where, count,
                                                        value);
}

// 0x0077E8A0, 761 bytes. Forty-eight-byte element.
void NFS_THISCALL InsertN48_77e8a0(void* vector, unsigned char* where,
                                   unsigned count, const void* value) {
    InsertWide<0xcu, 0x05555555u, 0x0077c840u,
               ::nfs::shape::SizeOfRange<0x4u, 0x8u, 0x30u>,
               ::nfs::stl::CopyElements<0xcu>, ::nfs::stl::FillTwelveWordRecords,
               ::nfs::memory::FastMem::ArrayStorage<48>::Release, ::nfs::shape2::FillBlocks<0xcu>,
               ::nfs::containers::WordRecordRange<12>::MoveBackward>(vector, where, count,
                                                        value);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0077da30, nfs::stl::InsertN40_77da30);
NFS_DIAGNOSTIC_CODE(0x0077da30, nfs::stl::InsertN40_77da30);
NFS_BIND_CODE(0x0077e8a0, nfs::stl::InsertN48_77e8a0);
NFS_DIAGNOSTIC_CODE(0x0077e8a0, nfs::stl::InsertN48_77e8a0);
