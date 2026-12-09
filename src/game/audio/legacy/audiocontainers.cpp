#include "game/anim/resources/animation_library_allocators.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Reserve_4ea9b0(void* self, unsigned count);
}  // namespace nfs::audio
namespace nfs::stl {
void* NFS_THISCALL ListLinkTail(void* self, unsigned value);
}  // namespace nfs::stl
namespace nfs::sweep05 {
}  // namespace nfs::sweep05



// Advance, Clear, Link, MakeHeap and others, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0049E230, 64 bytes. ScratchBuffer reserve: the use count at +0x8 is
// bumped; a request above the size at +0x4 (unsigned) frees the buffer at
// +0x0, when there is one, through the hook at 0x008EE4D4 (cdecl: block,
// old size), stores the new size and allocates through the hook at
// 0x008EE4D0 (cdecl: size, "ScratchBuffer::mBuffer" at 0x00895DD8).
// Thiscall, `ret 0x4`.
using Reserve49e230FreeFn = void(void* block, unsigned size);
using Reserve49e230AllocFn = void*(unsigned size, const char* name);

void NFS_THISCALL Reserve_49e230(void* self, unsigned size) {
    ++At<int>(self, 0x8);
    const unsigned old = At<unsigned>(self, 0x4);
    if (size <= old) {
        return;
    }
    void* const block = At<void*>(self, 0x0);
    if (block != nullptr) {
        ::nfs::anim::ReadAnimationReleaser<Reserve49e230FreeFn>()(block, old);
    }
    At<unsigned>(self, 0x4) = size;
    At<void*>(self, 0x0) = ::nfs::anim::ReadAnimationAllocator<Reserve49e230AllocFn>()(
        size, reinterpret_cast<const char*>(NFS_AT(rdata_00895DD8)));
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B8540, 21 bytes. Advances the cursor word by twelve bytes per
// element. Cdecl, `ret`.
void Advance_4b8540(unsigned* cursor, unsigned count) {
    *cursor += count * 12u;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004C18D0, 21 bytes. Same as 0x004B8540: the cursor word advanced by
// twelve bytes per element. Cdecl, `ret`.
void Advance_4c18d0(unsigned* cursor, unsigned count) {
    *cursor += count * 12u;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using LinkFn_4c42d0 = void* NFS_THISCALL(void* head, unsigned value);

}  // namespace

// 0x004C42D0, 23 bytes. Links the value at the tail of ring `index` of
// the eight-byte heads from +0x04 (0x004BFCE0, thiscall `ret 0x4`); al is
// one, the upper bytes of eax stay the callee's. Thiscall, two stack
// words, `ret 0x8`.
unsigned NFS_THISCALL Link_4c42d0(void* self, unsigned index,
                                  unsigned value) {
    void* const node = ::nfs::Named<LinkFn_4c42d0>(&::nfs::stl::ListLinkTail)(
        static_cast<unsigned char*>(self) + index * 8u + 4u, value);
    return (reinterpret_cast<unsigned>(node) & 0xffffff00u) | 1u;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x004EA6F0, 83 bytes. push_back of a 20-byte record: a full vector
// (count +0xC not below capacity +0x8, unsigned) asks its slot +0xC
// (thiscall, one word: count + 1) for the new capacity and reserves it
// (0x004EA9B0, thiscall, `ret 0x4`). The record is copied word by word
// to data +0x4 at the count unless that address is null, and the count
// grows. Thiscall, `ret 0x4`.
using Push4ea6f0GrowFn = unsigned NFS_THISCALL(void* self, unsigned count);
using Push4ea6f0ReserveFn = void NFS_THISCALL(void* self,
                                              unsigned capacity);

void NFS_THISCALL PushBack_4ea6f0(void* self, const unsigned* record) {
    const unsigned count = At<unsigned>(self, 0xc);
    if (count >= At<unsigned>(self, 0x8)) {
        const unsigned capacity =
            Slot<Push4ea6f0GrowFn>(self, 0xc)(self, count + 1);
        ::nfs::Named<Push4ea6f0ReserveFn>(&::nfs::audio::Reserve_4ea9b0)(self, capacity);
    }
    unsigned* const at =
        At<unsigned*>(self, 0x4) + At<unsigned>(self, 0xc) * 5;
    if (at != nullptr) {
        at[0] = record[0];
        at[1] = record[1];
        at[2] = record[2];
        at[3] = record[3];
        at[4] = record[4];
    }
    At<unsigned>(self, 0xc) += 1;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004EB550: the sift-down with a predicate, cdecl.
using AdjustHeap4f49f0Fn = void(unsigned* first, int hole, int length,
                                unsigned value, void* less);

// 0x004F49F0, 59 bytes. pop_heap over words with a predicate: when more
// than one word lies in [first, last), the last slot takes the top and the
// old last word sinks from the root through 0x004EB550 over length - 1
// words. The size test is signed on the byte span rounded down to a word,
// as the original's `cmp esi,0x4; jle`. Cdecl, bare `ret`.
void PopHeap_4f49f0(unsigned* first, unsigned* last, void* less) {
    const int span = reinterpret_cast<char*>(last) -
                     reinterpret_cast<char*>(first);
    if ((span & ~3) <= 4) {
        return;
    }
    const unsigned value = last[-1];
    last[-1] = *first;
    ::nfs::CodeAt<AdjustHeap4f49f0Fn>(0x004eb550u)(first, 0, (span - 4) >> 2,
                                                   value, less);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x0070C0F0, 99 bytes. std::make_heap's loop over forty-four-byte
// records: count = (last - first) / 44 (magic 0x2E8BA2E9, `sar 3`),
// and from index count / 2 down to 0 each record is copied by value
// (`rep movs`, eleven words at 0x0070C13A) and sifted down by 0x007097B0
// (cdecl: first, hole, count, record). Callers pass two more dummy
// words (MSVC's distance and value tags); the body never reads them.
// Cdecl, `ret`.
struct Record70c0f0 {
    unsigned words[11];
};
static_assert(sizeof(Record70c0f0) == 0x2c);

using Heap70c0f0AdjustFn = void(Record70c0f0* first, int hole, int count,
                                Record70c0f0 value);

void MakeHeap_70c0f0(Record70c0f0* first, Record70c0f0* last) {
    const int count = static_cast<int>(
        (reinterpret_cast<unsigned char*>(last) -
         reinterpret_cast<unsigned char*>(first)) / 0x2c);
    int hole = count / 2;
    while (hole > 0) {
        --hole;
        ::nfs::CodeAt<Heap70c0f0AdjustFn>(0x007097b0u)(first, hole, count,
                                                first[hole]);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x0070C260, 97 bytes. std::pop_heap's step over forty-four-byte
// records: the last record is saved to a local (`rep movs`), the first
// one copied over it, and the saved one sifted down from index 0 over
// the (last - 1 - first) / 44 records left (0x007097B0, cdecl: first,
// hole, count, record by value). Cdecl, `ret`.
void PopHeap_70c260(Record70c0f0* first, Record70c0f0* last) {
    Record70c0f0* const back = last - 1;
    const Record70c0f0 saved = *back;
    *back = *first;
    const int count = static_cast<int>(
        (reinterpret_cast<unsigned char*>(back) -
         reinterpret_cast<unsigned char*>(first)) / 0x2c);
    ::nfs::CodeAt<Heap70c0f0AdjustFn>(0x007097b0u)(first, 0, count, saved);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0049e230, nfs::audio::Reserve_49e230);
NFS_DIAGNOSTIC_CODE(0x0049e230, nfs::audio::Reserve_49e230);
NFS_BIND_CODE(0x004b8540, nfs::audio::Advance_4b8540);
NFS_DIAGNOSTIC_CODE(0x004b8540, nfs::audio::Advance_4b8540);
NFS_BIND_CODE(0x004c18d0, nfs::audio::Advance_4c18d0);
NFS_DIAGNOSTIC_CODE(0x004c18d0, nfs::audio::Advance_4c18d0);
NFS_BIND_CODE(0x004c42d0, nfs::audio::Link_4c42d0);
NFS_DIAGNOSTIC_CODE(0x004c42d0, nfs::audio::Link_4c42d0);
NFS_BIND_CODE(0x004ea6f0, nfs::audio::PushBack_4ea6f0);
NFS_DIAGNOSTIC_CODE(0x004ea6f0, nfs::audio::PushBack_4ea6f0);
NFS_BIND_CODE(0x004f49f0, nfs::audio::PopHeap_4f49f0);
NFS_DIAGNOSTIC_CODE(0x004f49f0, nfs::audio::PopHeap_4f49f0);
NFS_BIND_CODE(0x0070c0f0, nfs::audio::MakeHeap_70c0f0);
NFS_DIAGNOSTIC_CODE(0x0070c0f0, nfs::audio::MakeHeap_70c0f0);
NFS_BIND_CODE(0x0070c260, nfs::audio::PopHeap_70c260);
NFS_DIAGNOSTIC_CODE(0x0070c260, nfs::audio::PopHeap_70c260);
