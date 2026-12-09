#include "game/array/element_lifetime.h"
#include "game/memory/runtime_memory.h"
#include "game/attrib/database/database.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/scripts/fereflist.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/fengine.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/packages/fepackagereader.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashStringLower(const char* text);
}  // namespace nfs
namespace nfs::frontend {
void NFS_THISCALL FECustomizationRecord_WriteRideIntoRecord(void* self, void* source);
void NFS_THISCALL RideInfo_FillWithPreset(void* ride, unsigned name);
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::world {
void* FindPresetCar_748130(unsigned key);
}  // namespace nfs::world

namespace nfs::frontend {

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

// 0x005A41E0, 428 bytes. FEPlayerCarDB::AwardRivalCar: for the key
// 0x3A94520 bit 0x100000 is set in [[0x91CF90]+0x10]+0xAC. The preset is
// found (0x748130); the 200 records of 0x14 bytes at self are searched for
// the key, and when none matches CreateNewPresetCar (0x590A20) is called
// with the preset name (+0x28) -- its answer is dropped and the record read
// below stays null, as in the original (0x5A424F, 0x5A4268). A career car is
// made from the record's key (0x599D20), gets bit 0x40 at +0xC, and its
// customization record is self+0xFA0 + index*0x198 for index +0x10 <= 0x4B,
// else null. A 0x310-byte RideInfo is filled from the preset name's hash
// and written into it (0x56F2F0, called even when null). The preset's
// attribute collection (class 0x27E73952, lowercase key) is bound; with a
// collection and a customization record the car's pvehicle (key at +0x8) is
// bound, and when 0x67C080 answers true, 0x672E00 fills +0x118 of the
// customization record. Both handles released. Answers the career car. The
// EH frame is dropped. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL AwardRivalCar_5a41e0(void* self, unsigned key) {
    using FindPresetFn = void*(unsigned);
    using HashFn = unsigned(const char*);
    using FillFn = void NFS_THISCALL(void*, unsigned);
    using WriteFn = void NFS_THISCALL(void*, void*);
    using PackageFn = void(void*, void*);
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    if (key == 0x03a94520u) {
        void* const profile = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
        At<unsigned>(profile, 0xac) |= 0x100000u;
    }
    unsigned char* const preset =
        static_cast<unsigned char*>(::nfs::Named<FindPresetFn>(&::nfs::world::FindPresetCar_748130)(key));
    const char* const name = reinterpret_cast<const char*>(preset + 0x28);
    void* record = nullptr;
    for (int index = 0; index < 0xc8; ++index) {
        if (At<unsigned>(bytes, index * 0x14) == key) {
            record = bytes + index * 0x14;
            break;
        }
    }
    if (record == nullptr) {
        FEPlayerCarDB::CreatePresetCar(static_cast<FEPlayerCarDB*>(self), name);
    }
    void* const career = FEPlayerCarDB::CreateCareerCar(
        static_cast<FEPlayerCarDB*>(self), At<unsigned>(::nfs::Opaque(record), 0x0));
    At<unsigned>(career, 0xc) |= 0x40u;
    const unsigned char slot = At<unsigned char>(career, 0x10);
    unsigned char* custom = nullptr;
    if (slot <= 0x4b) {
        custom = bytes + slot * 0x198u + 0xfa0u;
    }
    attrib::CollectionHandle collection;
    alignas(4) unsigned char vehicle[0x14];
    alignas(4) unsigned char ride[0x310];
    ::nfs::frontend::RideInfo::Initialize(
        reinterpret_cast<::nfs::frontend::RideInfo*>(ride), 0xffffffffu, 0, 0, 0);
    ::nfs::Named<FillFn>(&::nfs::frontend::RideInfo_FillWithPreset)(ride, ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name));
    ::nfs::Named<WriteFn>(&::nfs::frontend::FECustomizationRecord_WriteRideIntoRecord)(custom, ride);
    const unsigned lower = ::nfs::Named<HashFn>(&::nfs::HashStringLower)(name);
    collection.Initialize(attrib::Database::FindCollection(0x27e73952u, lower), 0, nullptr);
    if (collection.collection != nullptr && custom != nullptr) {
        ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(vehicle), At<unsigned>(career, 0x8));
        if (attrib::JunkmanSlotOperations::TransferCapped(
                reinterpret_cast<attrib::CollectionHandle*>(vehicle),
                &collection)) {
            ::nfs::CodeAt<PackageFn>(0x00672e00u)(vehicle, custom + 0x118);
        }
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(vehicle));
    }
    collection.Release();
    return career;
}


// 0x005B1E80, 243 bytes. Resizes the 12-byte record array (count +0x84,
// block +0x88) to `count`: zero frees the block (0x652B10) and clears the
// pointer, leaving the count. Otherwise a new block of count*12 bytes
// (0x652AD0) has each record initialised (0x404DB0 over 0x5AD890), the
// first min(count, old count) records are copied over (`rep movsd` plus
// bytes), the old block is freed and the new count and block stored. The
// original's EH frame only guards the vector construction. Thiscall, one
// stack word, `ret 0x4`.
void NFS_THISCALL Resize_5b1e80(void* self, unsigned count) {
    using AllocFn = void*(unsigned);
    using FreeFn = void(void*);
    using StrideCallbackFn = void NFS_THISCALL(void*);
    if (count == 0) {
        if (At<void*>(self, 0x88) != nullptr) {
            ::nfs::memory::runtime::Release(At<void*>(self, 0x88));
        }
        At<void*>(self, 0x88) = nullptr;
        return;
    }
    void* block = ::nfs::memory::runtime::Allocate(count * 12u);
    if (block != nullptr) {
        ::nfs::array::ForEachStridedElement(
            block, 0xc, static_cast<int>(count),
            CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005ad890u));
    } else {
        block = nullptr;
    }
    unsigned kept = count;
    if (kept > At<unsigned>(self, 0x84)) {
        kept = At<unsigned>(self, 0x84);
    }
    if (kept != 0) {
        ::nfs::CopyBlock(block, At<void*>(self, 0x88), kept * 12u);
    }
    if (At<void*>(self, 0x88) != nullptr) {
        ::nfs::memory::runtime::Release(At<void*>(self, 0x88));
    }
    At<unsigned>(self, 0x84) = count;
    At<void*>(self, 0x88) = block;
}

// 0x005B9810, 174 bytes. Rebuilds a package's object table (+0x90
// block, +0x94 count): a counting visitor (vtable 0x008A2CF0, count)
// walks all objects (FEPackage::ForAllObjects 0x5B1560); the old block is
// freed (0x652B10) and cleared, a nonzero count gets a new block of count
// words (0x652AD0); the count is stored and a filling visitor (vtable
// 0x008A2CF8, the table, index 0) walks the objects again. The original's
// EH frame guards nothing that can throw. Thiscall, no stack words, bare
// `ret`.
void NFS_THISCALL BuildObjectTable_5b9810(void* self) {
    using AllocFn = void*(unsigned);
    using FreeFn = void(void*);
    using WalkFn = void NFS_THISCALL(void*, unsigned*);
    unsigned counter[2];
    counter[0] = NFS_AT(rdata_008A2CA4, 0x4c);
    counter[1] = 0;
    ::nfs::CodeAt<WalkFn>(0x005b1560u)(self, counter);
    const unsigned count = counter[1];
    void** const table = &At<void*>(self, 0x90);
    ::nfs::memory::runtime::Release(table[0]);
    table[0] = nullptr;
    if (count != 0) {
        table[0] = ::nfs::memory::runtime::Allocate(count * 4u);
    }
    table[1] = reinterpret_cast<void*>(count);
    unsigned filler[3];
    filler[0] = NFS_AT(rdata_008A2CA4, 0x54);
    filler[1] = reinterpret_cast<unsigned>(table);
    filler[2] = 0;
    ::nfs::CodeAt<WalkFn>(0x005b1560u)(self, filler);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a41e0, nfs::frontend::AwardRivalCar_5a41e0);
NFS_DIAGNOSTIC_CODE(0x005a41e0, nfs::frontend::AwardRivalCar_5a41e0);
NFS_BIND_CODE(0x005b1e80, nfs::frontend::Resize_5b1e80);
NFS_DIAGNOSTIC_CODE(0x005b1e80, nfs::frontend::Resize_5b1e80);
NFS_BIND_CODE(0x005b9810, nfs::frontend::BuildObjectTable_5b9810);
NFS_DIAGNOSTIC_CODE(0x005b9810, nfs::frontend::BuildObjectTable_5b9810);
