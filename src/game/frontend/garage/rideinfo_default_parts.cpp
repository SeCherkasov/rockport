#include "game/car/original_data/car_resource_slots.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/garage/carpart_catalogue.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
}
namespace nfs::frontend {
void NFS_THISCALL RideInfo_SetUpgradePart(void* ride, int slot, int which);
}



// One body: 0x007594A0, which fills a ride out with the parts its model says
// it should have.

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

// 0x00747C40. Looks a part up in the catalogue at 0x009B26A8: the model, the
// slot, a name hash (or a value pulled out of the model record), and two more
// the original always passes as zero and minus one. Answers the part or
// nothing.
using LookUpPartFn = void* NFS_THISCALL(void* catalogue, int model, int slot,
                                        unsigned key, void* cursor, int variant);

using DefaultPartFn = void*(int model, int slot, int level);

// 0x00747EC0. The plain form of the same question, without a key.
// 0x00759470. What runs instead when one of those three colour parts is not in
// the catalogue.
using FallbackFn = void NFS_THISCALL(void* ride, int slot, int zero);

// 0x00460BF0, bStringHash.
using StringHashFn = unsigned(const char* text);

}  // namespace

// 0x007594A0. Walks every slot from zero to 0x8A and gives the ride whatever
// the catalogue has for it, then sets the four vinyl colour slots by name.
//
// Three ranges of slots are skipped outright: 0x3A, but only when the model at
// +0x00 is four; 0x4D; and everything from 0x53 to 0x82. The remainder is a
// jump table over 0x4C..0x87 whose entries the original keeps as a byte index
// at 0x007596A4 -- read out of the image, since the table decides which slot
// is special:
//
//     0x4C          the value at +0xCC of the model's own 0xD0-byte record,
//                   in the table whose address is at 0x009B09D8, is the key;
//                   the part lands at +0x178
//     0x85, 0x86    "ORANGE" hashed is the key; +0x25C and +0x260
//     0x87          "WHITE" hashed is the key; +0x264
//     everything    0x00747EC0 with no key at all
//
// The four special slots run 0x007517D0 on the ride afterwards and fall back
// to 0x00759470 when the catalogue has nothing; the ordinary ones do neither
// and simply skip the slot when the catalogue has nothing.
//
// The tail sets slots 0x4F through 0x52 from four hashed names --
// "VINYL_L1_COLOR01", "VINYL_L1_COLOR03", "VINYL_L2_COLOR11" and
// "VINYL_L1_COLOR01" again. The first and the last are the same string and the
// original hashes it twice; that is left as it stands. These four are set
// whatever the catalogue answers, including nothing, which is the one place in
// this function where a part is stored without being tested.
void NFS_THISCALL RideInfo::ApplyDefaultParts(RideInfo* ride) {
    auto* const ride2 = ride;
    void* const catalogue = reinterpret_cast<void*>(NFS_AT(carPartTableCatalog));

    for (int slot = 0; slot < 0x8b; ++slot) {
        const int model = At<int>(ride, 0x00u);

        if (model == 4 && slot == 0x3a) {
            continue;
        }
        if (slot == 0x4d) {
            continue;
        }
        if (slot >= 0x53 && slot <= 0x82) {
            continue;
        }

        if (slot == 0x4c) {
            unsigned char* const models = Global<unsigned char*>(NFS_AT(bss_009B09D8));
            const unsigned key =
                *reinterpret_cast<unsigned*>(models + model * 0xd0 + 0xcc);

            void* const part = ::nfs::Named<LookUpPartFn>(
                &::nfs::frontend::CarPartDatabase_NewGetCarPart)(
                catalogue, model, 0x4c, key, nullptr, -1);
            if (part != nullptr) {
                ride2->field_178 = part;
                RideInfo::UpdatePartsEnabled(ride);
            }
            continue;
        }

        if (slot == 0x85 || slot == 0x86 || slot == 0x87) {
            const char* const name = reinterpret_cast<const char*>(
                slot == 0x87 ? NFS_AT(rdata_008B515C) : NFS_AT(rdata_008B5164));
            const unsigned key = ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(name);

            void* const part = ::nfs::Named<LookUpPartFn>(
                &::nfs::frontend::CarPartDatabase_NewGetCarPart)(
                catalogue, At<int>(ride, 0x00u), slot, key, nullptr, -1);
            if (part == nullptr) {
                ::nfs::Named<FallbackFn>(&::nfs::frontend::RideInfo_SetUpgradePart)(ride, slot, 0);
                continue;
            }

            const unsigned field =
                slot == 0x85 ? 0x25cu : (slot == 0x86 ? 0x260u : 0x264u);
            At<void*>(ride, field) = part;
            RideInfo::UpdatePartsEnabled(ride);
            continue;
        }

        void* const part = ::nfs::Named<DefaultPartFn>(
            &::nfs::frontend::CarPartCatalogue::FindWithLevel)(model, slot, 0);
        if (part != nullptr) {
            RideInfo::SetPart(ride, slot, part, 1);
        }
    }

    unsigned keys[4];
    keys[0] = ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008B5148)));
    keys[1] = ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008B5134)));
    keys[2] = ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008B5120)));
    keys[3] = ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008B5148)));

    for (int index = 0; index < 4; ++index) {
        void* const part = ::nfs::Named<LookUpPartFn>(
            &::nfs::frontend::CarPartDatabase_NewGetCarPart)(
            catalogue, At<int>(ride, 0x00u), 0x4f + index, keys[index],
            nullptr, -1);
        RideInfo::SetPart(ride, 0x4f + index, part, 1);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007594a0, nfs::frontend::RideInfo::ApplyDefaultParts);
NFS_DIAGNOSTIC_CODE(0x007594a0, nfs::frontend::RideInfo::ApplyDefaultParts);
