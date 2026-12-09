#include "game/sim/interface_index_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// ForwardSpeed, zSpeech.obj.

// zSpeech.obj: the player's speed along the direction it faces.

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

// Slot `offset` of the table in the object's first word.
template <class Fn>
Fn* Slot70a600(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(At<unsigned char*>(object, 0x0) + offset);
}

using Object70a600Fn = void* NFS_THISCALL(void* self);
using Find70a600Fn = void* NFS_THISCALL(void* list, unsigned handle);
using Direction70a600Fn = void NFS_THISCALL(void* self, unsigned* out);

// A word the original moves with `mov` and reads with `fld`.
long double Wide70a600(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

}  // namespace

// 0x0070A600, 221 bytes. Without a first player (array 0x0092D87C, count
// 0x0092D884) or an AI interface on its simable (slot 0x04; 0x005D59F0 for
// 0x00403700) the answer is the float at 0x008B21E4. Otherwise the
// velocity +0xBC of what the interface's slot 0x48 answers and the
// direction the simable's slot 0x54 object gives through slot 0x34 are
// kept as words at +0x84 and +0x78, and the answer is their dot product,
// z first, left on the coprocessor at full width. thiscall, bare `ret`.
long double NFS_THISCALL ForwardSpeed_70a600(void* self) {
    const float fallback = NFS_OBJ(rdata_008B21E4);
    if (Global<int>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0) {
        return fallback;
    }
    void* const player = Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset))[0];
    if (player == nullptr) {
        return fallback;
    }
    void* const simable = Slot70a600<Object70a600Fn>(player, 0x4)(player);
    void* const ai = ::nfs::Named<Find70a600Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(simable, 0x4), CodeAddress(0x00403700u));
    if (ai == nullptr) {
        return fallback;
    }
    unsigned char* const body =
        static_cast<unsigned char*>(Slot70a600<Object70a600Fn>(ai, 0x48)(ai));
    const unsigned vx = At<unsigned>(body, 0xbc);
    const unsigned vy = At<unsigned>(body, 0xc0);
    const unsigned vz = At<unsigned>(body, 0xc4);
    void* const again = Slot70a600<Object70a600Fn>(player, 0x4)(player);
    void* const facing = Slot70a600<Object70a600Fn>(again, 0x54)(again);
    unsigned direction[3];
    Slot70a600<Direction70a600Fn>(facing, 0x34)(facing, direction);
    const long double dot = Wide70a600(vz) * Wide70a600(direction[2]) +
                            Wide70a600(vy) * Wide70a600(direction[1]) +
                            Wide70a600(vx) * Wide70a600(direction[0]);
    At<unsigned>(self, 0x84) = vx;
    At<unsigned>(self, 0x88) = vy;
    At<unsigned>(self, 0x8c) = vz;
    At<unsigned>(self, 0x78) = direction[0];
    At<unsigned>(self, 0x7c) = direction[1];
    At<unsigned>(self, 0x80) = direction[2];
    return dot;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070a600, nfs::audio::ForwardSpeed_70a600);
NFS_DIAGNOSTIC_CODE(0x0070a600, nfs::audio::ForwardSpeed_70a600);
