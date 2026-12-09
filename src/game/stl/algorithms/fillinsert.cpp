#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::stl {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// A vector with its own table (+0x00): elements from +0x04, capacity in
// elements at +0x08, size at +0x0C. Slot +0x14 hears the size about to be
// needed, slot +0x04 allocates (count, alignment), slot +0x08 frees (block,
// capacity). 0x004C0EC0 and 0x004C1020 are one member for elements of two
// and three words: insert `count` copies of `**value` at `where`, `ret 0xc`.
//
// The size and capacity are read again after slot +0x14, but the old block is
// the one read on entry, and it is freed only when an allocation replaced it.
// Every placement is guarded against a null destination, as MSVC wrote it.
template <unsigned Words>
struct Element_4c0ec0 {
    unsigned word[Words];
};

using AnnounceFn = void NFS_THISCALL(void* self, unsigned count);
using AllocateFn = void* NFS_THISCALL(void* self, unsigned count,
                                      unsigned alignment);
using ReleaseBlockFn = void NFS_THISCALL(void* self, void* block,
                                         unsigned capacity);

template <unsigned Words>
inline void Place_4c0ec0(Element_4c0ec0<Words>* destination,
                         const Element_4c0ec0<Words>* source) {
    if (destination != nullptr) {
        for (unsigned at = 0; at < Words; ++at) {
            destination->word[at] = source->word[at];
        }
    }
}

template <unsigned Words>
void NFS_THISCALL FillInsert_4c0ec0(
    void* self, Element_4c0ec0<Words>* where, unsigned count,
    const Element_4c0ec0<Words>* const* value) {
    using Element = Element_4c0ec0<Words>;
    Element* const old = At<Element*>(self, 0x4u);
    unsigned capacity = At<unsigned>(self, 0x8u);
    unsigned size = At<unsigned>(self, 0xcu);
    unsigned index = static_cast<unsigned>(where - old);
    unsigned grown = size + count;
    if (grown > capacity) {
        Slot<AnnounceFn>(self, 0x14u)(self, grown);
        index = static_cast<unsigned>(where - At<Element*>(self, 0x4u));
        size = At<unsigned>(self, 0xcu);
        capacity = At<unsigned>(self, 0x8u);
        grown = size + count;
        if (grown > capacity) {
            ::nfs::StoreWord<void*>(
                self, 0x4u,
                Slot<AllocateFn>(self, 0x4u)(self, grown, 0x10u));
            At<unsigned>(self, 0x8u) = grown;
        }
    }
    At<unsigned>(self, 0xcu) = grown;

    if (old != At<Element*>(self, 0x4u)) {
        for (unsigned at = 0; at < index; ++at) {
            Place_4c0ec0<Words>(At<Element*>(self, 0x4u) + at, old + at);
            __asm__("" : "+r"(at));
        }
    }
    const Element* from = old + size - 1;
    unsigned to = grown;
    for (unsigned left = size - index; left != 0; --left) {
        Place_4c0ec0<Words>(At<Element*>(self, 0x4u) + to - 1, from);
        --to;
        --from;
        __asm__("" : "+r"(from));
    }
    unsigned at = index;
    for (unsigned left = count; left != 0; --left) {
        Place_4c0ec0<Words>(At<Element*>(self, 0x4u) + at, *value);
        ++at;
        __asm__("" : "+r"(at));
    }
    if (old != nullptr && old != At<Element*>(self, 0x4u)) {
        Slot<ReleaseBlockFn>(self, 0x8u)(self, old, capacity);
    }
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x004c0ec0, nfs::stl::FillInsert_4c0ec0<2u>);
NFS_DIAGNOSTIC_CODE(0x004c0ec0, nfs::stl::FillInsert_4c0ec0<2u>);
NFS_BIND_CODE(0x004c1020, nfs::stl::FillInsert_4c0ec0<3u>);
NFS_DIAGNOSTIC_CODE(0x004c1020, nfs::stl::FillInsert_4c0ec0<3u>);
