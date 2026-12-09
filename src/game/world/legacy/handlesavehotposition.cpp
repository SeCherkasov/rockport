#include "game/world/roads/current_track.h"
#include "game/sim/object_index_storage.h"
#include "game/array/element_lifetime.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
int ReadHotPositionScript_7363c0(const char* path, void* positions, int count);;
using ReadHotPositionScript_7363c0Fn = int(const char* path, void* positions, int count);;
}  // namespace nfs::world

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str
namespace nfs::world {
}  // namespace nfs::world



// HandleSaveHotPosition, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace
// 0x00755450. Takes nothing, bare `ret` (ref name
// DebugWorld::HandleSaveHotPosition). With a slot requested at 0x009B0908,
// the debug camera flag 0x0092CD84 up and a camera at [0x0092CD7C] whose
// list (+0x04) hands out interface 0x004039C0, the hot position script
// named after the track (+0x40 of 0x009A3A20, format 0x008B5090, 0x50
// bytes on the frame) is read into five 0x20-byte records (0x00736590 for
// each, 0x00404DB0); the slot is capped at five, the count raised to it,
// and the record at slot minus one takes the camera position from slot
// 0x0C as z, -x, y (z moved as a word), the heading bATan(z, -x) of the
// interface's slot 0x98 vector in +0x10 and slot 0x90's value in +0x14.
// The script is written back, the request cleared and 0x00462520 run.
using HotFindFn = void* NFS_THISCALL(void* list, unsigned key);
using HotFormatFn = int(char* out, const char* format, ...);
using HotScriptFn = int(char* name, void* records, int count);
using HotVectorFn = const float* NFS_THISCALL(void* self);
using HotValueFn = long double NFS_THISCALL(void* self);
using HotAngleFn = int(unsigned x, unsigned y);

void HandleSaveHotPosition_755450() {
    if (Global<int>(NFS_AT(bss_009B0908)) == 0 || Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(1u))) == 0) {
        return;
    }
    void* const camera = *Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(1u)));
    if (camera == nullptr) {
        return;
    }
    void* const mover = ::nfs::Named<HotFindFn>(&::nfs::stl::SortedFindValue8)(At<void*>(camera, 0x4),
                                                     CodeAddress(0x004039c0u));
    if (mover == nullptr) {
        return;
    }
    char name[0x50];
    ::nfs::Named<HotFormatFn>(&::nfs::str::Format)(
        name, reinterpret_cast<const char*>(NFS_AT(rdata_008B5090)),
        ::nfs::world::CurrentTrackRecord()->Name());
    alignas(16) unsigned char records[5 * 0x20];
    ::nfs::array::ForEachStridedElement(records, 0x20, 5,
        &::nfs::array::LeaveElementUninitialized);
    int count = ::nfs::Named<::nfs::world::ReadHotPositionScript_7363c0Fn>(&::nfs::world::ReadHotPositionScript_7363c0)(name, records, 5);
    int slot = Global<int>(NFS_AT(bss_009B0908));
    if (slot > 5) {
        slot = 5;
        Global<int>(NFS_AT(bss_009B0908)) = 5;
    }
    if (slot > count) {
        count = slot;
    }
    unsigned char* const record = records + (slot - 1) * 0x20;
    const float* const facing = Slot<HotVectorFn>(mover, 0x98)(mover);
    volatile float across = -facing[0];
    unsigned z;
    __builtin_memcpy(&z, facing + 2, 4);
    const float negated = across;
    At<unsigned short>(record, 0x10) = static_cast<unsigned short>(
        ::nfs::CodeAt<HotAngleFn>(0x0045ded0u)(z,
                                        __builtin_bit_cast(unsigned, negated)));
    const float* const place = Slot<HotVectorFn>(camera, 0xc)(camera);
    __builtin_memcpy(record, place + 2, 4);
    At<float>(record, 0x4) = -place[0];
    At<float>(record, 0x8) = place[1];
    volatile float value = static_cast<float>(
        Slot<HotValueFn>(camera, 0x90)(camera));
    At<float>(record, 0x14) = value;
    ::nfs::CodeAt<HotScriptFn>(0x00736500u)(name, records, count);
    Global<int>(NFS_AT(bss_009B0908)) = 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00755450, nfs::world::HandleSaveHotPosition_755450);
NFS_DIAGNOSTIC_CODE(0x00755450, nfs::world::HandleSaveHotPosition_755450);
