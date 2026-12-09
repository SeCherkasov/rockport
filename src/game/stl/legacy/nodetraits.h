#pragma once

#include "game/memory/legacy/memory.h"
#include "game/stl/trees/tree.h"

// The traits the tree template is instantiated with, for the instantiations
// that have no type of their own yet.
//
// Three things separate one instantiation from another, and the tree header
// says so: the value type, where the nodes come from, and what happens on
// overflow. For the trees below only the first two differ, and the second one
// differs only in the tag: every one of them allocates from the small-block
// pool, and the tag is either none or "STL".
//
// The value types are stand-ins. What the game keeps in these maps is not
// known yet — only how wide it is and how it is aligned, both of which are
// forced by the node layout the disassembly shows. That is enough to
// instantiate the template correctly, because the tree never looks inside a
// value except to copy it and to compare its first dword.
//
// The first dword is named `key` rather than left anonymous because the
// lookups compare it: every one of these maps is keyed on a 32-bit value, and
// in every one of them the comparison in the original is unsigned.
//
// The node sizes below are not chosen — they are read off the allocation in
// each _Buynode and checked twice over: against the offset of the colour byte
// in the disassembly, and against the overflow limit each _Insert compares the
// size to, which is 0xffffffff / sizeof(value) - 1 and so pins the value width
// exactly. The static_asserts are those two checks written down.

namespace nfs::stl {

// A value of N + 1 dwords, the first of which is the key.
template <unsigned N>
struct Words {
    unsigned key;
    unsigned rest[N];
};

template <>
struct Words<0> {
    unsigned key;
};

// The narrowest of them: a two-byte value, which pulls the whole node down to
// sixteen bytes because it also drops the node's alignment to two.
struct Half {
    unsigned short key;
};

// The one value in this set that is eight-aligned. The alignment is not a
// guess: it is what puts the value at +0x10 instead of +0x0c and pads the node
// out to 0x30, and both of those are in the disassembly.
struct alignas(8) Value24 {
    unsigned key;
    unsigned rest[5];
};

// The small-block pool, with and without the "STL" tag. Neither of these trees
// can reach the overflow branch — the smallest of them would need 0x0AAAAAA9
// entries — but the check is what the original does, and it is kept.
template <typename V, bool Tagged>
struct PoolTraits {
    using Value = V;
    static void* Allocate(unsigned size) {
        return memory::PoolAlloc(size, Tagged ? memory::kStlTag : nullptr);
    }
    static void Free(void* block, unsigned size) {
        memory::PoolFree(block, size, Tagged ? memory::kStlTag : nullptr);
    }
    // A value of plain words needs nothing taken down. The one traits below
    // that does overrides this.
    static void Destroy(V*) {}
    static void TooLong() { ReportTooLong(); }
};

// The eleven instantiations. These are structs deriving from the traits rather
// than aliases of it, and the reason is the checker: make abi matches the
// demangled template argument in the module against the text inside
// NFS_BIND_CODE, and an alias is gone by then — PoolTraits<Words<1>, false>
// comes back where Node18 was written, and 264 registrations went unverified
// because of it. A derived type keeps its own name in the symbol.
struct Node10 : PoolTraits<Half, false> {};
struct Node14 : PoolTraits<Words<0>, false> {};
struct Node14Stl : PoolTraits<Words<0>, true> {};
struct Node18 : PoolTraits<Words<1>, false> {};
struct Node18Stl : PoolTraits<Words<1>, true> {};
struct Node1c : PoolTraits<Words<2>, false> {};
struct Node20 : PoolTraits<Words<3>, false> {};
struct Node24 : PoolTraits<Words<4>, false> {};
struct Node28 : PoolTraits<Words<5>, false> {};
struct Node2c : PoolTraits<Words<6>, false> {};
struct Node30 : PoolTraits<Value24, false> {};

// 0x005F0980 and 0x00616DE0 -- the same 0x24-byte node Node24 has, but the
// value is a key and a vector of words rather than five plain words, and
// erase(iterator) gives the vector's buffer back before the node goes. That
// teardown is the only thing that separates those two bodies from the eleven
// above: forty-five bytes at the tail, and nothing else.
//
// The size handed to the pool is the capacity, not the length: the original
// subtracts `first` from `end`, and `sar 2` then `shl 2` on the byte distance
// is the element count multiplied back out. The three pointers are cleared on
// both paths, including the one where there was no buffer to give back.
struct KeyAndVector {
    unsigned key;       // +0x00
    void* allocator;    // +0x04  std::allocator, empty, never read
    unsigned* first;    // +0x08
    unsigned* last;     // +0x0c
    unsigned* end;      // +0x10
};

struct Node24Vector : PoolTraits<KeyAndVector, false> {
    static void Destroy(KeyAndVector* value) {
        if (value->first != nullptr) {
            memory::PoolFree(
                value->first,
                static_cast<unsigned>(value->end - value->first) * 4u, nullptr);
        }
        value->first = nullptr;
        value->last = nullptr;
        value->end = nullptr;
    }
};

static_assert(sizeof(TreeNode<Half>) == 0x10);
static_assert(sizeof(TreeNode<Words<0>>) == 0x14);
static_assert(sizeof(TreeNode<Words<1>>) == 0x18);
static_assert(sizeof(TreeNode<Words<2>>) == 0x1c);
static_assert(sizeof(TreeNode<Words<3>>) == 0x20);
static_assert(sizeof(TreeNode<Words<4>>) == 0x24);
static_assert(sizeof(TreeNode<Words<5>>) == 0x28);
static_assert(sizeof(TreeNode<Words<6>>) == 0x2c);
static_assert(sizeof(TreeNode<Value24>) == 0x30);

static_assert(offsetof(TreeNode<Half>, color) == 0x0e);
static_assert(offsetof(TreeNode<Words<0>>, color) == 0x10);
static_assert(offsetof(TreeNode<Words<1>>, color) == 0x14);
static_assert(offsetof(TreeNode<Words<2>>, color) == 0x18);
static_assert(offsetof(TreeNode<Words<3>>, color) == 0x1c);
static_assert(offsetof(TreeNode<Words<4>>, color) == 0x20);
static_assert(offsetof(TreeNode<Words<5>>, color) == 0x24);
static_assert(offsetof(TreeNode<Words<6>>, color) == 0x28);
static_assert(offsetof(TreeNode<Value24>, color) == 0x28);

static_assert(offsetof(TreeNode<Value24>, value) == 0x10);

static_assert(sizeof(TreeNode<KeyAndVector>) == 0x24);
static_assert(offsetof(TreeNode<KeyAndVector>, color) == 0x20);
static_assert(offsetof(TreeNode<KeyAndVector>, value) == 0x0c);

static_assert(kMaxSize<Half> == 0x7ffffffe);
static_assert(kMaxSize<Words<0>> == 0x3ffffffe);
static_assert(kMaxSize<Words<1>> == 0x1ffffffe);
static_assert(kMaxSize<Words<2>> == 0x15555554);
static_assert(kMaxSize<Words<4>> == 0x0ccccccb);
static_assert(kMaxSize<Value24> == 0x0aaaaaa9);

}  // namespace nfs::stl
