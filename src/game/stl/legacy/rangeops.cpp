#include "game/containers/sorted_pair_lookup.h"
#include <cstdint>

#include "core/hook.h"
#include "core/original.h"

// Ten algorithms MSVC 7.1 instantiated over and over: whole-function copies of
// the same std:: template with a different element type each time, folded by
// nothing, identical to the byte. Ninety-one functions between them.
//
// Six of the ten work on eight-byte elements keyed on the first word — the
// value_type of a map iterated as a sorted vector, which is what the game's
// lookup tables are. The two searches differ from each other in one bit of one
// opcode: 0x004C9990's compare is `element >= key` and 0x004C9940's is
// `key < element`, which is lower_bound against upper_bound. They are next to
// each other in the image, they are fifty bytes apart, and they were the one
// place in this batch where getting the sense of the comparison backwards
// would have compiled, linked and passed every mechanical check.
//
// Nothing here allocates and nothing here calls out. What can go wrong with
// them is arithmetic, so the arithmetic is spelled the way the original spells
// it: `cdq; sub eax,edx; sar eax,1` is a signed halving that rounds toward
// zero, which is C's `/ 2` and not C's `>> 1`.

namespace nfs::stl {

// The element the six eight-byte algorithms move around. Only the first word is
// ever compared; the second is carried along.
struct Pair {
    unsigned key;
    unsigned value;
};


// std::iter_swap over eight-byte elements.
Pair* SwapPairs(Pair* left, Pair* right) {
    const unsigned key = left->key;
    const unsigned value = left->value;
    left->key = right->key;
    left->value = right->value;
    right->value = value;
    right->key = key;
    return left;
}

// std::iter_swap over four-byte elements.
unsigned* SwapWords(unsigned* left, unsigned* right) {
    const unsigned value = *left;
    *left = *right;
    *right = value;
    return left;
}

// The median-of-three the sort picks its pivot with: three compares and up to
// three swaps, leaving the middle element as the median. Spelled out rather
// than looped because that is how it was inlined.
Pair* Median3Pairs(Pair* first, Pair* middle, Pair* last) {
    if (middle->key < first->key) {
        SwapPairs(middle, first);
    }
    if (last->key < middle->key) {
        SwapPairs(last, middle);
    }
    if (middle->key < first->key) {
        SwapPairs(middle, first);
    }
    return middle;
}

// The comparator itself: less-than on the first word, as an object with the
// left-hand side in ecx. `sbb eax,eax; neg eax` is the borrow turned into 0 or
// 1 — the compare is unsigned, and reading it as signed is the standing trap
// with this pair of instructions.
int NFS_THISCALL LessFirstWord(const unsigned* self, const unsigned* other) {
    return *self < *other;
}

// std::vector::empty over four-byte elements, with the null test for a vector
// that has never allocated. Both halves compute a value and then ask whether it
// is zero, which is the STL's `size() == 0` surviving inlining intact.
bool NFS_THISCALL EmptyRange4(const unsigned* self) {
    const unsigned first = self[1];
    if (first == 0) {
        return true;
    }
    return (static_cast<int>(self[2] - first) >> 2) == 0;
}

// 0x0041B300. The same over 32-byte elements: `sar eax,0x5` in place of the
// `sar eax,0x2` above, and nothing else.
bool NFS_THISCALL EmptyRange32(const unsigned* self) {
    const unsigned first = self[1];
    if (first == 0) {
        return true;
    }
    return (static_cast<int>(self[2] - first) >> 5) == 0;
}

// std::find over a singly linked chain: the node's link is at +0x00 and the
// word compared is at +0x08. The original has two copies of the return, one
// per exit of the loop; they are the same two instructions.
unsigned** FindInChain(unsigned** result, unsigned* first,
                       const unsigned* last, const unsigned* wanted) {
    if (first != last) {
        const unsigned key = *wanted;
        while (first[2] != key) {
            first = reinterpret_cast<unsigned*>(first[0]);
            if (first == last) {
                break;
            }
        }
    }
    *result = first;
    return result;
}


// The STL's construct() with the null test MSVC left in it, on a four-byte
// element: eleven copies, one per instantiation.
unsigned* StoreIfNotNull(unsigned* dest, const unsigned* value) {
    if (dest != nullptr) {
        *dest = *value;
    }
    return dest;
}

// A container's block header: the allocation starts four bytes before the data
// pointer, and a container that never allocated has none. Two shapes, one
// reading the pointer out of the object and one taking it in ecx directly.
void* NFS_THISCALL IconPanel_GetHead(void* const* self) {
    auto* const data = static_cast<unsigned char*>(self[1]);
    if (data == nullptr) {
        return nullptr;
    }
    return data - 4;
}

void* NFS_THISCALL BlockOfPointer(void* data) {
    if (data == nullptr) {
        return nullptr;
    }
    return static_cast<unsigned char*>(data) - 4;
}

// Unlink a node from a doubly linked list and poison its links.
//
// The list keeps a count at +0x04, its head at +0x08 and its tail at +0x0C; a
// node's next is at +0x04 and its prev at +0x08. Both ends are patched by
// comparison rather than by testing the node's own links, and both neighbours
// are tested for null before being written through — so this survives being
// handed a node that is already half out of the list.
//
// 0xABADCAFE goes into both links afterwards. It is not a value anything reads:
// it is there so that a use-after-unlink lands on an address that says where it
// came from instead of on a plausible pointer.
void NFS_THISCALL UnlinkAndPoison(void* self, unsigned* node) {
    if (node == nullptr) {
        return;
    }
    auto* const list = static_cast<unsigned*>(self);
    if (reinterpret_cast<unsigned>(node) == list[2]) {
        list[2] = node[1];
    }
    if (reinterpret_cast<unsigned>(node) == list[3]) {
        list[3] = node[2];
    }
    if (unsigned* const prev = reinterpret_cast<unsigned*>(node[2])) {
        prev[1] = node[1];
    }
    if (unsigned* const next = reinterpret_cast<unsigned*>(node[1])) {
        next[2] = node[2];
    }
    node[1] = 0xabadcafeu;
    node[2] = 0xabadcafeu;
    --list[1];
}

// The comparator once more, as a free function that cleans its own arguments
// and dereferences both sides.
int NFS_STDCALL LessThroughPointers(const unsigned* left,
                                    const unsigned* right) {
    return *left < *right;
}


// std::swap over a whole object: copy it out to the stack, copy the other one
// over it, copy the stack copy back. Three block moves and a temporary as big
// as the object, which is what the STL's swap looks like when the type has no
// swap of its own.
template <unsigned Count>
unsigned* SwapBlocks(unsigned* first, unsigned* second) {
    unsigned temp[Count];
    for (unsigned i = 0; i < Count; ++i) { temp[i] = first[i]; }
    for (unsigned i = 0; i < Count; ++i) { first[i] = second[i]; }
    for (unsigned i = 0; i < Count; ++i) { second[i] = temp[i]; }
    return first;
}

// 0x005D51F0. `std::map::find` written out over the same sorted run of pairs:
// lower_bound for the first element not below the key, and then one equality
// test to tell "found" from "the place it would go". The key travels as a
// value, not as a pointer -- the original copies it into an eight-byte pair on
// its own stack (`{key, 0}`) and hands lower_bound the address of that, which
// is what makes the two halves share one comparator.
//
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key) {
    unsigned probe[2] = {key, 0u};
    void* const hit =
        ::nfs::containers::SortedPairLookup::LowerBound(first, last, probe);
    if (hit == last) {
        return nullptr;
    }
    if (*static_cast<const unsigned*>(hit) != key) {
        return nullptr;
    }
    return hit;
}

}  // namespace nfs::stl

// std::map::find над отсортированным прогоном пар — 1.
NFS_BIND_CODE(0x005d51f0, nfs::stl::FindPairByKey_5d51f0);
NFS_DIAGNOSTIC_CODE(0x005d51f0, nfs::stl::FindPairByKey_5d51f0);


// iter_swap, 8 байт — 12 копий.
NFS_BIND_CODE(0x00453610, nfs::stl::SwapPairs);
NFS_DIAGNOSTIC_CODE(0x00453610, nfs::stl::SwapPairs);
NFS_BIND_CODE(0x00455640, nfs::stl::SwapPairs);
NFS_DIAGNOSTIC_CODE(0x00455640, nfs::stl::SwapPairs);
NFS_BIND_CODE(0x004b8610, nfs::stl::SwapPairs);
NFS_DIAGNOSTIC_CODE(0x004b8610, nfs::stl::SwapPairs);
NFS_BIND_CODE(0x004c1a80, nfs::stl::SwapPairs);
NFS_DIAGNOSTIC_CODE(0x004c1a80, nfs::stl::SwapPairs);
NFS_BIND_CODE(0x005cdfe0, nfs::stl::SwapPairs);
NFS_DIAGNOSTIC_CODE(0x005cdfe0, nfs::stl::SwapPairs);
NFS_BIND_CODE(0x005ce010, nfs::stl::SwapPairs);
NFS_DIAGNOSTIC_CODE(0x005ce010, nfs::stl::SwapPairs);
NFS_BIND_CODE(0x005d18f0, nfs::stl::SwapPairs);
NFS_DIAGNOSTIC_CODE(0x005d18f0, nfs::stl::SwapPairs);
NFS_BIND_CODE(0x005d1920, nfs::stl::SwapPairs);
NFS_DIAGNOSTIC_CODE(0x005d1920, nfs::stl::SwapPairs);
NFS_BIND_CODE(0x005e22c0, nfs::stl::SwapPairs);
NFS_DIAGNOSTIC_CODE(0x005e22c0, nfs::stl::SwapPairs);
NFS_BIND_CODE(0x005e7cb0, nfs::stl::SwapPairs);
NFS_DIAGNOSTIC_CODE(0x005e7cb0, nfs::stl::SwapPairs);
NFS_BIND_CODE(0x006cecf0, nfs::stl::SwapPairs);
NFS_DIAGNOSTIC_CODE(0x006cecf0, nfs::stl::SwapPairs);
NFS_BIND_CODE(0x006da130, nfs::stl::SwapPairs);
NFS_DIAGNOSTIC_CODE(0x006da130, nfs::stl::SwapPairs);

// iter_swap, 4 байта — 13 копий.
NFS_BIND_CODE(0x0040fc90, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x0040fc90, nfs::stl::SwapWords);
NFS_BIND_CODE(0x0041e6f0, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x0041e6f0, nfs::stl::SwapWords);
NFS_BIND_CODE(0x004e4d00, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x004e4d00, nfs::stl::SwapWords);
NFS_BIND_CODE(0x004eb4d0, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x004eb4d0, nfs::stl::SwapWords);
NFS_BIND_CODE(0x005e1a10, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x005e1a10, nfs::stl::SwapWords);
NFS_BIND_CODE(0x005e2300, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x005e2300, nfs::stl::SwapWords);
NFS_BIND_CODE(0x005e7ce0, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x005e7ce0, nfs::stl::SwapWords);
NFS_BIND_CODE(0x0066f9f0, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x0066f9f0, nfs::stl::SwapWords);
NFS_BIND_CODE(0x00676bd0, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x00676bd0, nfs::stl::SwapWords);
NFS_BIND_CODE(0x00703f20, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x00703f20, nfs::stl::SwapWords);
NFS_BIND_CODE(0x00703fa0, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x00703fa0, nfs::stl::SwapWords);
NFS_BIND_CODE(0x00706fb0, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x00706fb0, nfs::stl::SwapWords);
NFS_BIND_CODE(0x00707010, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x00707010, nfs::stl::SwapWords);
NFS_BIND_CODE(0x007265b0, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x007265b0, nfs::stl::SwapWords);
NFS_BIND_CODE(0x0072b670, nfs::stl::SwapWords);
NFS_DIAGNOSTIC_CODE(0x0072b670, nfs::stl::SwapWords);

// медиана трёх — 4 копий.
NFS_BIND_CODE(0x004c1ad0, nfs::stl::Median3Pairs);
NFS_DIAGNOSTIC_CODE(0x004c1ad0, nfs::stl::Median3Pairs);
NFS_BIND_CODE(0x005d1970, nfs::stl::Median3Pairs);
NFS_DIAGNOSTIC_CODE(0x005d1970, nfs::stl::Median3Pairs);
NFS_BIND_CODE(0x005d19d0, nfs::stl::Median3Pairs);
NFS_DIAGNOSTIC_CODE(0x005d19d0, nfs::stl::Median3Pairs);
NFS_BIND_CODE(0x005e7d00, nfs::stl::Median3Pairs);
NFS_DIAGNOSTIC_CODE(0x005e7d00, nfs::stl::Median3Pairs);

// компаратор — 20 копий.
NFS_BIND_CODE(0x0040f750, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x0040f750, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x00450f40, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x00450f40, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x00450fb0, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x00450fb0, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x004524a0, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x004524a0, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x004ab080, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x004ab080, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x004b82b0, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x004b82b0, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x004fdf30, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x004fdf30, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x005c5c20, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x005c5c20, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x005c5c60, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x005c5c60, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x005c7560, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x005c7560, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x005c7630, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x005c7630, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x005cbbe0, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x005cbbe0, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x005ccd50, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x005ccd50, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x005cdd90, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x005cdd90, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x005cddf0, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x005cddf0, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x005cde10, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x005cde10, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x005da930, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x005da930, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x0061fe20, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x0061fe20, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x0066a680, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x0066a680, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x006e8ca0, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x006e8ca0, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x007024c0, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x007024c0, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x00703c10, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x00703c10, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x00703c30, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x00703c30, nfs::stl::LessFirstWord);
NFS_BIND_CODE(0x00703c50, nfs::stl::LessFirstWord);
NFS_DIAGNOSTIC_CODE(0x00703c50, nfs::stl::LessFirstWord);

// empty() — 8 копий.
NFS_BIND_CODE(0x0040b7c0, nfs::stl::EmptyRange4);
NFS_DIAGNOSTIC_CODE(0x0040b7c0, nfs::stl::EmptyRange4);
NFS_BIND_CODE(0x0041b300, nfs::stl::EmptyRange32);
NFS_DIAGNOSTIC_CODE(0x0041b300, nfs::stl::EmptyRange32);
NFS_BIND_CODE(0x004b69c0, nfs::stl::EmptyRange4);
NFS_DIAGNOSTIC_CODE(0x004b69c0, nfs::stl::EmptyRange4);
NFS_BIND_CODE(0x005cd490, nfs::stl::EmptyRange4);
NFS_DIAGNOSTIC_CODE(0x005cd490, nfs::stl::EmptyRange4);
NFS_BIND_CODE(0x006a4f90, nfs::stl::EmptyRange4);
NFS_DIAGNOSTIC_CODE(0x006a4f90, nfs::stl::EmptyRange4);
NFS_BIND_CODE(0x006a4fc0, nfs::stl::EmptyRange4);
NFS_DIAGNOSTIC_CODE(0x006a4fc0, nfs::stl::EmptyRange4);
NFS_BIND_CODE(0x00702230, nfs::stl::EmptyRange4);
NFS_DIAGNOSTIC_CODE(0x00702230, nfs::stl::EmptyRange4);
NFS_BIND_CODE(0x007022d0, nfs::stl::EmptyRange4);
NFS_DIAGNOSTIC_CODE(0x007022d0, nfs::stl::EmptyRange4);
NFS_BIND_CODE(0x00702320, nfs::stl::EmptyRange4);
NFS_DIAGNOSTIC_CODE(0x00702320, nfs::stl::EmptyRange4);
NFS_BIND_CODE(0x00702470, nfs::stl::EmptyRange4);
NFS_DIAGNOSTIC_CODE(0x00702470, nfs::stl::EmptyRange4);

// find по цепочке — 6 копий.
NFS_BIND_CODE(0x00425390, nfs::stl::FindInChain);
NFS_DIAGNOSTIC_CODE(0x00425390, nfs::stl::FindInChain);
NFS_BIND_CODE(0x00425430, nfs::stl::FindInChain);
NFS_DIAGNOSTIC_CODE(0x00425430, nfs::stl::FindInChain);
NFS_BIND_CODE(0x00425460, nfs::stl::FindInChain);
NFS_DIAGNOSTIC_CODE(0x00425460, nfs::stl::FindInChain);
NFS_BIND_CODE(0x00425490, nfs::stl::FindInChain);
NFS_DIAGNOSTIC_CODE(0x00425490, nfs::stl::FindInChain);
NFS_BIND_CODE(0x004567d0, nfs::stl::FindInChain);
NFS_DIAGNOSTIC_CODE(0x004567d0, nfs::stl::FindInChain);
NFS_BIND_CODE(0x00456800, nfs::stl::FindInChain);
NFS_DIAGNOSTIC_CODE(0x00456800, nfs::stl::FindInChain);
NFS_BIND_CODE(0x0047b950, nfs::stl::FindInChain);
NFS_DIAGNOSTIC_CODE(0x0047b950, nfs::stl::FindInChain);
NFS_BIND_CODE(0x00676630, nfs::stl::FindInChain);
NFS_DIAGNOSTIC_CODE(0x00676630, nfs::stl::FindInChain);
NFS_BIND_CODE(0x006f3d20, nfs::stl::FindInChain);
NFS_DIAGNOSTIC_CODE(0x006f3d20, nfs::stl::FindInChain);
NFS_BIND_CODE(0x00708f20, nfs::stl::FindInChain);
NFS_DIAGNOSTIC_CODE(0x00708f20, nfs::stl::FindInChain);






// remove_copy — 4.

// construct() — 11.
NFS_BIND_CODE(0x005791e0, nfs::stl::StoreIfNotNull);
NFS_DIAGNOSTIC_CODE(0x005791e0, nfs::stl::StoreIfNotNull);
NFS_BIND_CODE(0x00579220, nfs::stl::StoreIfNotNull);
NFS_DIAGNOSTIC_CODE(0x00579220, nfs::stl::StoreIfNotNull);
NFS_BIND_CODE(0x00579260, nfs::stl::StoreIfNotNull);
NFS_DIAGNOSTIC_CODE(0x00579260, nfs::stl::StoreIfNotNull);
NFS_BIND_CODE(0x005793c0, nfs::stl::StoreIfNotNull);
NFS_DIAGNOSTIC_CODE(0x005793c0, nfs::stl::StoreIfNotNull);
NFS_BIND_CODE(0x005cd9e0, nfs::stl::StoreIfNotNull);
NFS_DIAGNOSTIC_CODE(0x005cd9e0, nfs::stl::StoreIfNotNull);
NFS_BIND_CODE(0x00629db0, nfs::stl::StoreIfNotNull);
NFS_DIAGNOSTIC_CODE(0x00629db0, nfs::stl::StoreIfNotNull);
NFS_BIND_CODE(0x00657a30, nfs::stl::StoreIfNotNull);
NFS_DIAGNOSTIC_CODE(0x00657a30, nfs::stl::StoreIfNotNull);
NFS_BIND_CODE(0x00657a60, nfs::stl::StoreIfNotNull);
NFS_DIAGNOSTIC_CODE(0x00657a60, nfs::stl::StoreIfNotNull);
NFS_BIND_CODE(0x006ceae0, nfs::stl::StoreIfNotNull);
NFS_DIAGNOSTIC_CODE(0x006ceae0, nfs::stl::StoreIfNotNull);
NFS_BIND_CODE(0x007034f0, nfs::stl::StoreIfNotNull);
NFS_DIAGNOSTIC_CODE(0x007034f0, nfs::stl::StoreIfNotNull);
NFS_BIND_CODE(0x0076bdb0, nfs::stl::StoreIfNotNull);
NFS_DIAGNOSTIC_CODE(0x0076bdb0, nfs::stl::StoreIfNotNull);

// заголовок блока по полю — 13.
NFS_BIND_CODE(0x004488d0, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x004488d0, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x00448990, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x00448990, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x005199e0, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x005199e0, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x00519ae0, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x00519ae0, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x00577860, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x00577860, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x00577890, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x00577890, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x005778c0, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x005778c0, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x00577930, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x00577930, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x005779d0, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x005779d0, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x00577c20, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x00577c20, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x00577c50, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x00577c50, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x00577c80, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x00577c80, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x00577cc0, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x00577cc0, nfs::stl::IconPanel_GetHead);
NFS_BIND_CODE(0x007a7d80, nfs::stl::IconPanel_GetHead);
NFS_DIAGNOSTIC_CODE(0x007a7d80, nfs::stl::IconPanel_GetHead);

// заголовок блока по указателю — 16.
NFS_BIND_CODE(0x0040b9c0, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x0040b9c0, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00448560, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00448560, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00448640, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00448640, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00448770, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00448770, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x004488b0, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x004488b0, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00448970, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00448970, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00448a50, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00448a50, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00488280, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00488280, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x004ffa20, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x004ffa20, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00519910, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00519910, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00519b30, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00519b30, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x005778a0, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x005778a0, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00577b20, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00577b20, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00577c00, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00577c00, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00577c60, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00577c60, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00577c90, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00577c90, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00577cb0, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00577cb0, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00577cf0, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00577cf0, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x0073f400, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x0073f400, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x00769a30, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x00769a30, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x007a7b60, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x007a7b60, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x007a7bf0, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x007a7bf0, nfs::stl::BlockOfPointer);
NFS_BIND_CODE(0x007a7d60, nfs::stl::BlockOfPointer);
NFS_DIAGNOSTIC_CODE(0x007a7d60, nfs::stl::BlockOfPointer);

// vector::erase — 3.

// выемка из списка — 2.
NFS_BIND_CODE(0x005aef40, nfs::stl::UnlinkAndPoison);
NFS_DIAGNOSTIC_CODE(0x005aef40, nfs::stl::UnlinkAndPoison);
NFS_BIND_CODE(0x005b3bd0, nfs::stl::UnlinkAndPoison);
NFS_DIAGNOSTIC_CODE(0x005b3bd0, nfs::stl::UnlinkAndPoison);

// lower_bound без слота — 2.

// компаратор, stdcall — 7.
NFS_BIND_CODE(0x00452e70, nfs::stl::LessThroughPointers);
NFS_DIAGNOSTIC_CODE(0x00452e70, nfs::stl::LessThroughPointers);
NFS_BIND_CODE(0x004fff70, nfs::stl::LessThroughPointers);
NFS_DIAGNOSTIC_CODE(0x004fff70, nfs::stl::LessThroughPointers);
NFS_BIND_CODE(0x00577e60, nfs::stl::LessThroughPointers);
NFS_DIAGNOSTIC_CODE(0x00577e60, nfs::stl::LessThroughPointers);
NFS_BIND_CODE(0x005df000, nfs::stl::LessThroughPointers);
NFS_DIAGNOSTIC_CODE(0x005df000, nfs::stl::LessThroughPointers);
NFS_BIND_CODE(0x006291b0, nfs::stl::LessThroughPointers);
NFS_DIAGNOSTIC_CODE(0x006291b0, nfs::stl::LessThroughPointers);
NFS_BIND_CODE(0x00655170, nfs::stl::LessThroughPointers);
NFS_DIAGNOSTIC_CODE(0x00655170, nfs::stl::LessThroughPointers);
NFS_BIND_CODE(0x0073f7c0, nfs::stl::LessThroughPointers);
NFS_DIAGNOSTIC_CODE(0x0073f7c0, nfs::stl::LessThroughPointers);

// обмен блоками — 4.
NFS_BIND_CODE(0x00695e90, nfs::stl::SwapBlocks<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00695e90, nfs::stl::SwapBlocks<0xcu>);
NFS_BIND_CODE(0x006a6b00, nfs::stl::SwapBlocks<0xcu>);
NFS_DIAGNOSTIC_CODE(0x006a6b00, nfs::stl::SwapBlocks<0xcu>);
NFS_BIND_CODE(0x00703f50, nfs::stl::SwapBlocks<0xbu>);
NFS_DIAGNOSTIC_CODE(0x00703f50, nfs::stl::SwapBlocks<0xbu>);
NFS_BIND_CODE(0x00706fd0, nfs::stl::SwapBlocks<0xbu>);
NFS_DIAGNOSTIC_CODE(0x00706fd0, nfs::stl::SwapBlocks<0xbu>);

namespace nfs::stl {

unsigned* NFS_THISCALL UnlinkFromEmbeddedList(void* owner, unsigned* node) {
    UnlinkAndPoison(static_cast<char*>(owner) + 0x44, node);
    return node;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0050dbb0, nfs::stl::UnlinkFromEmbeddedList);
NFS_DIAGNOSTIC_CODE(0x0050dbb0, nfs::stl::UnlinkFromEmbeddedList);
