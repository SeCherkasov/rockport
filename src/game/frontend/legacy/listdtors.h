#pragma once

#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/memory/pools/pooled_list_nodes.h"

// Twenty-four destructors of the same shape: unhook one subobject, then empty
// an intrusive list that is embedded in the object.
//
// The list is the STL's, laid out as MSVC lays out std::list: a circular ring
// of two-pointer nodes with the head embedded in the container, so the head is
// its own end and there is no null anywhere in it. The head here sits eight
// bytes into the object, and emptying it is the ordinary unlink — the node
// before points past the node, the node after points back — followed by a free
// of the node itself. The head's own links are left as they are, which is
// correct in a destructor and would be a bug anywhere else.
//
// Ahead of the loop the object writes three vtables into two places, and the
// order matters even though the result does not look like it does. The object
// takes its own class's vtable, the subobject at +0x30 takes the one that goes
// with it, and then the subobject is handed to the function at 0x005D5A50 with
// its vtable already lowered to the base's — the standard sequence for a
// destructor that has to let a base's code run on a half-destroyed object. The
// last write puts the object's own vtable down to its base as well, and that
// one is the same address in all twenty-four.
//
// The call is not a destructor call, or not only one: the this it is given is
// not the subobject but a pointer read out of the subobject, and the subobject
// is the argument. That is the shape of unhooking — the subobject naming its
// owner, and the owner being told to let go of it.
//
// The exception frames are not reproduced.

namespace nfs::stl {
// 0x005D5A50, ours since sortedmap.cpp: reached by name, because the address
// carries our own jump now and OriginalAt on it would come straight back here.
void* NFS_THISCALL SortedRemoveValue8(void* self, const void* value);
}  // namespace nfs::stl


namespace nfs::frontend {
namespace detail {

// A node of the ring, and the head, which is the same two words.
struct ListLinks {
    ListLinks* next;  // +0x00
    ListLinks* prev;  // +0x04
};

using DetachFn = void NFS_THISCALL(void*, void*);
using FreeFn = void(void*);

// The two vtables every one of the twenty-four writes, as opposed to the two
// that name the class.
constexpr auto kSubobjectBase = NFS_COPY_LOCATION(sharedUnitAndBaseInterface, 0x4);
constexpr auto kObjectBase = NFS_COPY_LOCATION(rdata_008A1E80);

// Where the subobject and the list head sit, the same in all of them.
constexpr unsigned kSubobjectOffset = 0x30;
constexpr unsigned kListOffset = 0x08;

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace detail

template <class T>
void NFS_THISCALL DestroyList(void* self) {
    detail::At<unsigned>(self, 0x0) = T::kVtable.Address();

    void* const subobject =
        static_cast<unsigned char*>(self) + detail::kSubobjectOffset;
    detail::At<unsigned>(subobject, 0x0) = T::kSubobjectVtable.Address();
    void* const owner = detail::At<void*>(subobject, 0x4);
    detail::At<unsigned>(subobject, 0x0) = detail::kSubobjectBase.Address();
    ::nfs::stl::SortedRemoveValue8(owner, subobject);

    detail::At<unsigned>(self, 0x0) = detail::kObjectBase.Address();

    using detail::ListLinks;
    ListLinks* const head = &detail::At<ListLinks>(self, detail::kListOffset);
    while (head->next != head) {
        ListLinks* const node = head->next;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        nfs::memory::PooledListNodes::Release(node);
    }
}


// One traits type per class: the two vtables that name it.
// 0x0059CBA0
struct D_59cba0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A1EE0, 0x8);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A1EE0);
};
// 0x0059CE30
struct D_59ce30 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A1F2C, 0x10);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A1F2C);
};
// 0x0059D030
struct D_59d030 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A1F2C, 0x24);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A1F2C, 0x18);
};
// 0x0059D210
struct D_59d210 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A1F2C, 0x38);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A1F2C, 0x2c);
};
// 0x0059D3B0
struct D_59d3b0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A1F2C, 0x4c);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A1F2C, 0x40);
};
// 0x0059DE50
struct D_59de50 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A2070, 0x10);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A2070);
};
// 0x0059E060
struct D_59e060 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A2070, 0x2c);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A2070, 0x18);
};
// 0x0059E1D0
struct D_59e1d0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A2070, 0x34);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A2070, 0x3c);
};
// 0x0059E390
struct D_59e390 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A2070, 0x54);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A2070, 0x4c);
};
// 0x0059E590
struct D_59e590 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A210C, 0x8);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A210C);
};
// 0x0059E760
struct D_59e760 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A2160, 0x8);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A2160);
};
// 0x0059EBE0
struct D_59ebe0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A2248, 0x18);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A2248);
};
// 0x0059ED80
struct D_59ed80 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A2278, 0x8);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A2278);
};
// 0x0059FFD0
struct D_59ffd0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A23F8, 0x70);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A23F8, 0x30);
};
// 0x005A0140
struct D_5a0140 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A23F8, 0x84);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A23F8, 0x78);
};
// 0x005A02F0
struct D_5a02f0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A23F8, 0x8c);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A23F8, 0x94);
};
// 0x005A04A0
struct D_5a04a0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A24C0, 0x8);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A24C0);
};
// 0x005A0E60
struct D_5a0e60 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A25B8, 0x10);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A25B8);
};
// 0x005A1520
struct D_5a1520 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A2684, 0x8);
    static constexpr auto kSubobjectVtable = NFS_COPY_LOCATION(rdata_008A2684);
};

}  // namespace nfs::frontend

