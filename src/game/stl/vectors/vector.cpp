#include "game/memory/heap/ref_counted_node_heap.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "game/stl/legacy/xlen.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/class_008a34c4.h"
#include "game/attrib/collections/reference_walk.h"
#include "game/stl/vectors/spare_ref_nodes.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// Bodies from the 0x005D4FE0-0x005D6700 run: the tail of one std::sort
// instantiation and the vector that stands under it.
//
// Two element types run through the whole file and telling them apart is what
// makes the rest readable. One is the eight-byte pair keyed on its first word
// that src/game/memory/legacy/fastmemleaves.cpp already sifts; the other is a bare pointer to a
// refcounted node, ordered by 0xFF8 minus the word at +0x04, whose copies are
// counted by hand at every step. The heap halves here are the outer pop_heap
// of both -- the guarded one that the sort's heap loop drives and the raw one
// underneath it -- and they land in bodies we already hold, which they reach
// by address all the same: see the alias over the pair heap below.
//
// The rest is the container: reserve, pop_back, the refcount handout with the
// free list of spares in front of it, and the constructor that lays an identity
// matrix over its first sixty-four bytes.

namespace nfs::stl {

// The eight-byte element, spelled the way game/stl/legacy/rangeops.cpp spells it so
// that the declaration below names the definition there and not one of its own.
struct Pair {
    unsigned key;
    unsigned value;
};

}  // namespace nfs::stl


namespace nfs::stl {
void* FillShared_5d54a0(void* out, unsigned count, void* holder);
}  // namespace nfs::stl

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005D5470: the destructor of a run of refcounted pointers, ours in
// stl/releaserefcountedrange.cpp and reached here by address (CodeAt). The
// original's callers push four arguments and it reads the first two; the
// last two are passed on the way the call sites spell them.
using DestroyFn = void(void*, void*, void*, void*);

}  // namespace

// ---------------------------------------------------------------------------
// The pair heap.

// ---------------------------------------------------------------------------
// The pivot of the pointer sort.

// 0x005D4FE0. The pivot a long range gets: three medians an eighth of the
// range apart and the median of those three. Forty elements and under take the
// plain median of the three the caller named. This is the pointer twin of
// Ninther in src/game/memory/legacy/fastmemleaves.cpp, and like it the step is a signed
// (count + 1) / 8 -- the original spells the rounding out with cdq and a mask
// of seven, which is division truncating toward zero and nothing else.
//
// The sole caller drops eax, so nothing is returned.
void Ninther_5d4fe0(memory::RefNode** first, memory::RefNode** middle,
                    memory::RefNode** last) {
    const int count = static_cast<int>(last - first);
    if (count <= 0x28) {
        memory::RefCountedNodeHeap::OrderMedian(first, middle, last);
        return;
    }
    const int step = (count + 1) / 8;
    memory::RefCountedNodeHeap::OrderMedian(first, first + step, first + 2 * step);
    memory::RefCountedNodeHeap::OrderMedian(middle - step, middle, middle + step);
    memory::RefCountedNodeHeap::OrderMedian(last - 2 * step, last - step, last);
    memory::RefCountedNodeHeap::OrderMedian(first + step, middle, last - step);
}

// ---------------------------------------------------------------------------
// The container.

// 0x005D6610. The initial allocation of a vector of eight-byte elements: three
// slots cleared, then a block of count*8 from gFastMem with the pool's own tag,
// and the three slots pointed at it. An empty request answers false with the
// slots left cleared; a count past 0x1FFFFFFF goes to the throw at 0x005D6360,
// which does not come back.
bool NFS_THISCALL Allocate_5d6610(void* self, unsigned count) {
    ::nfs::StoreWord<void*>(self, 0x4, nullptr);
    ::nfs::StoreWord<void*>(self, 0x8, nullptr);
    ::nfs::StoreWord<void*>(self, 0xc, nullptr);
    if (count == 0u) {
        return false;
    }
    if (count > 0x1fffffffu) {
        ::nfs::stl::ThrowVectorTooLong();
    }

    const unsigned bytes = count * 8u;
    unsigned char* const block = static_cast<unsigned char*>(
        memory::FastMemAlloc(memory::kFastMem, bytes,
                             reinterpret_cast<const char*>(NFS_AT_INT(stlPoolTag))));
    At<unsigned char*>(self, 0xc) = block + bytes;
    At<unsigned char*>(self, 0x4) = block;
    At<unsigned char*>(self, 0x8) = block;
    return true;
}

// 0x005D6280. pop_back over four-byte elements: the last one is destroyed and
// the end moves back by one. Both the empty tests the original writes are kept
// -- the null begin and the zero count -- because it writes both, and the end
// is read again after the destructor rather than reused from before it.
void NFS_THISCALL PopBack_5d6280(void* self) {
    unsigned char* const begin = At<unsigned char*>(self, 0x4);
    if (begin == nullptr) {
        return;
    }
    unsigned char* const end = At<unsigned char*>(self, 0x8);
    if (static_cast<int>((end - begin) >> 2) == 0) {
        return;
    }
    ::nfs::CodeAt<DestroyFn>(0x005d5470u)(end - 4, end, self, self);
    At<unsigned char*>(self, 0x8) = At<unsigned char*>(self, 0x8) - 4;
}

// 0x005D5F30. The two-argument spelling of the same destructor. The third
// argument the original passes is whatever the caller left in ecx: it opens the
// slot with `push ecx` and never writes it, and the target reads neither the
// third nor the fourth.
void NFS_STDCALL DestroyRange_5d5f30(void* first, void* last) {
    ::nfs::CodeAt<DestroyFn>(0x005d5470u)(first, last, nullptr, last);
}

// 0x005D5FC0. count slots of the destination all take the one object the
// holder points at, and the answer is the end of what was written. The
// original hands the fill five arguments of which it reads three; the two
// extra are the holder again and an unwritten slot.
void* NFS_STDCALL FillThenEnd_5d5fc0(void* out, unsigned count, void* holder) {
    stl::FillShared_5d54a0(out, count, holder);
    return static_cast<unsigned char*>(out) + count * 4u;
}

constinit FastCountedHandleVector SpareRefNodes::storage_{};
constinit volatile std::uint8_t SpareRefNodes::stocked_ = 0;

// 0x005D6430. Hand out one refcounted node through the object in ecx. When the
// flag at 0x0091DD99 is set and the spares vector at 0x0091DDAC is not empty,
// the last spare is taken: its count goes up, it lands at +0x00 of the object,
// and the vector loses its last slot -- both emptiness tests written twice,
// because the original reads the two ends again before it pops. Otherwise a
// fresh block of 0x1000 comes from the runtime with a count of one, and a
// refused allocation leaves a null at +0x00. Every path answers with the
// object.
void* NFS_THISCALL TakeShared_5d6430(void* self) {
    using RefNode = memory::RefNode;

    if (SpareRefNodes::IsStocked()) {
        auto& storage = SpareRefNodes::Storage();
        // Reload the boundaries after publishing the node and after destruction.
        volatile auto& current = storage;
        auto** const begin = reinterpret_cast<RefNode**>(current.first);
        if (begin != nullptr) {
            auto** const end = reinterpret_cast<RefNode**>(current.last);
            if (static_cast<int>(end - begin) != 0) {
                RefNode* const node = end[-1];
                ++node->references;
                At<RefNode*>(self, 0x0) = node;

                auto** const spareBegin = reinterpret_cast<RefNode**>(current.first);
                if (spareBegin != nullptr) {
                    auto** const spareEnd = reinterpret_cast<RefNode**>(current.last);
                    if (static_cast<int>(spareEnd - spareBegin) != 0) {
                        ::nfs::CodeAt<DestroyFn>(0x005d5470u)(
                            spareEnd - 1, spareEnd, &storage, self);
                        current.last = current.last - sizeof(RefNode*);
                    }
                }
                return self;
            }
        }
    }

    void* const block = ::nfs::memory::runtime::Allocate(0x1000u);
    if (block != nullptr) {
        static_cast<unsigned*>(block)[0] = 1u;
        static_cast<unsigned*>(block)[1] = 0u;
        At<void*>(self, 0x0) = block;
        return self;
    }
    At<void*>(self, 0x0) = nullptr;
    return self;
}

// ---------------------------------------------------------------------------
// The slot walk.

// 0x005D5B30. Every sixteen-byte slot of the record the argument points at is
// handed to 0x005D5AA0 together with the record itself. Where the slots lie is
// said by the word at +0x04: its low five bits are flags and the rest is the
// index of the first slot, the count is at +0x08, and the word at +0x0C is
// either the address of slot zero or, when bit one of the flags is set, its
// offset in sixteen-byte steps from the record itself.
//
// The word at +0x08 of the object in ecx is published at 0x0091DD94 before the
// walk, and the byte at 0x0091DD90 stands at one for as long as it lasts. The
// answer is a constant one.
bool NFS_THISCALL ForEachSlot_5d5b30(void* self, void* record) {
    auto* const obj = static_cast<::nfs::stl::Class_008A34C4*>(self);
    unsigned char* const bytes = static_cast<unsigned char*>(record);
    const unsigned word = At<unsigned>(record, 0x4);
    const unsigned count = At<unsigned>(record, 0x8);
    const unsigned slot = At<unsigned>(record, 0xc);

    attrib::ReferenceWalk::Begin(obj->field_8);

    unsigned char* const base = ((word & 2u) != 0u)
                                    ? bytes + slot * 0x10u
                                    : reinterpret_cast<unsigned char*>(slot);
    unsigned char* const end = base + ((word >> 5) + count) * 0x10u;
    for (unsigned char* cursor = base + (word >> 5) * 0x10u; cursor != end;
         cursor += 0x10u) {
        ::nfs::CodeAt<void(void*, void*)>(0x005d5aa0u)(record, cursor);
    }

    attrib::ReferenceWalk::End();
    return true;
}

// 0x005D5B10. The same walk with a byte at +0x04 of the object raised after it.
// The walk's own answer is dropped and a constant one is returned in its place.
bool NFS_THISCALL ForEachSlotThenFlag_5d5b10(void* self, void* record) {
    auto* const obj = static_cast<::nfs::stl::Class_008A34C4*>(self);
    ForEachSlot_5d5b30(self, record);
    obj->field_4 = 1;
    return true;
}

// 0x00439130 and five copies. Allocate_5d6610 again, to the instruction, with
// one difference: the tag is the zero left in a register rather than the
// pool's own string. The six differ from each other only in which _Xlen they
// reach, and all six of those are one instantiation of ours -- the same
// symbol, so one function stands for all six.
bool NFS_THISCALL AllocateWide(void* self, unsigned count) {
    ::nfs::StoreWord<void*>(self, 0x4, nullptr);
    ::nfs::StoreWord<void*>(self, 0x8, nullptr);
    ::nfs::StoreWord<void*>(self, 0xc, nullptr);
    if (count == 0u) {
        return false;
    }
    if (count > 0x1fffffffu) {
        ::nfs::stl::ThrowVectorTooLong();
    }

    const unsigned bytes = count * 8u;
    unsigned char* const block = static_cast<unsigned char*>(
        memory::FastMemAlloc(memory::kFastMem, bytes, nullptr));
    At<unsigned char*>(self, 0xc) = block + bytes;
    At<unsigned char*>(self, 0x4) = block;
    At<unsigned char*>(self, 0x8) = block;
    return true;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x005d4fe0, nfs::stl::Ninther_5d4fe0);
NFS_DIAGNOSTIC_CODE(0x005d4fe0, nfs::stl::Ninther_5d4fe0);
// The argument is the sift-down each copy calls.
NFS_BIND_CODE(0x005d5b10, nfs::stl::ForEachSlotThenFlag_5d5b10);
NFS_DIAGNOSTIC_CODE(0x005d5b10, nfs::stl::ForEachSlotThenFlag_5d5b10);
NFS_BIND_CODE(0x005d5b30, nfs::stl::ForEachSlot_5d5b30);
NFS_DIAGNOSTIC_CODE(0x005d5b30, nfs::stl::ForEachSlot_5d5b30);
NFS_BIND_CODE(0x005d5f30, nfs::stl::DestroyRange_5d5f30);
NFS_DIAGNOSTIC_CODE(0x005d5f30, nfs::stl::DestroyRange_5d5f30);
NFS_BIND_CODE(0x005d5fc0, nfs::stl::FillThenEnd_5d5fc0);
NFS_DIAGNOSTIC_CODE(0x005d5fc0, nfs::stl::FillThenEnd_5d5fc0);
NFS_BIND_CODE(0x005d6280, nfs::stl::PopBack_5d6280);
NFS_DIAGNOSTIC_CODE(0x005d6280, nfs::stl::PopBack_5d6280);
NFS_BIND_CODE(0x005d6430, nfs::stl::TakeShared_5d6430);
NFS_DIAGNOSTIC_CODE(0x005d6430, nfs::stl::TakeShared_5d6430);
NFS_BIND_CODE(0x005d6610, nfs::stl::Allocate_5d6610);
NFS_DIAGNOSTIC_CODE(0x005d6610, nfs::stl::Allocate_5d6610);
NFS_BIND_CODE(0x00439130, nfs::stl::AllocateWide);
NFS_DIAGNOSTIC_CODE(0x00439130, nfs::stl::AllocateWide);
NFS_BIND_CODE(0x00439180, nfs::stl::AllocateWide);
NFS_DIAGNOSTIC_CODE(0x00439180, nfs::stl::AllocateWide);
NFS_BIND_CODE(0x0050bbd0, nfs::stl::AllocateWide);
NFS_DIAGNOSTIC_CODE(0x0050bbd0, nfs::stl::AllocateWide);
NFS_BIND_CODE(0x005d74c0, nfs::stl::AllocateWide);
NFS_DIAGNOSTIC_CODE(0x005d74c0, nfs::stl::AllocateWide);
NFS_BIND_CODE(0x00682f80, nfs::stl::AllocateWide);
NFS_DIAGNOSTIC_CODE(0x00682f80, nfs::stl::AllocateWide);
NFS_BIND_CODE(0x00712790, nfs::stl::AllocateWide);
NFS_DIAGNOSTIC_CODE(0x00712790, nfs::stl::AllocateWide);
