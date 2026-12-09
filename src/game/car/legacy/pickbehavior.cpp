#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/input/player/input_player_name.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "game/ai/vehicles/engine_behavior_roster.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



// PickBehavior, zPhysics.obj.

// Bodies the earlier rounds left for their C++ EH frame. Every frame here
// has nTryBlocks == 0 in its FuncInfo: it only runs destructors when an
// exception flies, which never happens with this module, so the fs:0
// registration and the state stores are dropped.

namespace nfs::car {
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

// 0x0067F0D0, 995 bytes. Called by 0x00685240: picks the behaviour
// implementation for the mechanic `key` ({two-word id, hash at +0x8}) of
// this vehicle and writes its UCrc32 through `out`, which is also the
// answer on every path. The two-word id is compared against the ids kept
// at 0x0092C560, 0x0092C650, 0x00926188, 0x0092C5D8, 0x009261B0,
// 0x0092C610, 0x0092C598 and 0x0092C5E8, some directly and some through
// 0x00467740 (thiscall on the key, first two words equal).
//
// Order, as the original tests it: the 0x0092C560 id with [0x008F86F8]
// clear answers [0x0091DDBC]; else the override map at +0x168 (0x0067D3C0,
// the node's +0x10 when found); with +0x15C set and +0x118 not
// [0x0092C4F4], SuspensionSpline / EngineSpline; the 0x00926188 id answers
// [0x0091DDBC], InputNIS for the 0x009261B0 class; then RBRemote (+0x140
// == 6), InputPlayerDrag / InputPlayer (+0x140 == 0, +0x144 == 1 or not),
// DamageDragster, EngineDragster and SuspensionSimple (+0x118 ==
// [0x0092C52C], +0x140 in 3..4 or 6), the engine table at 0x008F8890
// (12-byte rows {kind, class, answer} up to the row whose answer is
// [0x0091DDBC]; the first row's answer is the default), EffectsPlayer
// (+0x140 zero or slot +0x24 of +0x2C agrees), and last the attribute
// `key+8` of the instance at +0xD0 (its value's +0x8, or [0x0091DDBC]).
// The empty instance built round that lookup (0x00452380 with 0, 0, 0) is
// released at the end like the cursor. The EH frame only unwinds.
// Thiscall, `ret 0x8`.
using Pick67f0d0FindFn = void* NFS_THISCALL(void* tree, void** result,
                                            const unsigned* key);
using Pick67f0d0HashFn = unsigned(const char* text);
using Pick67f0d0SameFn = unsigned char NFS_THISCALL(const void* self,
                                                    const void* other);
using Pick67f0d0CrcFn = unsigned* NFS_THISCALL(unsigned* self,
                                               const char* text);
using Pick67f0d0AskFn = unsigned char NFS_THISCALL(void* self);

namespace {

bool IsId_67f0d0(unsigned first, unsigned second, unsigned id) {
    return first == Global<unsigned>(id) &&
           second == Global<unsigned>(id + 4);
}

bool Same_67f0d0(const unsigned* key, unsigned id) {
    return ::nfs::CodeAt<Pick67f0d0SameFn>(0x00467740u)(
               key, reinterpret_cast<const void*>(id)) != 0;
}

unsigned* Named_67f0d0(unsigned* out, unsigned text) {
    ::nfs::CodeAt<Pick67f0d0CrcFn>(0x004023c0u)(
        out, reinterpret_cast<const char*>(text));
    return out;
}

unsigned* Hashed_67f0d0(unsigned* out, unsigned text) {
    *out = ::nfs::Named<Pick67f0d0HashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(text));
    return out;
}

}  // namespace

unsigned* NFS_THISCALL PickBehavior_67f0d0(void* self, unsigned* out,
                                           const unsigned* key) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    const unsigned first = key[0];
    const unsigned second = key[1];
    if (IsId_67f0d0(first, second, NFS_AT(bss_0092C560)) &&
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        *out = NFS_OBJ(sharedNullGameKey);
        return out;
    }
    unsigned hash = key[2];
    void* found = nullptr;
    CodeAt<Pick67f0d0FindFn>(0x0067d3c0u)(at + 0x168, &found, &hash);
    if (found != At<void*>(at, 0x16c)) {
        *out = At<unsigned>(found, 0x10);
        return out;
    }
    if (At<unsigned char>(at, 0x15c) != 0) {
        if (At<unsigned>(at, 0x118) != ::nfs::car::HelicopterVehicleKind()) {
            if (IsId_67f0d0(first, second, NFS_AT(bss_0092C650))) {
                return Hashed_67f0d0(out, NFS_AT(rdata_008AA2C0));
            }
            if (Same_67f0d0(key, NFS_AT(bss_0092C598))) {
                return Named_67f0d0(out, NFS_AT(rdata_008AA2B0));
            }
        }
        if (IsId_67f0d0(first, second, NFS_AT(bss_00926188))) {
            *out = NFS_OBJ(sharedNullGameKey);
            return out;
        }
        if (Same_67f0d0(key, NFS_AT(bss_009261B0))) {
            return Named_67f0d0(out, NFS_AT(rdata_008AA2A4));
        }
    }
    if (IsId_67f0d0(first, second, NFS_AT(bss_0092C5D8)) &&
        At<int>(at, 0x140) == 6) {
        return Hashed_67f0d0(out, NFS_AT(rdata_008AA298));
    }
    if (IsId_67f0d0(first, second, NFS_AT(bss_009261B0)) &&
        At<int>(at, 0x140) == 0) {
        return Named_67f0d0(out, At<int>(at, 0x144) == 1 ? NFS_AT(rdata_008AA288)
                                                        : ::nfs::input::kInputPlayerTypeName.Address());
    }
    if (IsId_67f0d0(first, second, NFS_AT(bss_0092C610)) &&
        At<int>(at, 0x144) == 1) {
        return Named_67f0d0(out, NFS_AT(rdata_008AA26C));
    }
    const unsigned racer = NFS_OBJ(carVehicleKindHash);
    if (IsId_67f0d0(first, second, NFS_AT(bss_0092C598)) &&
        At<unsigned>(at, 0x118) == racer && At<int>(at, 0x144) == 1) {
        return Named_67f0d0(out, NFS_AT(rdata_008AA25C));
    }
    if (IsId_67f0d0(first, second, NFS_AT(bss_0092C650)) &&
        At<unsigned>(at, 0x118) == racer) {
        const int kind = At<int>(at, 0x140);
        if (kind >= 3 && (kind <= 4 || kind == 6)) {
            return Named_67f0d0(out, NFS_AT(suspensionSimpleFactoryName));
        }
    }
    if (IsId_67f0d0(first, second, NFS_AT(bss_0092C5E8))) {
        const volatile auto& rows = ::nfs::ai::EngineBehaviorRoster();
        unsigned answer = rows[0].behavior;
        const unsigned end = NFS_OBJ(sharedNullGameKey);
        if (answer != end) {
            const unsigned wanted = At<unsigned>(at, 0x140);
            constexpr auto count = sizeof(rows) / sizeof(rows[0]);
            for (unsigned index = 0; index != count; ++index) {
                const auto& row = rows[index];
                if (wanted == row.driverKind) {
                    const unsigned kind = row.vehicleKind;
                    if (At<unsigned>(at, 0x118) == kind || kind == end) {
                        answer = row.behavior;
                        break;
                    }
                }
                if (index + 1 == count || rows[index + 1].behavior == end) {
                    break;
                }
            }
        }
        *out = answer;
        return out;
    }
    if (Same_67f0d0(key, NFS_AT(bss_0092C5C8))) {
        if (At<int>(at, 0x140) == 0 ||
            Slot<Pick67f0d0AskFn>(at + 0x2c, 0x24)(at + 0x2c) != 0) {
            return Named_67f0d0(out, NFS_AT(rdata_008AA24C));
        }
    }
    unsigned instance[5];
    static_assert(sizeof(instance) == 0x14);
    ::nfs::attrib::HandleInit(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance), nullptr, 0, nullptr);
    unsigned cursor[4];
    static_assert(sizeof(cursor) == 0x10);
    ::nfs::attrib::HandleFindCursor(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(at + 0xd0),
        reinterpret_cast<::nfs::attrib::EntryCursor*>(cursor), key[2]);
    unsigned char* value = reinterpret_cast<unsigned char*>(cursor[3]);
    if (value == nullptr) {
        value = static_cast<unsigned char*>(::nfs::attrib::CursorGetValuePtr(
            reinterpret_cast<::nfs::attrib::EntryCursor*>(cursor), 0));
    }
    if (value != nullptr) {
        *out = At<unsigned>(value, 0x8);
    } else {
        *out = NFS_OBJ(sharedNullGameKey);
    }
    ::nfs::attrib::CursorRelease(reinterpret_cast<::nfs::attrib::EntryCursor*>(cursor));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
    return out;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067f0d0, nfs::car::PickBehavior_67f0d0);
NFS_DIAGNOSTIC_CODE(0x0067f0d0, nfs::car::PickBehavior_67f0d0);
