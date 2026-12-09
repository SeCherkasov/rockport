#include "game/audio/state/vehicle_sound_registries.h"
#include "game/audio/voices/stitch_playback_banks.h"
#include "core/field.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::array::pairs {
}  // namespace nfs::array::pairs



// Append, Register, zEAXSound.obj.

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
// The growable arrays below: vtable at +0x0, block at +0x4, capacity at
// +0x8, count at +0xC. Slot +0xC answers the new capacity for a wanted
// count (thiscall `ret 0x4`); the grow routine takes it (thiscall `ret 0x4`).
using CapacityFn = unsigned NFS_THISCALL(void* array, unsigned wanted);
using GrowFn = void NFS_THISCALL(void* array, unsigned capacity);

// Shared by 0x004C0A90 and 0x004C0AE0, the same body over two registries
// of four-byte entries: when full the array grows to the capacity its slot
// +0xC names for one more, then `self` is stored at the end (unless that
// address is null) and the count grows. Answers `self`.
template <unsigned Grow>
void* PushSelf(array::Array& registry, void* self) {
    void* const array = &registry;
    unsigned count = static_cast<unsigned>(registry.count);
    if (count >= registry.capacity) {
        const unsigned capacity =
            Slot<CapacityFn>(array, 0xc)(array, count + 1);
        ::nfs::CodeAt<GrowFn>(Grow)(array, capacity);
        count = static_cast<unsigned>(registry.count);
    }
    unsigned* const end = registry.data + count;
    if (end != nullptr) {
        *end = reinterpret_cast<unsigned>(self);
        count = static_cast<unsigned>(registry.count);
    }
    registry.count = static_cast<int>(count + 1u);
    return self;
}

}  // namespace

// 0x004C0A90, 77 bytes. Registers `self` in the array at 0x00913DB0 (grow
// 0x004BFF50). Thiscall, bare `ret`, answers `this`.
void* NFS_THISCALL Register_4c0a90(void* self) {
    return PushSelf<0x004bff50u>(PlayerCarSoundRegistry(), self);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004C0AE0, 77 bytes. The same over the array at 0x00913E10 (grow
// 0x004BFFC0).
void* NFS_THISCALL Register_4c0ae0(void* self) {
    return PushSelf<0x004bffc0u>(HelicopterSoundRegistry(), self);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004C4270, 86 bytes. Appends an eight-byte pair to one of the per-kind
// arrays at 0x009123E0 (stride 0x168), the kind being the signed byte +0x8
// of the record reached through the pair's second word and its +0x1C. When
// full the array grows (slot +0xC, then 0x004C01D0). The pair is copied
// unless the end address is null; answers the new count. Cdecl.
unsigned Append_4c4270(unsigned* pair) {
    const int kind = At<signed char>(
        At<void*>(reinterpret_cast<void*>(pair[1]), 0x1c), 0x8);
    auto* const array = playbackdetail::Bank(static_cast<unsigned>(kind));
    unsigned count = At<unsigned>(array, 0xc);
    if (count >= At<unsigned>(array, 0x8)) {
        const unsigned capacity =
            Slot<CapacityFn>(array, 0xc)(array, count + 1);
        ::nfs::CodeAt<GrowFn>(0x004c01d0u)(array, capacity);
        count = At<unsigned>(array, 0xc);
    }
    unsigned* const end = At<unsigned*>(array, 0x4) + count * 2;
    if (end != nullptr) {
        end[0] = pair[0];
        end[1] = pair[1];
    }
    const unsigned grown = At<unsigned>(array, 0xc) + 1;
    At<unsigned>(array, 0xc) = grown;
    return grown;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004c0a90, nfs::audio::Register_4c0a90);
NFS_DIAGNOSTIC_CODE(0x004c0a90, nfs::audio::Register_4c0a90);
NFS_BIND_CODE(0x004c0ae0, nfs::audio::Register_4c0ae0);
NFS_DIAGNOSTIC_CODE(0x004c0ae0, nfs::audio::Register_4c0ae0);
NFS_BIND_CODE(0x004c4270, nfs::audio::Append_4c4270);
NFS_DIAGNOSTIC_CODE(0x004c4270, nfs::audio::Append_4c4270);
