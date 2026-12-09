#include "core/original_data/shared/objects.h"
#include "game/attrib/keys/reference_key.h"
#include "game/attrib/original_data/objects.h"
#include "core/hash.h"
#include "core/original_data/location.h"
#include "game/runtime/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/keys/reference_key_resolver.h"
#include "game/attrib/keys/reference_key_storage.h"

namespace nfs::attrib {
namespace {

template <ReferenceKey Key>
volatile unsigned& ReferenceKeyStorage() {
    constexpr auto index = static_cast<unsigned>(Key);
    if constexpr (index < detail::contiguousReferenceKeyCount) {
        return detail::contiguousReferenceKeys[index];
    } else if constexpr (Key == ReferenceKey::Nitrous) {
        return detail::nitrousReferenceKey;
    } else {
        static_assert(Key == ReferenceKey::RigidBody);
        return detail::rigidBodyReferenceKey;
    }
}

template <ReferenceKey Key, auto NameAddress>
unsigned InitializeReferenceKey() {
    const unsigned key = Named<decltype(HashString)>(&HashString)(
        reinterpret_cast<const char*>(NameAddress.Address()));
    ReferenceKeyStorage<Key>() = key;
    return key;
}

}  // namespace

// Each startup key has its own external entry. Only this ABI front depends
// on the original two-word argument stack; the resolver owns the operation.
template <ReferenceKey Key>
unsigned ResolveKeyArguments(const volatile unsigned* arguments) {
    return ReferenceKeyResolver::ResolveBorrowed(arguments,
        &ReferenceKeyStorage<Key>());
}

template <ReferenceKey Key>
__attribute__((naked)) unsigned NFS_STDCALL RefKey(void*, int) {
    __asm__ volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P0\n\t"
        "addl $4,%%esp\n\t"
        "ret $8"
        : : "i"(&ResolveKeyArguments<Key>) : "memory");
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00674c40, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::RigidBody>);
NFS_DIAGNOSTIC_CODE(0x00674c40, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::RigidBody>);
NFS_BIND_CODE(0x006a5700, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Damage>);
NFS_DIAGNOSTIC_CODE(0x006a5700, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Damage>);
NFS_BIND_CODE(0x006a5800, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Chassis>);
NFS_DIAGNOSTIC_CODE(0x006a5800, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Chassis>);
NFS_BIND_CODE(0x006a58e0, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Tires>);
NFS_DIAGNOSTIC_CODE(0x006a58e0, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Tires>);
NFS_BIND_CODE(0x006a59c0, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Brakes>);
NFS_DIAGNOSTIC_CODE(0x006a59c0, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Brakes>);
NFS_BIND_CODE(0x006a5aa0, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Transmission>);
NFS_DIAGNOSTIC_CODE(0x006a5aa0, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Transmission>);
NFS_BIND_CODE(0x006a5b80, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Nitrous>);
NFS_DIAGNOSTIC_CODE(0x006a5b80, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Nitrous>);
NFS_BIND_CODE(0x006a5c60, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Induction>);
NFS_DIAGNOSTIC_CODE(0x006a5c60, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Induction>);
NFS_BIND_CODE(0x006a5d40, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Engine>);
NFS_DIAGNOSTIC_CODE(0x006a5d40, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Engine>);
NFS_BIND_CODE(0x006a5e20, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Chopper>);
NFS_DIAGNOSTIC_CODE(0x006a5e20, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Chopper>);
NFS_BIND_CODE(0x006a5f00, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Vehicle>);
NFS_DIAGNOSTIC_CODE(0x006a5f00, nfs::attrib::RefKey<nfs::attrib::ReferenceKey::Vehicle>);

// pvehicle
NFS_BIND_CODE(0x00887c80, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Vehicle, NFS_COPY_LOCATION(rdata_008ADD1C)>);
NFS_DIAGNOSTIC_CODE(0x00887c80, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Vehicle, NFS_COPY_LOCATION(rdata_008ADD1C)>);
// chopperspecs
NFS_BIND_CODE(0x00887ca0, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Chopper, NFS_COPY_LOCATION(rdata_008ADD28)>);
NFS_DIAGNOSTIC_CODE(0x00887ca0, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Chopper, NFS_COPY_LOCATION(rdata_008ADD28)>);
// damagespecs
NFS_BIND_CODE(0x00887cc0, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Damage, NFS_COPY_LOCATION(rdata_008ADD38)>);
NFS_DIAGNOSTIC_CODE(0x00887cc0, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Damage, NFS_COPY_LOCATION(rdata_008ADD38)>);
// tires
NFS_BIND_CODE(0x00887ce0, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Tires, NFS_COPY_LOCATION(rdata_008A0D18)>);
NFS_DIAGNOSTIC_CODE(0x00887ce0, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Tires, NFS_COPY_LOCATION(rdata_008A0D18)>);
// chassis
NFS_BIND_CODE(0x00887d00, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Chassis, NFS_COPY_LOCATION(rdata_008A0D38)>);
NFS_DIAGNOSTIC_CODE(0x00887d00, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Chassis, NFS_COPY_LOCATION(rdata_008A0D38)>);
// brakes
NFS_BIND_CODE(0x00887d20, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Brakes, NFS_COPY_LOCATION(rdata_008A0D40)>);
NFS_DIAGNOSTIC_CODE(0x00887d20, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Brakes, NFS_COPY_LOCATION(rdata_008A0D40)>);
// engine
NFS_BIND_CODE(0x00887d40, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Engine, NFS_COPY_LOCATION(rdata_008A0D30)>);
NFS_DIAGNOSTIC_CODE(0x00887d40, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Engine, NFS_COPY_LOCATION(rdata_008A0D30)>);
// transmission
NFS_BIND_CODE(0x00887d60, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Transmission, NFS_COPY_LOCATION(rdata_008A0D08)>);
NFS_DIAGNOSTIC_CODE(0x00887d60, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Transmission, NFS_COPY_LOCATION(rdata_008A0D08)>);
// induction
NFS_BIND_CODE(0x00887d80, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Induction, NFS_COPY_LOCATION(rdata_008A0D24)>);
NFS_DIAGNOSTIC_CODE(0x00887d80, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Induction, NFS_COPY_LOCATION(rdata_008A0D24)>);
// nos
NFS_BIND_CODE(0x00887da0, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Nitrous, NFS_COPY_LOCATION(rdata_008A0D20)>);
NFS_DIAGNOSTIC_CODE(0x00887da0, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::Nitrous, NFS_COPY_LOCATION(rdata_008A0D20)>);
// rigidbodyspecs
NFS_BIND_CODE(0x00887e40, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::RigidBody, NFS_COPY_LOCATION(rdata_008ADD44)>);
NFS_DIAGNOSTIC_CODE(0x00887e40, nfs::attrib::InitializeReferenceKey<nfs::attrib::ReferenceKey::RigidBody, NFS_COPY_LOCATION(rdata_008ADD44)>);
