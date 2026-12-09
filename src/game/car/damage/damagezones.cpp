#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/damage/damage_zone_catalog.h"
#include "game/car/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs


namespace nfs::hash {
// 0x004522F0, ours since hash64.cpp: reached by name, because the address
// carries our own jump now and OriginalAt on it would come straight back here.
unsigned long long Hash64String(const char* text);
}  // namespace nfs::hash

namespace nfs::car {
namespace {

const unsigned kNames[] = {
    NFS_AT_INT(rdata_008B5E60),  // [0] DZ_FRONT
    NFS_AT_INT(rdata_008B5E58),  // [1] DZ_REAR
    NFS_AT_INT(rdata_008B5E50),  // [2] DZ_LEFT
    NFS_AT_INT(rdata_008B5E44),  // [3] DZ_RIGHT
    NFS_AT_INT(rdata_008B5E38),  // [4] DZ_LFRONT
    NFS_AT_INT(rdata_008B5E2C),  // [5] DZ_RFRONT
    NFS_AT_INT(rdata_008B5E20),  // [6] DZ_LREAR
    NFS_AT_INT(rdata_008B5E14),  // [7] DZ_RREAR
    NFS_AT_INT(rdata_008B5E0C),  // [8] DZ_TOP
    NFS_AT_INT(rdata_008B5E00),  // [9] DZ_BOTTOM
};

static_assert(sizeof(kNames) / sizeof(kNames[0]) == detail::kDamageZoneCount);

unsigned long long Hash64(const char* text) {
    return nfs::hash::Hash64String(text);
}

}  // namespace

using HashStringFn = decltype(::nfs::HashString);

void Car_BuildDamageZoneTable() {
    for (unsigned i = 0; i < detail::kDamageZoneCount; ++i) {
        const char* const name = reinterpret_cast<const char*>(kNames[i]);
        const unsigned long long wide = Hash64(name);

        auto& row = detail::DamageZoneSystemNameAt(i);
        row.hash64Low = static_cast<unsigned>(wide);
        row.hash64High = static_cast<unsigned>(wide >> 32);
        row.hash = ::nfs::Named<HashStringFn>(&::nfs::HashString)(name);
        row.name = name;
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0088d770, nfs::car::Car_BuildDamageZoneTable);
NFS_DIAGNOSTIC_CODE(0x0088d770, nfs::car::Car_BuildDamageZoneTable);
