#include "game/car/original_data/car_resource_slots.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/garage/carpart_catalogue.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::world {
void* FindPresetCar_748130(unsigned key);
}  // namespace nfs::world



// Two bodies that put parts onto a ride: the fallback for one slot, and the
// whole set a named model asks for.
//
// Where the catalogue is: no proof. 0x00759470's one caller is 0x007595A0,
// which is ours already; 0x007598D0's
// one caller, 0x005A41E0, is not ours at all. Neither sits in a vtable slot.
// The record table at 0x009B09D8 they walk is the one src/game/car/render/render.cpp
// describes -- eighty-four records of 0xD0 bytes -- but a shared table is not
// one of the three witnesses, and a likely catalogue is worse than an honest
// unknown one.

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

// 0x00756E90, RideInfo::SetPart by the name in data/symbols.txt. thiscall,
// three stack arguments, `ret 0xC`.
using SetPartFn = void* NFS_THISCALL(RideInfo* ride, int slot, void* part,
                                    char flag);

// 0x00747EC0, cdecl with three stack arguments and a bare `ret`; ours, in
// src/game/frontend/legacy/findpartwithlevel.cpp. Answers the part the model has for a
// slot, or nothing.
using ModelPartFn = void*(int model, int slot, int which);

// 0x00748130, cdecl with one stack argument. Walks the list at 0x009B2BF4 and
// answers the record whose name at +0x28 hashes to the argument.
using FindByNameFn = void*(unsigned name);

// 0x005AF1C0, cdecl; ours, nfs::str::HashUpperUnsigned.
using HashFn = unsigned(const void* text);

// 0x00739A70, thiscall with four stack arguments, `ret 0x10`; ours, in
// src/game/frontend/legacy/countersbymode.cpp.

// 0x007594A0, RideInfo::ApplyDefaultParts.

// 0x00747C40, thiscall over the catalogue at 0x009B26A8, five stack
// arguments, `ret 0x14`.
using LookUpPartFn = void* NFS_THISCALL(void* catalogue, int model, int slot,
                                        unsigned key, void* cursor, int variant);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00759470 -- put on whatever the ride's own model offers for one slot.
//
// thiscall, two stack arguments, `ret 0x8`. One caller, 0x007595A0, which is
// ours and reaches it by address.
//
// The model is the ride's own +0x00. When 0x00747EC0 has nothing, nothing is
// put on at all -- the slot is left as it stands rather than cleared.
void NFS_THISCALL RideInfo_SetUpgradePart(void* ride, int slot, int which) {
    void* const part = ::nfs::Named<ModelPartFn>(
        &::nfs::frontend::CarPartCatalogue::FindWithLevel)(
            At<int>(ride, 0x00), slot, which);
    if (part != nullptr) {
        ::nfs::Named<SetPartFn>(&::nfs::frontend::RideInfo::SetPart)(
            static_cast<RideInfo*>(ride), slot, part, 1);
    }
}

// ---------------------------------------------------------------------------
// 0x007598D0 -- put on the whole set of parts a named model asks for.
//
// thiscall, one stack argument, `ret 0x4`. One caller, 0x005A41E0, which does
// not read what is left in `eax`.
//
// The argument is a name hash; 0x00748130 answers the record of that name and
// nothing at all happens when there is none. Then the ride's +0x07 is marked,
// the record's own name at +0x08 is hashed again, and that hash is looked for
// in the +0x50 word of each of the 0x54 records of the 0xD0 table at
// 0x009B09D8.
//
// The model is the +0x90 of the record that matched. When nothing matched the
// original does not leave: it goes to 0x0075991A with `ecx` zeroed by
// 0x00759918 and reads +0x90 of nought. That is written out here as it
// stands, through an address held as a number, because the alternative is to
// invent a path the original does not have. If the table is ever asked for a
// name it does not hold, the game reads 0x00000090 -- it is the original that
// says so, not this.
//
// The set is the 0x8B words from +0x60 of the found record, one to a slot:
// nought means the slot is cleared with a one for a flag, one means the slot
// is left alone, and anything else is a key for the catalogue at 0x009B26A8.
void NFS_THISCALL RideInfo_FillWithPreset(void* ride, unsigned name) {
    auto* const ride2 = static_cast<RideInfo*>(ride);
    void* const record = ::nfs::Named<FindByNameFn>(&::nfs::world::FindPresetCar_748130)(name);
    if (record == nullptr) {
        return;
    }

    ride2->field_7 = 1;
    const unsigned key = ::nfs::CodeAt<HashFn>(0x005af1c0u)(
        &At<unsigned char>(record, 0x08));

    const unsigned table = NFS_OBJ(bss_009B09D8);
    unsigned matched = 0;
    for (int entry = 0; entry < 0x54; ++entry) {
        const unsigned at = table + static_cast<unsigned>(entry) * 0xd0u;
        if (*reinterpret_cast<const unsigned*>(at + 0x50) == key) {
            matched = at;
            break;
        }
    }

    void* const model = *reinterpret_cast<void* const*>(matched + 0x90);
    if (model != At<void*>(ride, 0x00)) {
        ::nfs::frontend::RideInfo::Initialize(
            reinterpret_cast<::nfs::frontend::RideInfo*>(ride),
            reinterpret_cast<unsigned>(model), 0, 0, 0);
        ::nfs::frontend::RideInfo::ApplyDefaultParts(
            static_cast<::nfs::frontend::RideInfo*>(ride));
    }

    void* const catalogue = reinterpret_cast<void*>(NFS_AT(carPartTableCatalog));
    for (int slot = 0; slot < 0x8b; ++slot) {
        const unsigned wanted = (&At<unsigned>(record, 0x60))[slot];
        if (wanted == 0) {
            ::nfs::Named<SetPartFn>(&::nfs::frontend::RideInfo::SetPart)(
                static_cast<RideInfo*>(ride), slot, nullptr, 1);
        } else if (wanted != 1) {
            void* const part = ::nfs::Named<LookUpPartFn>(
                &::nfs::frontend::CarPartDatabase_NewGetCarPart)(
                    catalogue, reinterpret_cast<int>(model), slot, wanted,
                    nullptr, -1);
            ::nfs::Named<SetPartFn>(&::nfs::frontend::RideInfo::SetPart)(
                static_cast<RideInfo*>(ride), slot, part, 1);
        }
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00759470, nfs::frontend::RideInfo_SetUpgradePart);
NFS_DIAGNOSTIC_CODE(0x00759470, nfs::frontend::RideInfo_SetUpgradePart);
NFS_BIND_CODE(0x007598d0, nfs::frontend::RideInfo_FillWithPreset);
NFS_DIAGNOSTIC_CODE(0x007598d0, nfs::frontend::RideInfo_FillWithPreset);
