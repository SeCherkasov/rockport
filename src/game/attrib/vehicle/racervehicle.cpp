#include "game/car/original_data/car_resource_slots.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/race/session/runtime_launch_options.h"
#include "game/race/status/race_publication.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "game/string/string.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/garage/fecustomizationrecord.h"
#include "game/car/render/car_render_record_catalog.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/attrib/keys/attrib_stringkey.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::frontend {
void NFS_THISCALL FECustomizationRecord_WriteRideIntoRecord(void* self, void* source);
void NFS_THISCALL RideInfo_SetRandomParts(void* self);
void* NFS_THISCALL Reset_581c20(void* self);
}  // namespace nfs::frontend
namespace nfs::message {
unsigned* VehicleParams_TypeName(unsigned* out);
}  // namespace nfs::message
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
unsigned HashUpper(const char* text);
}  // namespace nfs::str
namespace nfs::world {
void* FindPresetCar_748130(unsigned key);
}  // namespace nfs::world



// Creating a racer's vehicle out of its attributes (called from
// InitRacers, 0x0061DBE0): the vehicle key picked from the preset car,
// the attribute string or the caller's default, a customisation record
// filled with a random ride when it has none, and the PVehicle factory
// asked through the parameter block described in paramblocks.cpp.

namespace nfs::attrib {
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

// 0x00454810 Attrib::Instance::GetAttributePointer: thiscall, two words.
// 0x006269B0 Attrib::DefaultDataArea: cdecl, one word.
using Default5e8e60Fn = void*(unsigned size);
// 0x00581C20: thiscall, no stack words (the record's constructor).
using Record5e8e60Fn = void* NFS_THISCALL(void* record);
// 0x00460C50 bStrLen, 0x00460BC0 bStringHashUpper, 0x005CC240
// stringhash32: cdecl, one word.
using Hash5e8e60Fn = unsigned(const char* text);
// 0x00748130 FindFEPresetCar: cdecl, one word.
using Preset5e8e60Fn = void*(unsigned hash);
// 0x0056F340 BecomePreset, 0x0056F2F0 WriteRideIntoRecord: thiscall, one
// word.
using Become5e8e60Fn = void NFS_THISCALL(void* record, void* source);
// 0x004E4EA0 Attrib::Gen::pvehicle::pvehicle: thiscall, three words.
// 0x00739A70 RideInfo::Init: thiscall, four words.
// 0x007398D0: thiscall on 0x009B26A8, one word; answers the model.
// 0x0075B220 RideInfo::SetRandomParts, 0x0045A430
// Attrib::Instance::~Instance: thiscall, no stack words.
using Plain5e8e60Fn = void NFS_THISCALL(void* self);
// 0x004040F0 VehicleParams::TypeName: cdecl, one word.
using TypeName5e8e60Fn = unsigned*(unsigned* storage);
// 0x0041CB10: cdecl, four words -- the key and the three header words of
// the parameter block, copied by value.
using Create5e8e60Fn = void*(unsigned key, unsigned name, unsigned kind,
                             void* params);
// 0x005D59F0 UTL::COM::Object::_IList::Find: thiscall, one word.
using Find5e8e60Fn = void* NFS_THISCALL(void* list, unsigned id);

// 0x005E8E60, 710 bytes. Creates the vehicle of the racer: with no
// attribute instance at +0x04 the answer is null. Otherwise the vehicle
// key comes from the preset car named by attribute 0x416A8409 (or by the
// string at 0x008F86B0 when 0x00926064 is set and the string is not
// empty), then from the key of the string attribute 0xF833C06F, then from
// the argument. The pvehicle collection of that key is bound; a record
// without a ride (+0x190 of the record) gets a random one. The factory
// 0x0041CB10 is asked for "PVehicle" with the parameter block; an object
// that answers interface 0x004040E0 has its +0x08 stored at +0x00 and is
// the answer. The attribute 0xFD3CF790 is looked up and not used, as in
// the original. Thiscall, one word, `ret 0x4`.
//
// Frame (from 0x005E8E7B, the base after the three saves): +0x10 and +0x1C
// two vectors (1,1,1) and (0,0,1), +0x28 the twelve-word parameter block
// (+0x0C of it never written), +0x58 the pvehicle handle, +0x6C the
// string key, +0x7C the 0x198-byte record, +0x214 the 0x310-byte ride.
void* NFS_THISCALL CreateVehicle_5e8e60(void* self, unsigned fallback) {
    void* const attributes = At<void*>(self, 0x4);
    if (attributes == nullptr) {
        return nullptr;
    }
    void* const instance = static_cast<unsigned char*>(attributes) + 0x4;

    const auto lookup = [instance](unsigned key) {
        void* value = static_cast<const CollectionHandle*>(instance)->ValuePointer(key, 0u);
        if (value == nullptr) {
            value = ::nfs::Named<Default5e8e60Fn>(&::nfs::attrib::DefaultValuePtr)(4u);
        }
        return value;
    };

    const char* const name = *static_cast<const char**>(lookup(0xf833c06fu));
    lookup(0xfd3cf790u);
    const char* preset = *static_cast<const char**>(lookup(0x416a8409u));

    alignas(4) unsigned char record[0x198];
    ::nfs::Named<Record5e8e60Fn>(&::nfs::frontend::Reset_581c20)(record);

    // 0x005E8EEF.
    if (Global<int>(NFS_AT(bss_00926064)) != 0 &&
        static_cast<int>(::nfs::str::Length(
            ::nfs::race::RuntimeLaunchOptions::Current().aiPresetName)) > 0) {
        preset = ::nfs::race::RuntimeLaunchOptions::Current().aiPresetName;
    }

    // 0x005E8F10..0x005E8F5E: the key.
    unsigned key = 0;
    bool found = false;
    if (preset != nullptr) {
        const unsigned hash =
            ::nfs::Named<Hash5e8e60Fn>(&::nfs::str::HashUpper)(preset);
        void* const car = ::nfs::Named<Preset5e8e60Fn>(&::nfs::world::FindPresetCar_748130)(hash);
        if (car != nullptr) {
            ::nfs::frontend::FECustomizationRecord::ResolveIdTable(
                reinterpret_cast<::nfs::frontend::FECustomizationRecord*>(record), car);
            key = At<unsigned>(car, 0x50);
            found = key != 0;
        }
    }
    if (!found && name != nullptr && name[0] != 0) {
        StringKey stringKey;
        key = stringKey.Initialize(name)->hash;
        found = key != 0;
    }
    if (!found) {
        key = fallback;
    }

    alignas(4) unsigned char handle[0x14];
    CollectionHandle::BindPhysicsVehicle(reinterpret_cast<CollectionHandle*>(handle), key);
    void* answer = nullptr;
    if (At<void*>(handle, 0x4) != nullptr) {
        // 0x005E8F83: a record without a ride gets a random one.
        if (At<unsigned>(record, 0x190) == 0) {
            alignas(4) unsigned char ride[0x310];
            frontend::RideInfo::Initialize(
                reinterpret_cast<frontend::RideInfo*>(ride), ~0u, 0, 0, 0);
            const char* model_name = At<const char*>(At<void*>(handle, 0x8),
                                                     0x1c);
            if (model_name == nullptr) {
                model_name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
            }
            const unsigned hash =
                ::nfs::Named<Hash5e8e60Fn>(&::nfs::str::HashUpper)(model_name);
            const int model = ::nfs::car::CarRenderRecordCatalog::FindIndex(
                reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)), hash);
            frontend::RideInfo::Initialize(
                reinterpret_cast<frontend::RideInfo*>(ride),
                static_cast<unsigned>(model), 2, 0, 0);
            ::nfs::Named<Plain5e8e60Fn>(&::nfs::frontend::RideInfo_SetRandomParts)(ride);
            ::nfs::Named<Become5e8e60Fn>(&::nfs::frontend::FECustomizationRecord_WriteRideIntoRecord)(record, ride);
        }

        // 0x005E8FF9: the parameter block.
        const unsigned session = Global<unsigned>(::nfs::race::PublishedRaceStatus::Address());
        unsigned scale[3];
        unsigned direction[3];
        unsigned params[12];
        scale[0] = 0x3f800000u;
        scale[1] = 0x3f800000u;
        scale[2] = 0x3f800000u;
        direction[0] = 0;
        direction[1] = 0;
        direction[2] = 0x3f800000u;
        ::nfs::Named<TypeName5e8e60Fn>(&::nfs::message::VehicleParams_TypeName)(&params[0]);
        params[1] = 0xa6b47facu;
        params[2] = reinterpret_cast<unsigned>(&params[0]);
        params[4] = 3;
        params[5] = key;
        params[6] = reinterpret_cast<unsigned>(&direction[0]);
        params[7] = math::ZeroVectorAddressWord();
        params[8] = reinterpret_cast<unsigned>(&record[0]);
        params[9] = session;
        params[10] = reinterpret_cast<unsigned>(&scale[0]);
        params[11] = 9;
        const unsigned name_word = params[0];
        const unsigned kind_word = params[1];
        void* const block = reinterpret_cast<void*>(params[2]);
        const unsigned kind_key = ::nfs::Named<Hash5e8e60Fn>(&::nfs::HashString)(
            reinterpret_cast<const char*>(NFS_AT(pVehicleFactoryName)));
        void* const made = ::nfs::CodeAt<Create5e8e60Fn>(0x0041cb10u)(
            kind_key, name_word, kind_word, block);
        if (made != nullptr) {
            void* const found_it = ::nfs::Named<Find5e8e60Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(made, 0x4), CodeAddress(0x004040e0u));
            if (found_it != nullptr) {
                At<unsigned>(self, 0x0) = At<unsigned>(made, 0x8);
                answer = found_it;
            }
        }
    }
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(handle));
    return answer;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005e8e60, nfs::attrib::CreateVehicle_5e8e60);
NFS_DIAGNOSTIC_CODE(0x005e8e60, nfs::attrib::CreateVehicle_5e8e60);
