#include "game/stl/algorithms/fillrecords.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/runtime/exit_registry.h"
#include "game/render/lighting/shadow_depth_records.h"
#include "game/render/original_data/objects.h"
#include "core/opaque.h"
#include "game/memory/pools/fast_memory.h"
#include "game/stl/legacy/xlen.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep12 {
}  // namespace nfs::sweep12



// 0x006E36F0 -- vector<T>::insert(where, count, value) over a twenty-four byte
// element, once. thiscall with three stack words and `ret 0xC`.
//
// The element width is not a guess: every size and distance in the body goes
// through `imul 0x2AAAAAAB; sar edx,2`, which is the signed division by
// twenty-four, and every count goes back out through `lea r,[r+r*2]; shl r,3`.
// The overflow limit the body compares against is the literal 0x0AAAAAAA --
// 0xFFFFFFFF / 24 -- and that pins the width exactly, the same way
// game/stl/legacy/nodetraits.h pins the node widths.
//
// The three cases and the order they are tested in are game/stl/vectors/vector.h's,
// and the shape is game/stl/vectors/vectorinsertpair.cpp's: not enough capacity, so
// the whole vector moves to a new buffer with the hole already in it; enough
// capacity but fewer elements after `where` than are being inserted; and
// enough of both. What separates this body from that family is only which
// helpers MSVC left as calls:
//
//   * the length guard is a call to std::_Xlen (0x006E2BB0), not an inlined
//     throw. That address is ours -- game/stl/legacy/xlen.cpp registers it -- so it
//     is reached by name here, which is what that header exists for;
//   * the new capacity's lower bound reads size() through the member at
//     0x006CC1F0 rather than inlining it a fourth time, and the original
//     leaves the other three inlined. Both forms are written as the original
//     writes them;
//   * uninitialized_copy and uninitialized_fill_n are the free functions. The
//     original pushes five words at every one of those four call sites, of
//     which the fourth is the vector standing in for the empty allocator and
//     the fifth is the `_Ptr_cat` tag; both are dead in the callee -- it reads
//     no frame slot past the third -- so three are passed here;
//   * `_Ufill` is still a member and still takes the vector in ecx.
//
// The allocation carries the name at 0x00890F10, which gFastMem keeps for its
// own accounting, and the deallocate at 0x006CC610 takes a count of elements
// rather than bytes and ends on `ret 0x8` with the vector left in ecx that it
// never looks at.
//
// What is deliberately not reproduced: the exception frame -- `push -1; push
// 0x87E690; mov eax,fs:0; ... mov fs:0,esp` and the state numbers 0, -1 and 2
// written into [ebp-0x4] between the calls -- together with the unwind funclet
// at 0x006E38ED that gives the new buffer back and rethrows. This module is
// built with -fno-exceptions, and the frame's only job is to undo a
// half-finished move on a throw this build cannot produce.

namespace nfs::stl {

// The twenty-four byte element. Nothing here looks inside one -- it is copied
// and carried. It and the vector stay out of the anonymous namespace: the
// replaced body takes them, and a parameter type with internal linkage would
// put the anonymous namespace into the mangled name `make abi` looks up.
struct Record24 {
    unsigned words[6];
};

struct RecordVector {
    void* allocator;   // +0x00  std::allocator, empty, never read
    Record24* first;   // +0x04  _First
    Record24* last;    // +0x08  _Last
    Record24* end;     // +0x0c  _End, one past the allocated storage
};

namespace {

// max_size() for a twenty-four byte element: 0xFFFFFFFF / 24.
constexpr unsigned kMaxSize = 0x0aaaaaaau;

constexpr auto kPool = NFS_DATA_LOCATION(fastMemoryPool);  // gFastMem
constexpr auto kName = NFS_DATA_LOCATION(stlPoolTag);  // the name the block is booked under

// size() and capacity() inlined, with the null guard the original spells out:
// an empty vector answers zero without touching the other two fields.
unsigned Span(const Record24* base, const Record24* end) {
    return base != nullptr ? static_cast<unsigned>(end - base) : 0u;
}

// 0x005D29D0 -- ours, nfs::memory::FastMemAlloc. thiscall, three stack words.

// 0x006CC1F0 -- ours, nfs::shape::SizeOfRange<0x4,0x8,0x18>. thiscall of none,
// bare `ret`: the same size() the three other places inline.
using SizeFn = unsigned NFS_THISCALL(const RecordVector* self);

// The allocator's deallocate: ours, nfs::memory::FastMem::ReleaseTaggedSixWordArray. `ret 0x8` with the
// object in ecx that it never reads, and a count of elements, not bytes.

// vector::_Ufill, the member at 0x006E28F0 below: `ret 0xC`, the vector in
// ecx. Its answer is the end of what it filled, which the original does not
// use.
using UfillFn = void* NFS_THISCALL(RecordVector* self, Record24* dest,
                                   unsigned count, const Record24* value);

// fill() and copy_backward() over an already-constructed range: ours,
// nfs::stl::FillRecordRange_6cea70 and
// nfs::sweep12::CopyBackward24_ceb80.
using FillFn = Record24*(Record24* first, Record24* last,
                         const Record24* value);
using BackwardFn = Record24*(const Record24* first, const Record24* last,
                             Record24* dest_last);

inline void* Pool() { return reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kPool)); }
inline const char* Name() { return reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kName)); }

inline Record24* Step(Record24* base, unsigned bytes) {
    return reinterpret_cast<Record24*>(
        reinterpret_cast<unsigned char*>(base) + bytes);
}

// 0x005D0370 FastMem_Free -- thiscall, the pool, the block, its size in
// bytes and the name it was booked under.

}  // namespace

// 0x006E28F0, 42 bytes. vector::_Ufill: thiscall, `ret 0xC`. The free
// uninitialized_fill_n (0x006DD9D0) gets `dest, count, value` -- the
// original pushes the vector and `value` again behind them, dead in the
// callee -- and the answer is the end of the filled run.
Record24* NFS_THISCALL Ufill_6e28f0([[maybe_unused]] RecordVector* self,
                                    Record24* dest, unsigned count,
                                    const Record24* value) {
    ::nfs::stl::FillSixWordRecords(dest, count, value);
    return dest + count;
}

// 0x006E2A40, 80 bytes. vector::_Tidy: thiscall, bare `ret`. A vector with
// storage gives it back to gFastMem -- the byte count is the capacity in
// elements times twenty-four, the division signed -- and all three pointers
// are cleared either way.
void NFS_THISCALL Tidy_6e2a40(RecordVector* self) {
    Record24* const first = self->first;
    if (first != nullptr) {
        const int elements = static_cast<int>(
            reinterpret_cast<unsigned char*>(self->end) -
            reinterpret_cast<unsigned char*>(first)) / 24;
        ::nfs::memory::FastMemFree(
            reinterpret_cast<::nfs::memory::FastMem*>(NFS_LOCATION_ADDRESS(kPool)), first,
            static_cast<unsigned>(elements * 24),
            reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kName)));
    }
    self->first = nullptr;
    self->last = nullptr;
    self->end = nullptr;
}

// The value is copied into a local before anything else happens, and every
// fill below reads that copy: the caller is allowed to pass a reference into
// the vector's own storage, and the storage is about to move or be written
// over. The original copies it six dwords at a time into [ebp-0x30] before it
// reads a single field of the vector.
void NFS_THISCALL InsertRecords_6e36f0(RecordVector* self, Record24* where,
                                       unsigned count, const Record24* value) {
    const Record24 held = *value;

    const unsigned capacity = Span(self->first, self->end);

    if (count == 0u) {
        return;
    }

    if (kMaxSize - Span(self->first, self->last) < count) {
        ThrowVectorTooLong();
    }

    if (capacity < Span(self->first, self->last) + count) {
        // Grow by half, unless that overflows max_size, in which case start
        // from nothing; then take whatever is actually needed if it is more.
        unsigned wanted = kMaxSize - capacity / 2u < capacity
                              ? 0u
                              : capacity + capacity / 2u;
        if (wanted < Span(self->first, self->last) + count) {
            wanted = ::nfs::CodeAt<SizeFn>(0x006cc1f0u)(self) + count;
        }

        const unsigned bytes = wanted * 24u;
        Record24* const buffer = static_cast<Record24*>(
            ::nfs::memory::FastMemAlloc(static_cast<::nfs::memory::FastMem*>(Pool()), bytes, Name()));

        Record24* const hole =
            static_cast<Record24*>(::nfs::stl::CopySixWordRecordsIntoStorage(self->first, where, buffer));
        ::nfs::stl::FillSixWordRecords(hole, count, &held);
        // The third destination is arithmetic rather than the fill's answer:
        // the original adds the run length to the hole itself.
        static_cast<Record24*>(::nfs::stl::CopySixWordRecordsIntoStorage(where, self->last, hole + count));

        // The size is read again here rather than reused, exactly as the
        // original reads it again: nothing above has touched the fields.
        const unsigned filled = Span(self->first, self->last) + count;
        if (self->first != nullptr) {
            ::nfs::memory::FastMem::ReleaseTaggedSixWordArray(self->first,
                                               Span(self->first, self->end));
        }

        self->end = Step(buffer, bytes);
        self->last = buffer + filled;
        self->first = buffer;
        return;
    }

    Record24* const last = self->last;
    const unsigned bytes = count * 24u;

    if (static_cast<unsigned>(last - where) < count) {
        // The tail is shorter than the run being inserted: it moves up into
        // raw storage, the part of the run that lands past the old end is
        // constructed there, and only the part that lands inside the old
        // elements is assigned.
        static_cast<Record24*>(::nfs::stl::CopySixWordRecordsIntoStorage(where, last, Step(where, bytes)));

        Record24* const standing = self->last;
        const unsigned already = static_cast<unsigned>(standing - where);
        ::nfs::CodeAt<UfillFn>(0x006e28f0u)(self, standing, count - already,
                                            &held);

        Record24* const bumped = self->last;
        self->last = bumped + count;
        ::nfs::CodeAt<FillFn>(0x006cea70u)(where, bumped, &held);
        return;
    }

    // The tail is at least as long as the run: its last `count` elements are
    // constructed past the old end, the rest slides up over itself, and the
    // hole that opens at `where` is assigned into.
    Record24* const opened = last - count;
    self->last = static_cast<Record24*>(::nfs::stl::CopySixWordRecordsIntoStorage(opened, last, last));
    ::nfs::CodeAt<BackwardFn>(0x006ceb80u)(where, opened, last);
    ::nfs::CodeAt<FillFn>(0x006cea70u)(where, where + count, &held);
}

// 0x006E3E70, 105 bytes. insert(where, value) of the same vector, the one
// element going through InsertRecords above. thiscall, `ret 0xc`: the hidden
// result pointer, `where` and the value. The offset is taken before the
// insert, because the insert may move the buffer, and is zero when the vector
// is empty -- the original asks for a null _First and a zero size in turn.
// The answer is rebuilt from the new _First and handed back through the
// result pointer, which is also the return value.
Record24** NFS_THISCALL Insert_6e3e70(RecordVector* self, Record24** result,
                                      Record24* where,
                                      const Record24* value) {
    using InsertFn = void NFS_THISCALL(RecordVector*, Record24*, unsigned,
                                       const Record24*);
    const unsigned offset =
        Span(self->first, self->last) != 0u
            ? static_cast<unsigned>(where - self->first)
            : 0u;
    ::nfs::Named<InsertFn>(&::nfs::stl::InsertRecords_6e36f0)(self, where, 1u, value);
    *result = self->first + offset;
    return result;
}

namespace {

int RegisterFirstStaticRecordVectorCleanup() {
    return runtime::ExitRegistry::RegisterAtExit([] {
        Tidy_6e2a40(OpaqueAt<RecordVector>(NFS_AT(bss_00988050)));
    });
}

int RegisterSecondStaticRecordVectorCleanup() {
    return runtime::ExitRegistry::RegisterAtExit([] {
        Tidy_6e2a40(Opaque(&render::SecondaryShadowRecords()));
    });
}

}  // namespace

}  // namespace nfs::stl

namespace nfs::render {

static_assert(sizeof(stl::Record24) == 0x18);
static_assert(sizeof(stl::RecordVector) == 0x10);
constinit stl::RecordVector secondaryShadowRecords{};

}  // namespace nfs::render

NFS_BIND_CODE(0x006e28f0, nfs::stl::Ufill_6e28f0);
NFS_DIAGNOSTIC_CODE(0x006e28f0, nfs::stl::Ufill_6e28f0);
NFS_BIND_CODE(0x006e2a40, nfs::stl::Tidy_6e2a40);
NFS_DIAGNOSTIC_CODE(0x006e2a40, nfs::stl::Tidy_6e2a40);
NFS_BIND_CODE(0x006e36f0, nfs::stl::InsertRecords_6e36f0);
NFS_DIAGNOSTIC_CODE(0x006e36f0, nfs::stl::InsertRecords_6e36f0);
NFS_BIND_CODE(0x006e3e70, nfs::stl::Insert_6e3e70);
NFS_DIAGNOSTIC_CODE(0x006e3e70, nfs::stl::Insert_6e3e70);

NFS_BIND_CODE(0x00888e20, nfs::stl::RegisterFirstStaticRecordVectorCleanup);
NFS_DIAGNOSTIC_CODE(0x00888e20, nfs::stl::RegisterFirstStaticRecordVectorCleanup);
NFS_BIND_CODE(0x00888e30, nfs::stl::RegisterSecondStaticRecordVectorCleanup);
NFS_DIAGNOSTIC_CODE(0x00888e30, nfs::stl::RegisterSecondStaticRecordVectorCleanup);
