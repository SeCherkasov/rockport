#include "game/world/legacy/debug_world_activity.h"
#include "game/world/roads/current_track.h"
#include "game/sim/object_index_storage.h"
#include "game/array/element_lifetime.h"
#include "game/sim/world.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::str {
int Format(char* destination, const char* format, ...);;
using FormatFn = int(char* destination, const char* format, ...);;
}  // namespace nfs::str

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
int ReadHotPositionScript_7363c0(const char* path, void* positions, int count);
}  // namespace nfs::world



// DebugWorld, zWorld.obj.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00741ED0, 44 bytes. DebugWorld::Init: when 0x009B0900 is empty, a
// one-byte object from operator new (relay 0x00652AD0, cdecl) goes there,
// and on success byte 0x009B0904 is set. The pointer at 0x009B0900 is left
// in eax on every path. Cdecl, bare `ret`.

void* DebugWorldInit_741ed0() {
    void* const held = NFS_OBJ(bss_009B0900);
    if (held != nullptr) {
        return held;
    }
    void* const made = ::nfs::memory::runtime::Allocate(1);
    if (made != nullptr) {
        NFS_OBJ(debugWorldActivity, .active) = 1;
        NFS_OBJ(bss_009B0900) = made;
        return made;
    }
    NFS_OBJ(bss_009B0900) = nullptr;
    return nullptr;
}

}  // namespace nfs::world

// zWorld.obj: the debug world's jump to a saved hot position.

namespace nfs::world {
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

// 0x00755590, 291 bytes. DebugWorld::HandleJumpToHotPosition. Only with a
// requested position [0x009B090C] and a player [[0x0092CD7C]] (while
// [0x0092CD84] is set). The script path is printed by 0x008B5090 from the
// track [0x009A3A20] +0x40 into a 0x50-byte buffer; five 0x20-byte saved
// positions follow it, built by the vector constructor 0x00404DB0 with
// 0x00736590 and read by 0x007363C0. When the request (1-based) is within
// the count read, the player is placed (slot 0x68) at the entry's position
// seated as (-y, z, x) facing (-sin, 0, cos) of its angle +0x10 (0x0045DB30,
// 0x0045DBF0), the stream is set there (0x006F1170 with 1), and slot 0x94
// takes its +0x14. The request is then cleared and the tweaker refreshed
// (0x00462520). Cdecl, plain `ret`.
using Hot755590PrintFn = int(char* out, const char* format, ...);
using Hot755590ReadFn = int(const char* path, void* entries, int limit);
using Hot755590AngleFn = long double(unsigned angle);
using Hot755590PlaceFn = void NFS_THISCALL(void* self, const float* position,
                                           const float* direction);
using Hot755590WordFn = void NFS_THISCALL(void* self, unsigned value);

void HandleJumpToHotPosition_755590() {
    if (Global<int>(NFS_AT(bss_009B090C)) == 0 || Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(1u))) == 0) {
        return;
    }
    void* const player = *Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(1u)));
    if (player == nullptr) {
        return;
    }
    // The path (0x50 bytes), then the five saved positions.
    alignas(4) unsigned char frame[0xf0];
    char* const path = reinterpret_cast<char*>(frame);
    unsigned char* const entries = frame + 0x50;
    ::nfs::Named<::nfs::str::FormatFn>(&::nfs::str::Format)(
        path, reinterpret_cast<const char*>(NFS_AT(rdata_008B5090)),
        reinterpret_cast<unsigned char*>(::nfs::world::CurrentTrackRecord()->Name()));
    ::nfs::array::ForEachStridedElement(entries, 0x20, 5,
                                           &::nfs::array::LeaveElementUninitialized);
    const int count = ::nfs::Named<Hot755590ReadFn>(&::nfs::world::ReadHotPositionScript_7363c0)(path, entries, 5);
    const int request = Global<int>(NFS_AT(bss_009B090C));
    if (request <= count) {
        unsigned char* const entry = frame + 0x30 + request * 0x20;
        volatile float sine = ::nfs::CodeAt<Hot755590AngleFn>(0x0045db30u)(
            At<unsigned short>(entry, 0x10));
        const float cosine = ::nfs::CodeAt<Hot755590AngleFn>(0x0045dbf0u)(
            At<unsigned short>(entry, 0x10));
        float position[3];
        position[0] = -At<float>(entry, 0x4);
        ::nfs::CopyWords(&position[1], entry + 0x8, 1);
        ::nfs::CopyWords(&position[2], entry + 0x0, 1);
        float direction[3];
        direction[0] = -sine;
        direction[1] = 0.0f;
        direction[2] = cosine;
        Slot<Hot755590PlaceFn>(player, 0x68)(player, position, direction);
        sim::SimulationWorld::SetStreamingPosition(position, true);
        Slot<Hot755590WordFn>(player, 0x94)(player,
                                            At<unsigned>(entry, 0x14));
    }
    Global<int>(NFS_AT(bss_009B090C)) = 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00741ed0, nfs::world::DebugWorldInit_741ed0);
NFS_DIAGNOSTIC_CODE(0x00741ed0, nfs::world::DebugWorldInit_741ed0);
NFS_BIND_CODE(0x00755590, nfs::world::HandleJumpToHotPosition_755590);
NFS_DIAGNOSTIC_CODE(0x00755590, nfs::world::HandleJumpToHotPosition_755590);
