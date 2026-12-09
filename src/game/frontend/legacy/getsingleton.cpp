#include "game/net/rooms/lobbychat.h"
#include "game/net/sessions/tier_point_table.h"
#include "game/runtime/exit_registry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep04 { void NFS_THISCALL ResetTableUsingSingleton_795060(void* self); }

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// GetSingleton, EA library unit 01.

namespace nfs::sweep13 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00799F50. Flat form, flag byte at 0x009B93E0. Zeroes three disjoint
// ranges: 0x009B92B4..+0x84 and 0x009B935C..+0x84 (both `rep stos`, hence
// __builtin_memset here) and 0x009B9338..+0x21 (eight explicit dword stores
// plus a trailing byte store in the original, equally a flat zero run).
// There is a genuine 3-byte gap the original never writes, between
// 0x009B9359 and 0x009B935C -- left alone. The flag write sits between the
// third range's setup and its own `rep stos`, exactly where the original
// puts it. A fourth, unrelated range at 0x009B3E20..+0x78 is zeroed after
// the flag is set; teardown 0x0088F060. Returns 0x009B92B0, four bytes
// *before* the first zeroed range -- that leading dword is never touched by
// this function.
void* GetSingleton_799f50() {
    constexpr unsigned kFlag = 0x009b93e0u;
    constexpr unsigned kBase = 0x009b92b0u;
    if ((Global<unsigned char>(NFS_AT(bss_009B93E0)) & 1u) == 0u) {
        // Every base goes through the barrier. GCC expands a fill of this
        // size as two stores a turn -- one at the base, one at `base - 4`
        // with the index stepping by eight -- and that second literal is an
        // address the image never names (`make consts` caught 0x009B3E1C).
        __builtin_memset(::nfs::OpaqueAt(NFS_AT(bss_009B92B0, 0x4)), 0, 0x84u);
        __builtin_memset(::nfs::OpaqueAt(NFS_AT(bss_009B92B0, 0x88)), 0, 0x21u);
        __builtin_memset(::nfs::OpaqueAt(NFS_AT(bss_009B92B0, 0xac)), 0, 0x84u);
        Global<unsigned>(NFS_AT(bss_009B93E0)) |= 1u;
        __builtin_memset(::nfs::Opaque(&::nfs::net::SessionTierPoints()), 0,
                         sizeof(::nfs::net::TierPointTable));
        ::nfs::runtime::ExitRegistry::RegisterAtExit(
            [] { sweep04::ResetTableUsingSingleton_795060(OpaqueAt<void>(NFS_AT(bss_009B92B0))); });
    }
    return reinterpret_cast<void*>(NFS_AT(bss_009B92B0));
}

}  // namespace nfs::sweep13

namespace nfs::sweep04 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0079A9E0. Two eight-byte ring sentinels (each pointing at itself when
// empty) plus a two-dword header and a two-dword tail block, all set up on
// first call.
void* GetSingleton_79a9e0() {
    constexpr unsigned kBase = 0x009b9418u;
    constexpr auto kExtra = NFS_DATA_LOCATION(bss_009B9430);
    constexpr unsigned kFlag = 0x009b9438u;
    if ((Global<unsigned char>(NFS_AT(bss_009B9438) + offsetof(::nfs::copy::Bss_009B9438, field_00)) & 1u) == 0u) {
        auto* const owner = reinterpret_cast<::nfs::copy::Bss_009B9418*>(
            NFS_AT(bss_009B9418));
        owner->field_08.next = &owner->field_08;
        owner->field_08.previous = &owner->field_08;
        Global<decltype(::nfs::copy::bss_009B9438.field_00)>(NFS_AT(bss_009B9438)) |= 1u;
        Global<unsigned>(NFS_AT(bss_009B9418) + 0x00u) = 0u;
        Global<unsigned>(NFS_AT(bss_009B9418) + 0x04u) = 0u;
        owner->field_10.next = &owner->field_10;
        owner->field_10.previous = &owner->field_10;
        Global<unsigned>(NFS_LOCATION_ADDRESS(kExtra) + 0x00u) = 0u;
        Global<unsigned>(NFS_LOCATION_ADDRESS(kExtra) + 0x04u) = 0u;
        ::nfs::runtime::ExitRegistry::RegisterAtExit(
            reinterpret_cast<void (*)()>(&::nfs::net::LobbyChat::DestroyGlobal));
    }
    return reinterpret_cast<void*>(NFS_AT(bss_009B9418));
}

}  // namespace nfs::sweep04

NFS_BIND_CODE(0x00799f50, nfs::sweep13::GetSingleton_799f50);
NFS_DIAGNOSTIC_CODE(0x00799f50, nfs::sweep13::GetSingleton_799f50);
NFS_BIND_CODE(0x0079a9e0, nfs::sweep04::GetSingleton_79a9e0);
NFS_DIAGNOSTIC_CODE(0x0079a9e0, nfs::sweep04::GetSingleton_79a9e0);
