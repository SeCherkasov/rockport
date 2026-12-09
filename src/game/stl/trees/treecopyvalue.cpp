#include "game/containers/ordered_tree_copy.h"
#include "game/stl/original_data/low_rdata.h"
#include "core/original_data/location.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/containers/word_range.h"
#include <cstdlib>
#include "core/hook.h"
#include "core/original.h"

#include "game/memory/legacy/memory.h"
#include "game/stl/trees/tree.h"
#include "game/stl/vectors/vector.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The three families that stand between the four maps whose value carries a
// copy constructor and the rest of the tree, which is already ours.
//
// They are one chain, and that is why they are here together rather than
// spread over the files their shapes belong to. _Insert calls _Buynode;
// _Buynode copies the key by hand and hands the rest of the value to a copy
// constructor; and for two of the four that constructor is vector<T>'s, which
// is the third family below.
//
// The chain is also the reason the four _Insert instantiations were left out
// of stl/treeinst.cpp: the template in game/stl/trees/tree.h builds its node with a
// _Buynode of its own that copies the value by assignment, and a value with a
// constructor is not one it can stand in for. Nothing else about the four is
// different — the rebalancing below is the template's, load for load — so the
// split runs exactly along _Buynode and nowhere else.
//
// Node layout, one for all of them: +0x00 left, +0x04 parent, +0x08 right,
// +0x0C the value, then the colour byte and the leaf flag. Only the tail moves,
// and every colour offset below is read off the instruction that writes it, not
// derived from an assumed value width. The two agree anyway: the overflow limit
// each _Insert compares its size against is 0xFFFFFFFF / sizeof(value) - 1, and
// 0x0CCCCCCB, 0x0FFFFFFE and 0x0AAAAAA9 pin the value at 20, 16 and 24 bytes,
// which puts the colour byte at 0x20, 0x1C and 0x24.
//
// What is not reproduced, and why. Every one of the nine carries an SEH frame —
// the throw of length_error in _Insert, the give-back of a half-built node in
// _Buynode, the give-back of a half-copied buffer in the vector — and this
// module is built without unwinding. The frames are dropped whole, and with
// them the only path that ever entered them. The one visible consequence is the
// overflow branch of _Insert, which prints and traps instead of throwing; it is
// the same substitute game/stl/trees/tree.h uses, and it is unreachable for the same
// reason it is there: the smallest of these four maps would need 0x0AAAAAA9
// entries to reach it.

namespace nfs::stl {

// stl/vectorbuy.cpp: vector::_Buy(n). The traits carry nothing, so they stay
// incomplete here.
struct Buy_5f00b0;
struct Buy_619d50;
struct Buy_6fb550;
template <class T>
bool NFS_THISCALL Buy(Vector* self, unsigned count);

// stl/treeops.cpp: the two rotations of each of the four trees. The linker gave
// every translation unit its own copy of both, so there are eight names for two
// functions; which pair belongs to which tree is in the traits below.
void NFS_THISCALL Lrotate_5e6830(void* self, void* node);
void NFS_THISCALL Lrotate_5e6d00(void* self, void* node);
void NFS_THISCALL Lrotate_60cb90(void* self, void* node);
void NFS_THISCALL Lrotate_6d9c90(void* self, void* node);
void NFS_THISCALL Rrotate_5e6890(void* self, void* node);
void NFS_THISCALL Rrotate_5e6d60(void* self, void* node);
void NFS_THISCALL Rrotate_60cbf0(void* self, void* node);
void NFS_THISCALL Rrotate_6d9cf0(void* self, void* node);

}  // namespace nfs::stl


namespace nfs::stl {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}  // namespace

// The copy constructor of the value's tail, as the shape the traits below
// name it by.
using CopyValueFn = void* NFS_THISCALL(void*, const void*);

// ---------------------------------------------------------------------------
// vector<T>::vector(const vector&) for a four-byte element. Three copies:
// 0x005F2BE0, 0x00619FB0 and 0x006FBA20, differing only in which _Buy and which
// uninitialized_copy the linker gave them.
//
// Nothing is cleared here. _Buy empties the three pointers before it looks at
// the count, so a vector copied from an empty one comes out empty because _Buy
// answered false and left it that way.
//
// The count is size(), with the STL's own null guard: an empty vector answers
// zero without subtracting anything. _First is read again after _Buy, not
// remembered from before — _Buy is what set it.
//
// Through the address rather than by name: the original makes a plain `call`
// here, and the call has to land on whatever stands at that address — our
// body today, a neighbouring plugin's patch tomorrow. Each of the three
// uninitialized_copy addresses is named by several registrations at once, so
// the runtime relay cannot stand in for it and the traits carry it instead.

template <class T>
Vector* NFS_THISCALL VectorCopy(Vector* self, const Vector* source) {
    const unsigned count = Span(source->first, source->last);
    if (Buy<typename T::BuyTag>(self, count)) {
        self->last = ::nfs::containers::CopyWords(
            source->first, source->last, self->first);
    }
    return self;
}

struct VecCopy_5f2be0 {
    using BuyTag = Buy_5f00b0;
};
struct VecCopy_619fb0 {
    using BuyTag = Buy_619d50;
};
struct VecCopy_6fba20 {
    using BuyTag = Buy_6fb550;
};

// ---------------------------------------------------------------------------
// _Buynode with a value that has to be constructed rather than assigned. Four
// copies: 0x005F68C0, 0x005F8C30, 0x0061E470 and 0x006DD630.
//
// The tree the node is for is passed and never read — the allocator it would
// name is empty, and the pool is reached at its fixed address. The original
// keeps it only to have something to hand the unwind.
//
// The order of the writes is the original's: the three links, then the key,
// then the constructor on everything past the key, then the colour and the leaf
// flag. The value's tail starts at +0x10 and the key at +0x0C, which is what
// says the value is four-aligned and its first member is the key.
//
// A failed allocation returns null with nothing written. InsertAt must stop
// before publishing it: the pool's diagnostic breakpoint can return.

// The tag the pool is handed. Three of the four pass null; 0x006DD630 pushes
// 0x00890F10, the image's own "STL" (0x006DD651).
template <class T>
const char* NodeTag() {
    if constexpr (requires { T::kTag; }) {
        return reinterpret_cast<const char*>(T::kTag.Address());
    } else {
        return nullptr;
    }
}

template <class T>
void* NFS_THISCALL CopyBuynode(void*, void* left, void* parent, void* right,
                               const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(T::kNodeSize, NodeTag<T>());
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0x00) = left;
    At<void*>(node, 0x04) = parent;
    At<void*>(node, 0x08) = right;
    At<unsigned>(node, 0x0c) = value[0];
    T::CopyValue(static_cast<unsigned char*>(node) + 0x10, value + 1);
    At<unsigned char>(node, T::kColor) = color;
    At<unsigned char>(node, T::kColor + 1) = 0;
    return node;
}

struct Node_5f68c0 {
    static constexpr unsigned kNodeSize = 0x24u;
    static constexpr unsigned kColor = 0x20u;
    static void CopyValue(void* dest, const void* source) {
        VectorCopy<VecCopy_5f2be0>(static_cast<Vector*>(dest),
                                   static_cast<const Vector*>(source));
    }
};

// The value is a tree of its own, twelve bytes past the outer node's key.
// OrderedTreeCopy owns its sentinel construction and copy-failure cleanup.
struct Node_5f8c30 {
    static constexpr unsigned kNodeSize = 0x20u;
    static constexpr unsigned kColor = 0x1cu;
    static void CopyValue(void* dest, const void* source) {
        ::nfs::containers::OrderedTreeCopyEntries::Construct(
            static_cast<::nfs::containers::OrderedTreeStorage*>(dest),
            static_cast<const ::nfs::containers::OrderedTreeStorage*>(source));
    }
};

struct Node_61e470 {
    static constexpr unsigned kNodeSize = 0x24u;
    static constexpr unsigned kColor = 0x20u;
    static void CopyValue(void* dest, const void* source) {
        VectorCopy<VecCopy_619fb0>(static_cast<Vector*>(dest),
                                   static_cast<const Vector*>(source));
    }
};

// The fourth tree: 24 bytes of value, a key and then an attribute handle
// copied by the material handle owner, retaining its default-base policy.
struct Node_6dd630 {
    static constexpr unsigned kNodeSize = 0x28u;
    static constexpr unsigned kColor = 0x24u;
    static constexpr auto kTag = NFS_COPY_LOCATION(stlPoolTag);
    static void CopyValue(void* dest, const void* source) {
        ::nfs::attrib::CollectionHandle::CopyMaterial(
            static_cast<::nfs::attrib::CollectionHandle*>(dest),
            static_cast<const ::nfs::attrib::CollectionHandle*>(source));
    }
};

// ---------------------------------------------------------------------------
// _Insert. Four copies: 0x005F79D0, 0x005F9000, 0x0061F200 and 0x006E3050.
//
// The descent has already happened; this is handed the node to hang the new one
// off and which side to hang it on. The size is raised before the node is
// linked and raised unconditionally: this is called only when the insertion is
// certain.
//
// The rebalancing is the textbook one. When the uncle is red nothing moves —
// three recolourings and the problem goes two levels up. When the uncle is
// black the node is first straightened onto the outside of its parent if it is
// not already there, and one rotation at the grandparent finishes it. The inner
// and outer rotations turn opposite ways, and they swap with the mirror.
//
// Everything below the first rotation re-reads current->parent rather than
// working from a saved pointer, because the rotation changed the chain. The
// original does the same, load for load — and it re-reads the header the same
// way, which is why the root is read again at the end instead of remembered.
//
// The loop needs no test for having reached the root: it stops there because
// the root's parent is the sentinel and the sentinel's colour byte is black.

template <class T>
void** NFS_THISCALL InsertAt(void* self, void** out, unsigned char add_left,
                             void* where, const unsigned* value) {
    if (At<unsigned>(self, 8) >= T::kMaxSize) {
        ReportTooLong();
    }

    void* const head = At<void*>(self, 4);
    void* const node = T::Buynode(self, head, where, head, value, kRed);
    if (node == nullptr) {
        std::abort();
    }
    ++At<unsigned>(self, 8);

    if (where == At<void*>(self, 4)) {
        // The first node is the root, the leftmost and the rightmost at once.
        At<void*>(At<void*>(self, 4), 4) = node;
        At<void*>(At<void*>(self, 4), 0) = node;
        At<void*>(At<void*>(self, 4), 8) = node;
    } else if (add_left != 0) {
        At<void*>(where, 0) = node;
        if (where == At<void*>(At<void*>(self, 4), 0)) {
            At<void*>(At<void*>(self, 4), 0) = node;
        }
    } else {
        At<void*>(where, 8) = node;
        if (where == At<void*>(At<void*>(self, 4), 8)) {
            At<void*>(At<void*>(self, 4), 8) = node;
        }
    }

    void* current = node;
    while (At<unsigned char>(At<void*>(current, 4), T::kColor) == kRed) {
        void* const parent = At<void*>(current, 4);
        void* const grand = At<void*>(parent, 4);

        if (parent == At<void*>(grand, 0)) {
            void* const uncle = At<void*>(grand, 8);
            if (At<unsigned char>(uncle, T::kColor) == kRed) {
                At<unsigned char>(At<void*>(current, 4), T::kColor) = kBlack;
                At<unsigned char>(uncle, T::kColor) = kBlack;
                At<unsigned char>(At<void*>(At<void*>(current, 4), 4),
                                  T::kColor) = kRed;
                current = At<void*>(At<void*>(current, 4), 4);
            } else {
                if (current == At<void*>(parent, 8)) {
                    current = parent;
                    T::Lrotate(self, current);
                }
                At<unsigned char>(At<void*>(current, 4), T::kColor) = kBlack;
                At<unsigned char>(At<void*>(At<void*>(current, 4), 4),
                                  T::kColor) = kRed;
                T::Rrotate(self, At<void*>(At<void*>(current, 4), 4));
            }
        } else {
            void* const uncle = At<void*>(grand, 0);
            if (At<unsigned char>(uncle, T::kColor) == kRed) {
                At<unsigned char>(At<void*>(current, 4), T::kColor) = kBlack;
                At<unsigned char>(uncle, T::kColor) = kBlack;
                At<unsigned char>(At<void*>(At<void*>(current, 4), 4),
                                  T::kColor) = kRed;
                current = At<void*>(At<void*>(current, 4), 4);
            } else {
                if (current == At<void*>(parent, 0)) {
                    current = parent;
                    T::Rrotate(self, current);
                }
                At<unsigned char>(At<void*>(current, 4), T::kColor) = kBlack;
                At<unsigned char>(At<void*>(At<void*>(current, 4), 4),
                                  T::kColor) = kRed;
                T::Lrotate(self, At<void*>(At<void*>(current, 4), 4));
            }
        }
    }

    At<unsigned char>(At<void*>(At<void*>(self, 4), 4), T::kColor) = kBlack;
    *out = node;
    return out;
}

struct Ins_5f79d0 {
    static constexpr unsigned kColor = 0x20u;      // value 20 bytes
    static constexpr unsigned kMaxSize = 0x0ccccccbu;
    static void* Buynode(void* self, void* left, void* parent, void* right,
                         const unsigned* value, unsigned char color) {
        return CopyBuynode<Node_5f68c0>(self, left, parent, right, value,
                                        color);
    }
    static void Lrotate(void* self, void* node) {
        ::nfs::stl::Lrotate_5e6d00(self, node);
    }
    static void Rrotate(void* self, void* node) {
        ::nfs::stl::Rrotate_5e6d60(self, node);
    }
};

struct Ins_5f9000 {
    static constexpr unsigned kColor = 0x1cu;      // value 16 bytes
    static constexpr unsigned kMaxSize = 0x0ffffffeu;
    static void* Buynode(void* self, void* left, void* parent, void* right,
                         const unsigned* value, unsigned char color) {
        return CopyBuynode<Node_5f8c30>(self, left, parent, right, value,
                                        color);
    }
    static void Lrotate(void* self, void* node) {
        ::nfs::stl::Lrotate_5e6830(self, node);
    }
    static void Rrotate(void* self, void* node) {
        ::nfs::stl::Rrotate_5e6890(self, node);
    }
};

struct Ins_61f200 {
    static constexpr unsigned kColor = 0x20u;      // value 20 bytes
    static constexpr unsigned kMaxSize = 0x0ccccccbu;
    static void* Buynode(void* self, void* left, void* parent, void* right,
                         const unsigned* value, unsigned char color) {
        return CopyBuynode<Node_61e470>(self, left, parent, right, value,
                                        color);
    }
    static void Lrotate(void* self, void* node) {
        ::nfs::stl::Lrotate_60cb90(self, node);
    }
    static void Rrotate(void* self, void* node) {
        ::nfs::stl::Rrotate_60cbf0(self, node);
    }
};

struct Ins_6e3050 {
    static constexpr unsigned kColor = 0x24u;      // value 24 bytes
    static constexpr unsigned kMaxSize = 0x0aaaaaa9u;
    static void* Buynode(void* self, void* left, void* parent, void* right,
                         const unsigned* value, unsigned char color) {
        return CopyBuynode<Node_6dd630>(self, left, parent, right, value,
                                        color);
    }
    static void Lrotate(void* self, void* node) {
        ::nfs::stl::Lrotate_6d9c90(self, node);
    }
    static void Rrotate(void* self, void* node) {
        ::nfs::stl::Rrotate_6d9cf0(self, node);
    }
};

}  // namespace nfs::stl

// vector<T>::vector(const vector&).
NFS_BIND_CODE(0x005f2be0, nfs::stl::VectorCopy<nfs::stl::VecCopy_5f2be0>);
NFS_DIAGNOSTIC_CODE(0x005f2be0, nfs::stl::VectorCopy<nfs::stl::VecCopy_5f2be0>);
NFS_BIND_CODE(0x00619fb0, nfs::stl::VectorCopy<nfs::stl::VecCopy_619fb0>);
NFS_DIAGNOSTIC_CODE(0x00619fb0, nfs::stl::VectorCopy<nfs::stl::VecCopy_619fb0>);
NFS_BIND_CODE(0x006fba20, nfs::stl::VectorCopy<nfs::stl::VecCopy_6fba20>);
NFS_DIAGNOSTIC_CODE(0x006fba20, nfs::stl::VectorCopy<nfs::stl::VecCopy_6fba20>);

// _Buynode: the block, the links, the key, then the value's constructor.
NFS_BIND_CODE(0x005f68c0, nfs::stl::CopyBuynode<nfs::stl::Node_5f68c0>);
NFS_DIAGNOSTIC_CODE(0x005f68c0, nfs::stl::CopyBuynode<nfs::stl::Node_5f68c0>);
NFS_BIND_CODE(0x005f8c30, nfs::stl::CopyBuynode<nfs::stl::Node_5f8c30>);
NFS_DIAGNOSTIC_CODE(0x005f8c30, nfs::stl::CopyBuynode<nfs::stl::Node_5f8c30>);
NFS_BIND_CODE(0x0061e470, nfs::stl::CopyBuynode<nfs::stl::Node_61e470>);
NFS_DIAGNOSTIC_CODE(0x0061e470, nfs::stl::CopyBuynode<nfs::stl::Node_61e470>);
NFS_BIND_CODE(0x006dd630, nfs::stl::CopyBuynode<nfs::stl::Node_6dd630>);
NFS_DIAGNOSTIC_CODE(0x006dd630, nfs::stl::CopyBuynode<nfs::stl::Node_6dd630>);

// _Insert: the node is built, hung on, then the rebalance.
NFS_BIND_CODE(0x005f79d0, nfs::stl::InsertAt<nfs::stl::Ins_5f79d0>);
NFS_DIAGNOSTIC_CODE(0x005f79d0, nfs::stl::InsertAt<nfs::stl::Ins_5f79d0>);
NFS_BIND_CODE(0x005f9000, nfs::stl::InsertAt<nfs::stl::Ins_5f9000>);
NFS_DIAGNOSTIC_CODE(0x005f9000, nfs::stl::InsertAt<nfs::stl::Ins_5f9000>);
NFS_BIND_CODE(0x0061f200, nfs::stl::InsertAt<nfs::stl::Ins_61f200>);
NFS_DIAGNOSTIC_CODE(0x0061f200, nfs::stl::InsertAt<nfs::stl::Ins_61f200>);
NFS_BIND_CODE(0x006e3050, nfs::stl::InsertAt<nfs::stl::Ins_6e3050>);
NFS_DIAGNOSTIC_CODE(0x006e3050, nfs::stl::InsertAt<nfs::stl::Ins_6e3050>);
