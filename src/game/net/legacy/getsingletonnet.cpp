#include "game/net/sessions/sessionrecords.h"
#include "game/runtime/exit_registry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net { void NFS_THISCALL Destroy_7946a0(void* self); }
namespace nfs::net {
void* NFS_THISCALL Construct_792920(void* self);;
using Construct_792920Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// GetSingleton, EA library unit 02.

namespace nfs::sweep13 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Shared constructor signature for the three delegated singleton bodies
// below (0x00792F80, 0x0079BA30, 0x00792920): thiscall, no stack argument,
// void return (the caller never reads eax back from any of them).
using DelegatedCtorFn = void* NFS_THISCALL (void*);

}  // namespace

// 0x00796D30. Guards 0x009B5850 with the flag byte at 0x009B5A90, delegated
// construction through 0x00792920, teardown 0x0088F030. Like 0x00794F80,
// every call republishes the pointer, here into 0x009B41F0.
void* GetSingleton_796d30() {
    constexpr auto kBase = NFS_DATA_LOCATION(bss_009B5850);
    constexpr auto kFlag = NFS_DATA_LOCATION(bss_009B5A90);
    constexpr auto kCurrent = NFS_DATA_LOCATION(bss_009B41F0);
    if ((Global<unsigned char>(NFS_LOCATION_ADDRESS(kFlag)) & 1u) == 0u) {
        Global<unsigned>(NFS_LOCATION_ADDRESS(kFlag)) |= 1u;
        ::nfs::Named<::nfs::net::Construct_792920Fn>(&::nfs::net::Construct_792920)(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kBase)));
        ::nfs::runtime::ExitRegistry::RegisterAtExit(
            [] { net::Destroy_7946a0(OpaqueAt<void>(NFS_AT(bss_009B5850))); });
    }
    Global<unsigned>(NFS_LOCATION_ADDRESS(kCurrent)) = NFS_LOCATION_ADDRESS(kBase);
    return reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kBase));
}

}  // namespace nfs::sweep13

namespace nfs::sweep13 {
void NFS_THISCALL RemoveTaggedNode_79c410(void* self);
}  // namespace nfs::sweep13

namespace nfs::net {
namespace {

RosterOwnerPrefix* RosterStorage() {
    return reinterpret_cast<RosterOwnerPrefix*>(NFS_AT(bss_009B9690));
}

RosterRecordPrefix* RosterRecords() {
    return reinterpret_cast<RosterRecordPrefix*>(NFS_AT(bss_009B9698));
}

constexpr unsigned kRosterRecordWords = sizeof(RosterRecordPrefix) / sizeof(unsigned);
constexpr unsigned kEmptyRoster = 0xffffffffu;

}  // namespace

RosterOwnerPrefix* RosterOwnerPrefix::Instance() {
    auto* const owner = RosterStorage();
    auto* const guard = reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009B9D0C));
    if ((*reinterpret_cast<volatile unsigned char*>(guard) & 1u) == 0u) {
        // The original snapshots the whole guard before clearing either block.
        const unsigned initializedGuard = *guard | 1u;
        auto* const header = static_cast<volatile RosterOwnerPrefix*>(owner);
        header->unk_00 = 0u;
        header->unk_04 = 0u;
        auto* const records = RosterRecords();
        ::nfs::ZeroWordsBlock(records, kRosterRecordWords);
        *guard = initializedGuard;
        static_cast<volatile RosterRecordPrefix*>(records)->field_00 = kEmptyRoster;
        ::nfs::runtime::ExitRegistry::RegisterAtExit(reinterpret_cast<void (*)()>(&RosterOwnerPrefix::CleanupAtExit));
    }
    return owner;
}

int RosterOwnerPrefix::CleanupAtExit() {
    sweep13::RemoveTaggedNode_79c410(RosterStorage());
    auto* const records = RosterRecords();
    ::nfs::ZeroWordsBlock(records, kRosterRecordWords);
    static_cast<volatile RosterRecordPrefix*>(records)->field_00 = kEmptyRoster;
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00796d30, nfs::sweep13::GetSingleton_796d30);
NFS_DIAGNOSTIC_CODE(0x00796d30, nfs::sweep13::GetSingleton_796d30);
NFS_BIND_CODE(0x0079ca30, nfs::net::RosterOwnerPrefix::Instance);
NFS_DIAGNOSTIC_CODE(0x0079ca30, nfs::net::RosterOwnerPrefix::Instance);
NFS_BIND_CODE(0x0088f0e0, nfs::net::RosterOwnerPrefix::CleanupAtExit);
NFS_DIAGNOSTIC_CODE(0x0088f0e0, nfs::net::RosterOwnerPrefix::CleanupAtExit);
