#include "game/memory/pools/slotpool.h"
#include "game/audio/memory/sound_heap.h"
#include "game/memory/heap/general_heap.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/audio/legacy/audiomem.h"
#include "game/memory/pools/objpool.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void HeapFree(void* block);
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory



// Allocate, Free, zEAXSound.obj.

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

void* AllocateSoundHeap(int size, unsigned flags) {
    const auto* const pool = reinterpret_cast<const volatile unsigned*>(NFS_AT(data_008EE558));
    const int largest = static_cast<int>(memory::GeneralHeap::LargestFreeBlock(*pool));
    if (size > largest) {
        memory::GeneralHeap::DumpPool(static_cast<int>(*pool), 0, 0x7fffffff);
        return memory::GeneralHeap::Allocate(static_cast<unsigned>(size), flags);
    }
    return memory::GeneralHeap::Allocate(static_cast<unsigned>(size), (*pool & 0xfu) + flags);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B86E0, 26 bytes. Forwards three words to the audio allocator
// 0x004AC040 (thiscall `ret 0xc`) of the manager 0x00912840. Cdecl, `ret`.
void* Allocate_4b86e0(unsigned size, unsigned name, unsigned bottom) {
    return Alloc(size, reinterpret_cast<const char*>(name), bottom);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B8700, 83 bytes. The cdecl twin of 0x004B6150 with flags 0x1000:
// size and an unused label.
void* Allocate_4b8700(int size, const char*) {
    return AllocateSoundHeap(size, 0x1000u);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using FreeFn_4b8760 = void(void* block);

}  // namespace

// 0x004B8760, 16 bytes. Frees a non-null block through the general heap
// 0x004655F0. Cdecl, `ret`.
void Free_4b8760(void* block) {
    if (block != nullptr) {
        ::nfs::Named<FreeFn_4b8760>(&::nfs::memory::HeapFree)(block);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B8770, 16 bytes. Byte-for-byte twin of 0x004B8760. Cdecl, `ret`.
void Free_4b8770(void* block) {
    if (block != nullptr) {
        ::nfs::Named<FreeFn_4b8760>(&::nfs::memory::HeapFree)(block);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using AdapterFn_4ba5f0 = void*(void* pool);

}  // namespace

// 0x004BA5F0, 17 bytes. Allocates from the pool held at 0x00911F58
// (0x00466340, cdecl); the three stack words are never read. Stdcall,
// `ret 0xc`.
void* NFS_STDCALL Allocate_4ba5f0(unsigned /*unused*/, unsigned /*unused*/,
                                  unsigned /*unused*/) {
    return reinterpret_cast<::nfs::memory::SlotPool*>(
        NFS_OBJ(bss_00911F58))->Allocate();
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using AllocSlotFn_4ba610 = unsigned NFS_THISCALL(void* self, unsigned size,
                                                 unsigned name,
                                                 unsigned flags);

}  // namespace

// 0x004BA610, 22 bytes. Slot +0x04 of this with the first word, the name
// held at 0x008EE560 and zero; the other four words are never read.
// Thiscall, five stack words, `ret 0x14`.
unsigned NFS_THISCALL Allocate_4ba610(void* self, unsigned size,
                                      unsigned /*unused*/,
                                      unsigned /*unused*/,
                                      unsigned /*unused*/,
                                      unsigned /*unused*/) {
    return Slot<AllocSlotFn_4ba610>(self, 0x4u)(
        self, size, Global<unsigned>(NFS_AT(data_008EE560)), 0u);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using PoolFreeFn_4ba630 = void(void* pool, void* block);

}  // namespace

// 0x004BA630, 23 bytes. Returns the block to the pool held at 0x00911F58
// (0x00463CA0, cdecl); the second word is never read. Stdcall, `ret 0x8`.
void NFS_STDCALL Free_4ba630(void* block, unsigned /*unused*/) {
    ::nfs::CodeAt<PoolFreeFn_4ba630>(0x00463ca0u)(NFS_OBJ(bss_00911F58),
                                                  block);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004D1EC0, 25 bytes. Allocates from the audio manager 0x00912840
// (0x004AC040, thiscall `ret 0xc`) from the top. Stdcall, `ret 0x8`.
void* NFS_STDCALL Allocate_4d1ec0(unsigned size, unsigned name) {
    return Alloc(size, reinterpret_cast<const char*>(name), 0u);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x006FEE00, 23 bytes. Allocates from the audio manager 0x00912840
// (0x004AC040, thiscall `ret 0xc`) under the name 0x008B1CCC, from the
// top. Cdecl, `ret`.
void* Allocate_6fee00(unsigned size) {
    return Alloc(size, reinterpret_cast<const char*>(NFS_AT(rdata_008B1CCC)), 0u);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using FreeFn_700120 = void(void* block);

}  // namespace

// 0x00700120, 18 bytes. Frees a non-null block through the general heap
// 0x004655F0; this is never read. Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL Free_700120(void* /*self*/, void* block) {
    if (block != nullptr) {
        ::nfs::Named<FreeFn_700120>(&::nfs::memory::HeapFree)(block);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b86e0, nfs::audio::Allocate_4b86e0);
NFS_DIAGNOSTIC_CODE(0x004b86e0, nfs::audio::Allocate_4b86e0);
NFS_BIND_CODE(0x004b8700, nfs::audio::Allocate_4b8700);
NFS_DIAGNOSTIC_CODE(0x004b8700, nfs::audio::Allocate_4b8700);
NFS_BIND_CODE(0x004b8760, nfs::audio::Free_4b8760);
NFS_DIAGNOSTIC_CODE(0x004b8760, nfs::audio::Free_4b8760);
NFS_BIND_CODE(0x004b8770, nfs::audio::Free_4b8770);
NFS_DIAGNOSTIC_CODE(0x004b8770, nfs::audio::Free_4b8770);
NFS_BIND_CODE(0x004ba5f0, nfs::audio::Allocate_4ba5f0);
NFS_DIAGNOSTIC_CODE(0x004ba5f0, nfs::audio::Allocate_4ba5f0);
NFS_BIND_CODE(0x004ba610, nfs::audio::Allocate_4ba610);
NFS_DIAGNOSTIC_CODE(0x004ba610, nfs::audio::Allocate_4ba610);
NFS_BIND_CODE(0x004ba630, nfs::audio::Free_4ba630);
NFS_DIAGNOSTIC_CODE(0x004ba630, nfs::audio::Free_4ba630);
NFS_BIND_CODE(0x004d1ec0, nfs::audio::Allocate_4d1ec0);
NFS_DIAGNOSTIC_CODE(0x004d1ec0, nfs::audio::Allocate_4d1ec0);
NFS_BIND_CODE(0x006fee00, nfs::audio::Allocate_6fee00);
NFS_DIAGNOSTIC_CODE(0x006fee00, nfs::audio::Allocate_6fee00);
NFS_BIND_CODE(0x00700120, nfs::audio::Free_700120);
NFS_DIAGNOSTIC_CODE(0x00700120, nfs::audio::Free_700120);
