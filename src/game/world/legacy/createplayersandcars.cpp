#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/garage/state_storage.h"
#include "game/world/triggers/world_publication.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/registered_interface.h"
#include "game/frontend/online/onlineracer.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
Collection* FindCollection(unsigned class_key, unsigned collection_key);;
using FindCollectionFn = Collection*(unsigned class_key, unsigned collection_key);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::frontend {
bool NFS_THISCALL Test_56f210(void* self, void* key);
}  // namespace nfs::frontend
namespace nfs::message {
unsigned* VehicleParams_TypeName(unsigned* out);
}  // namespace nfs::message
namespace nfs::net {
bool NFS_STDCALL WCollisionMgr_GetWorldHeightAtPoint(const float* point, float* out_height, float* out_normal);
}  // namespace nfs::net
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// CreatePlayersAndCars, zSim.obj.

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

// 0x006F2850, 1308 bytes. CreatePlayersAndCars in the reference map; its
// one caller is 0x006F2D70. First pass over the four online racers
// (0x00735AD0 on 0x009B0FA0): each gets a pvehicle handle for its car key
// +0xFA4 (0x004E4EA0); a racer with +0xFA8 set has +0x10DC settled from
// the game options at [0x0091CF90] (+0x142 clear -> 0; +0x15F set and a
// max level >= 1 of kind 6 via 0x00672E80 -> 1) and its upgrades checked
// (0x0056F210). With +0x15F set, 0x00679580 fills a vector that raises
// the running per-axis maximum (`test ah,0x5; jp` at 0x006F296E,
// 0x006F2985, 0x006F299C: taken only when the old value is below).
//
// The start point is the argument's vector (the zero vector at 0x008A2FB4
// when [0x009B3918]+0x14 is clear), lifted to the world height plus 1
// when 0x007897C0 finds one. Second pass: for every racer a player comes
// from the factory list at [0x00988EC4] under the hash of
// OnlineLocalPlayer / OnlineRemotePlayer (a miss leaves null and the
// original reads through it), its interface 0x006200D0 is found; the car
// is placed 3 * [+0x1148] - 6 along x, an Attrib instance of class
// 0x4A97EC8F bound for it, and a 0x30-byte VehicleParams filled on the
// frame (fields as 0x006F2C23..0x006F2C7D write them) for the PVehicle
// factory at [0x0092C66C]. The car is handed to the player (slot +0xC),
// the 0x00402840 interface of the player gets the racer (slot +0x4), and
// a local player's interface is set up by slots +0x30, +0x18, +0x28. The
// byte 0x009B9E64 is cleared at the end. The EH frame only unwinds.
// Thiscall, `ret 0x4`.
struct Param6f2850 {
    unsigned words[4];
};
static_assert(sizeof(Param6f2850) == 0x10);

using Create6f2850RacerFn = unsigned char* NFS_THISCALL(void* self,
                                                        int index);
using Create6f2850TestFn = bool NFS_THISCALL(void* self, void* key);
using Create6f2850ResolveFn = bool(void* handle, float* out);
using Create6f2850HeightFn = bool NFS_STDCALL(const float* point,
                                              float* height,
                                              float* normal);
using Create6f2850HashFn = unsigned(const char* text);
using Create6f2850MakeFn = void*(Param6f2850 param);
using Create6f2850FindFn = void* NFS_THISCALL(void* self, unsigned key);
using Create6f2850CollectionFn = void*(unsigned class_key, unsigned key);
using Create6f2850DefaultFn = void*(unsigned size);
using Create6f2850TuneFn = bool(void* target, const float* wanted);
using Create6f2850TypeFn = unsigned*(unsigned* out);
using Create6f2850TakeFn = void NFS_THISCALL(void* self, void* item);
using Create6f2850SetFn = void NFS_THISCALL(void* self, int value);

namespace {

// Walks a UTL::COM factory list {key, maker, next} for `key`.
unsigned char* FindMaker_6f2850(unsigned head, unsigned key) {
    unsigned char* node = Global<unsigned char*>(head);
    while (node != nullptr) {
        if (At<unsigned>(node, 0x0) == key) {
            return node;
        }
        node = At<unsigned char*>(node, 0x8);
    }
    return nullptr;
}

}  // namespace

void NFS_THISCALL CreatePlayersAndCars_6f2850(void* self,
                                              const float* start) {
    void* const racers = reinterpret_cast<void*>(NFS_AT(onlineManagerStorage));
    float maxima[3] = {0.0f, 0.0f, 0.0f};
    for (int index = 0; index < 4; ++index) {
        unsigned char* const racer =
            CodeAt<Create6f2850RacerFn>(0x00735ad0u)(racers, index);
        if (racer == nullptr) {
            continue;
        }
        unsigned vehicle[5];
        static_assert(sizeof(vehicle) == 0x14);
        ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(vehicle),
            reinterpret_cast<::nfs::frontend::OnlineRacer*>(racer)->field_fa4);
        if (reinterpret_cast<::nfs::frontend::OnlineRacer*>(racer)->field_fa8 != 0) {
            unsigned char* const options =
                Global<unsigned char*>(NFS_AT(bss_0091CF90));
            if (At<unsigned char>(options, 0x142) == 0) {
                At<int>(racer, 0x10dc) = 0;
            } else if (At<unsigned char>(options, 0x15f) != 0 &&
                       ::nfs::attrib::JunkmanSlotOperations::ReadMaxLevel(vehicle, 6) >=
                           1) {
                At<int>(racer, 0x10dc) = 1;
            }
            ::nfs::Named<Create6f2850TestFn>(&::nfs::frontend::Test_56f210)(racer + 0xfac, vehicle);
        }
        if (At<unsigned char>(Global<unsigned char*>(NFS_AT(bss_0091CF90)), 0x15f) !=
            0) {
            float found[3] = {0.0f, 0.0f, 0.0f};
            if (::nfs::CodeAt<Create6f2850ResolveFn>(0x00679580u)(vehicle, found)) {
                if (maxima[2] < found[2]) {
                    maxima[2] = found[2];
                }
                if (maxima[0] < found[0]) {
                    maxima[0] = found[0];
                }
                if (maxima[1] < found[1]) {
                    maxima[1] = found[1];
                }
            }
        }
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(vehicle));
    }

    unsigned char* const at = static_cast<unsigned char*>(self);
    float heading[3];
    heading[0] = At<float>(at, 0x78);
    heading[1] = At<float>(at, 0x7c);
    heading[2] = At<float>(at, 0x80);
    float origin[3];
    origin[0] = start[0];
    origin[1] = start[1];
    origin[2] = start[2];
    if (At<int>(Global<unsigned char*>(NFS_AT(publishedWorldState)), 0x14) == 0) {
        origin[0] = ::nfs::math::vectorConstants.zeroVector[0];
        origin[1] = ::nfs::math::vectorConstants.zeroVector[1];
        origin[2] = ::nfs::math::vectorConstants.zeroVector[2];
    }
    float ground = 0.0f;
    if (::nfs::Named<Create6f2850HeightFn>(&::nfs::net::WCollisionMgr_GetWorldHeightAtPoint)(origin, &ground,
                                                  nullptr)) {
        origin[1] = static_cast<float>(static_cast<long double>(ground) +
                                       NFS_OBJ(sharedUnitAndBaseInterface, .unity));
    }

    for (int index = 0; index < 4; ++index) {
        unsigned char* const racer =
            CodeAt<Create6f2850RacerFn>(0x00735ad0u)(racers, index);
        if (racer == nullptr) {
            continue;
        }
        const bool local = racer == static_cast<unsigned char*>(NFS_OBJ(onlineManagerStorage, .field_04));
        const unsigned kind = ::nfs::Named<Create6f2850HashFn>(&::nfs::HashString)(
            reinterpret_cast<const char*>(local ? NFS_AT(rdata_008B0634)
                                                : NFS_AT(rdata_008B0620)));
        void* player = nullptr;
        if (unsigned char* const maker =
                FindMaker_6f2850(NFS_AT(bss_00988EC4), kind)) {
            Param6f2850 param = {{0u, 0u, 0u, 0u}};
            player = At<Create6f2850MakeFn*>(maker, 0x4)(param);
        }
        // A miss leaves null, and the original reads through it all the
        // same (0x006F2AC7); the barrier keeps GCC from folding that path.
        player = Opaque(player);
        void* const iplayer = ::nfs::Named<Create6f2850FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(player, 0x4), CodeAddress(0x006200d0u));
        if (iplayer == nullptr) {
            continue;
        }
        const long double along =
            static_cast<long double>(
                static_cast<signed char>(reinterpret_cast<::nfs::frontend::OnlineRacer*>(racer)->field_1148)) *
                NFS_OBJ(sharedFloat3) -
            NFS_OBJ(sharedFloat6);
        const unsigned car = reinterpret_cast<::nfs::frontend::OnlineRacer*>(racer)->field_fa4;
        float place[3];
        place[0] = static_cast<float>(along + origin[0]);
        const long double lift = along * NFS_OBJ(sharedFloatZero);
        place[1] = static_cast<float>(origin[1] + lift);
        place[2] = static_cast<float>(lift + origin[2]);
        unsigned handle[5];
        static_assert(sizeof(handle) == 0x14);
        ::nfs::attrib::HandleInit(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(handle),
            ::nfs::Named<::nfs::attrib::FindCollectionFn>(&::nfs::attrib::FindCollection)(0x4a97ec8fu, car),
            0, nullptr);
        if (handle[2] == 0) {
            handle[2] = reinterpret_cast<unsigned>(
                ::nfs::Named<Create6f2850DefaultFn>(&::nfs::attrib::DefaultValuePtr)(0x50));
        }
        void* const upgrades =
            reinterpret_cast<::nfs::frontend::OnlineRacer*>(racer)->field_fa8 != 0 ? racer + 0xfac : nullptr;
        unsigned char* const options = Global<unsigned char*>(NFS_AT(bss_0091CF90));
        unsigned flags = 2;
        if (At<unsigned char>(options, 0x142) == 0) {
            flags = 6;
        } else if (At<unsigned char>(options, 0x15f) != 0) {
            flags = 0x12;
        }
        const float* tuned = nullptr;
        if (At<unsigned char>(options, 0x15f) != 0 &&
            ::nfs::CodeAt<Create6f2850TuneFn>(0x0067c310u)(handle, maxima)) {
            tuned = maxima;
        }
        unsigned params[12];
        static_assert(sizeof(params) == 0x30);
        params[3] = 0;
        ::nfs::Named<Create6f2850TypeFn>(&::nfs::message::VehicleParams_TypeName)(params);
        params[1] = 0xa6b47facu;
        params[2] = reinterpret_cast<unsigned>(params);
        params[4] = local ? 0u : 6u;
        params[5] = car;
        params[6] = reinterpret_cast<unsigned>(heading);
        params[7] = reinterpret_cast<unsigned>(place);
        params[8] = reinterpret_cast<unsigned>(upgrades);
        params[9] = reinterpret_cast<unsigned>(at + 0x58);
        params[10] = reinterpret_cast<unsigned>(tuned);
        params[11] = flags;
        const unsigned type = params[0];
        void* vehicle = nullptr;
        if (unsigned char* const maker = FindMaker_6f2850(
                NFS_AT(bss_0092C66C), ::nfs::Named<Create6f2850HashFn>(&::nfs::HashString)(
                                 reinterpret_cast<const char*>(
                                     NFS_AT(pVehicleFactoryName))))) {
            Param6f2850 param = {
                {type, 0xa6b47facu, reinterpret_cast<unsigned>(params), 0u}};
            vehicle = At<Create6f2850MakeFn*>(maker, 0x4)(param);
        }
        vehicle = Opaque(vehicle);
        Slot<Create6f2850TakeFn>(vehicle, 0xc)(vehicle, iplayer);
        void* const listener = ::nfs::Named<Create6f2850FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(player, 0x4),
                sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::OnlinePlayer>());
        if (listener != nullptr) {
            Slot<Create6f2850TakeFn>(listener, 0x4)(listener, racer);
        }
        if (local) {
            const int level = static_cast<signed char>(
                At<unsigned char>(Global<unsigned char*>(NFS_AT(bss_0091CF90)), 0xc));
            Slot<Create6f2850SetFn>(iplayer, 0x30)(iplayer, level);
            Slot<Create6f2850SetFn>(iplayer, 0x18)(iplayer, 0);
            Slot<Create6f2850SetFn>(iplayer, 0x28)(iplayer, 1);
        }
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(handle));
    }
    Global<unsigned char>(NFS_AT(publishedGarageRideFlag)) = 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006f2850, nfs::world::CreatePlayersAndCars_6f2850);
NFS_DIAGNOSTIC_CODE(0x006f2850, nfs::world::CreatePlayersAndCars_6f2850);
