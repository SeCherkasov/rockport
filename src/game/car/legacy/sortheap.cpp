#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



namespace nfs::car {

namespace {

// The twenty-four byte element 0x0067B110 moves by value.
struct Element67b110 {
    unsigned words[6];
};

}  // namespace

// 0x0067E4D0, 101 bytes. std::pop_heap with a predicate over 24-byte
// elements: when the range holds more than one, the pop step 0x00676BF0
// (cdecl; the call pushes eleven words, `add esp,0x2c`, the last a zero the
// callee does not read) gets (first, last-1, last-1, copy of last[-1],
// pred, 0). Cdecl, bare `ret`.
using Pop67e4d0Fn = void(Element67b110* first, Element67b110* last,
                         Element67b110* destination, Element67b110 value,
                         void* pred, int);

// 0x006805C0, 145 bytes. std::sort_heap with a predicate over 24-byte
// elements: while more than one element remains, the pop step 0x00676BF0
// moves the top to the back (same eleven-word call as 0x0067E4D0) and the
// range shrinks by one. Cdecl, bare `ret`.
void SortHeap_6805c0(Element67b110* first, Element67b110* last,
                     void* pred) {
    while (last - first > 1) {
        Element67b110* const back = last - 1;
        ::nfs::CodeAt<Pop67e4d0Fn>(0x00676bf0u)(first, back, back, *back,
                                                pred, 0);
        last = back;
    }
}
// The forty-eight byte element the heap helpers at 0x006B1770 / 0x006B1810
// move by value.
struct Element6b1770 {
    unsigned words[12];
};

using Adjust6b1770Fn = void(Element6b1770* first, int hole, int count,
                            Element6b1770 value);

// 0x006B7570, 148 bytes. sort_heap over 48-byte elements: while more than
// one element is left, the pop_heap of 0x006B1810 is done in place (the
// last saved, the first moved into its place, 0x006A6C00 re-sifting the
// saved one over the shorter range) and the range shrinks by one. Cdecl,
// bare `ret`.
void SortHeap_6b7570(Element6b1770* first, Element6b1770* last) {
    while (last - first > 1) {
        Element6b1770* const back = last - 1;
        const Element6b1770 saved = *back;
        *back = *first;
        ::nfs::CodeAt<Adjust6b1770Fn>(0x006a6c00u)(
            first, 0, static_cast<int>(back - first), saved);
        last = back;
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006805c0, nfs::car::SortHeap_6805c0);
NFS_DIAGNOSTIC_CODE(0x006805c0, nfs::car::SortHeap_6805c0);
NFS_BIND_CODE(0x006b7570, nfs::car::SortHeap_6b7570);
NFS_DIAGNOSTIC_CODE(0x006b7570, nfs::car::SortHeap_6b7570);
