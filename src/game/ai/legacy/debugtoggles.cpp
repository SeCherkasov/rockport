#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/race/session/runtime_launch_options.h"
#include "game/sim/bound_interface_registry.h"
#include "game/sim/interface_index_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// Refresh, zAI.obj.

// zAI.obj: the debug toggles that follow the player car.

namespace nfs::ai {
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

using Find42a810Fn = void* NFS_THISCALL(void* list, unsigned key);
using Get42a810Fn = void* NFS_THISCALL(void* self);
using Out42a810Fn = void NFS_THISCALL(void* self, void* out);
using Pair42a810Fn = void NFS_THISCALL(void* self, unsigned value,
                                       unsigned hash);
using One42a810Fn = void NFS_THISCALL(void* self, unsigned value);
using Hash42a810Fn = unsigned(const char* text);
using Search42a810Fn = void*(void* begin, void* end, unsigned key);
using ScaleAdd42a810Fn = float* (float* out, const float* base,
                              const float* step, float scale);
using Key42a810Fn = unsigned(const char* text);
using Params42a810Fn = void* NFS_THISCALL(void* self, void* owner, int kind,
                                          unsigned key, void* first,
                                          void* second, int count, int a,
                                          int b);
using Spawn42a810Fn = void*(unsigned hash, unsigned first, unsigned second,
                            unsigned third);

// The player's vehicle: first of 0x0092D87C while 0x0092D884 is set,
// else null, which the original then calls through regardless.
void* Player42a810() {
    void* player = nullptr;
    if (Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != nullptr) {
        player = At<void*>(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)), 0);
    }
    return ::nfs::Opaque(player);
}

unsigned Hash42a810(unsigned text) {
    return ::nfs::Named<Hash42a810Fn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(text));
}

}  // namespace

// 0x0042A810, 613 bytes. When the byte at 0x0090D610 differs from its copy
// at 0x0090D611: the bytes 0x009203AC and 0x0091103A take its value and the
// player's 0x004040E0 interface, when there is one, gets the three values
// 0x009261B8, 0x0092C5F0 and 0x0092C658 through slot 0x10 (with the hashes
// of 0x008916C4, 0x008916B0 and 0x0089169C) when it is set, or through slot
// 0x14 (0x0092C5F0 first) when it is clear; the copy follows and the
// tweaker refreshes (0x00462520). When the byte at 0x0090D608 is set: the
// entry keyed by 0x0090D60C in the node table 0x0092FEB4 (count 0x0092FEBC)
// is told slot 8, the key clears, and a new one is spawned six units along
// the player's heading (slot 0x34 of the slot 0x54 answer) from its point
// (slot 0x20) through the 0x00404030 interface of 0x0092C674: parameters
// built by 0x004105E0 from the name at 0x008F86A8 go to 0x0041CB10. The key
// becomes +8 of what was spawned, or of the entry told when nothing was;
// the byte clears and the tweaker refreshes. Cdecl, no words, bare `ret`.
void Refresh_42a810() {
    if (NFS_OBJ(data_0090D610) !=
        Global<unsigned char>(NFS_AT(data_0090D611))) {
        void* const player = Player42a810();
        void* const holder = Slot<Get42a810Fn>(player, 0x4)(player);
        void* toggles = nullptr;
        if (holder != nullptr) {
            toggles = ::nfs::Named<Find42a810Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(holder, 0x4), CodeAddress(0x004040e0u));
        }
        if (NFS_OBJ(data_0090D610) != 0) {
            Global<unsigned char>(NFS_AT(bss_009203AC)) = 1;
            Global<unsigned char>(NFS_AT(bss_0091103A)) = 1;
            if (toggles != nullptr) {
                unsigned hash = Hash42a810(NFS_AT(rdata_008916C4));
                Slot<Pair42a810Fn>(toggles, 0x10)(
                    toggles, NFS_OBJ(bss_009261B8), hash);
                hash = Hash42a810(NFS_AT(rdata_008916B0));
                Slot<Pair42a810Fn>(toggles, 0x10)(
                    toggles, NFS_OBJ(bss_0092C5F0), hash);
                hash = Hash42a810(NFS_AT(suspensionSimpleFactoryName));
                Slot<Pair42a810Fn>(toggles, 0x10)(
                    toggles, NFS_OBJ(bss_0092C658), hash);
            }
        } else {
            Global<unsigned char>(NFS_AT(bss_009203AC)) = 0;
            Global<unsigned char>(NFS_AT(bss_0091103A)) = 0;
            if (toggles != nullptr) {
                Slot<One42a810Fn>(toggles, 0x14)(
                    toggles, NFS_OBJ(bss_0092C5F0));
                Slot<One42a810Fn>(toggles, 0x14)(
                    toggles, NFS_OBJ(bss_009261B8));
                Slot<One42a810Fn>(toggles, 0x14)(
                    toggles, NFS_OBJ(bss_0092C658));
            }
        }
        Global<unsigned char>(NFS_AT(data_0090D611)) =
            NFS_OBJ(data_0090D610);
    }

    if (Global<unsigned char>(NFS_AT(data_0090D608)) == 0) {
        return;
    }
    void* told = nullptr;
    const unsigned current = NFS_OBJ(data_0090D60C);
    if (current != 0) {
        unsigned char* const begin =
            reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const node = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            begin, begin + ::nfs::sim::BoundInterfaceRegistry().count * 8, current);
        if (node != nullptr) {
            told = At<void*>(node, 0x4);
            if (told != nullptr) {
                Slot<Get42a810Fn>(told, 0x8)(told);
            }
        }
    }
    const char* const name = ::nfs::race::RuntimeLaunchOptions::Current().playerCarName;
    NFS_OBJ(data_0090D60C) = 0;

    void* const player = Player42a810();
    void* const holder = Slot<Get42a810Fn>(player, 0x4)(player);
    void* const car = Slot<Get42a810Fn>(holder, 0x54)(holder);
    float heading[3];
    Slot<Out42a810Fn>(car, 0x34)(car, heading);
    const unsigned* const where =
        static_cast<const unsigned*>(Slot<Get42a810Fn>(car, 0x20)(car));
    float point[3];
    unsigned* const words = reinterpret_cast<unsigned*>(point);
    words[0] = where[0];
    words[1] = where[1];
    words[2] = where[2];
    ::nfs::CodeAt<ScaleAdd42a810Fn>(0x0045f640u)(point, point, heading,
                                                 6.0f);

    void* const spawner = NFS_OBJ(trafficManagerListener);
    if (spawner != nullptr) {
        void* const maker = ::nfs::Named<Find42a810Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(spawner, 0x4), CodeAddress(0x00404030u));
        if (maker != nullptr) {
            const unsigned key =
                ::nfs::Named<Key42a810Fn>(&::nfs::HashString)(name);
            unsigned params[12];
            const unsigned* const built = static_cast<const unsigned*>(
                ::nfs::CodeAt<Params42a810Fn>(0x004105e0u)(
                    params, maker, 3, key, heading, point, 2, 0, 0));
            const unsigned first = built[0];
            const unsigned second = built[1];
            const unsigned third = built[2];
            told = ::nfs::CodeAt<Spawn42a810Fn>(0x0041cb10u)(
                Hash42a810(NFS_AT(pVehicleFactoryName)), first, second, third);
        }
    }
    if (told != nullptr) {
        NFS_OBJ(data_0090D60C) = At<unsigned>(told, 0x8);
    }
    Global<unsigned char>(NFS_AT(data_0090D608)) = 0;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0042a810, nfs::ai::Refresh_42a810);
NFS_DIAGNOSTIC_CODE(0x0042a810, nfs::ai::Refresh_42a810);
