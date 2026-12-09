#include "game/net/transport/session_discovery.h"
#include "game/net/transport/broadcast_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {

int SessionDiscovery::ReadIncoming(const volatile unsigned* input) {
    auto* const self = reinterpret_cast<SessionDiscoveryPrefix*>(input[0]);
    auto* const live = static_cast<volatile SessionDiscoveryPrefix*>(self);
    if (live->registry == nullptr)
        live->registry = BroadcastRegistry::Acquire(0x10);

    // 83ED0F reads actual S8 only after the lazy acquire and +A4 publication.
    const char* const name = reinterpret_cast<const char*>(input[1]);
    const char* const target = name != nullptr ? name : self->DefaultName();
    auto* const registry = live->registry;
    if (registry == nullptr) return 0;

    // 83ED26 reads actual S16 before actual S12; neither is an entry snapshot.
    const int capacity = static_cast<int>(input[3]);
    char* const output = reinterpret_cast<char*>(input[2]);
    return BroadcastRegistry::FormatRecords(
        registry, target, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
        output, capacity, 0);
}

int SessionDiscovery::ReadAdvertisements(SessionDiscoveryPrefix*, const char*, char*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReadIncoming) : "memory");
}

std::uint32_t SessionDiscovery::ReadValueIncoming(const volatile unsigned* input) {
    auto* const self = reinterpret_cast<SessionDiscoveryPrefix*>(input[0]);
    auto* const live = static_cast<volatile SessionDiscoveryPrefix*>(self);
    if (live->registry == nullptr)
        live->registry = BroadcastRegistry::Acquire(0x10);

    const char* const name = reinterpret_cast<const char*>(input[1]);
    const char* const target = name != nullptr ? name : self->DefaultName();
    auto* const registry = live->registry;
    if (registry == nullptr) return 0;

    // 83ECD6 reads actual S12 only after the lazy acquire and fresh +A4 read.
    const char* const kind = reinterpret_cast<const char*>(input[2]);
    return BroadcastRegistry::FindValue(registry, target, kind, nullptr, 0);
}

std::uint32_t SessionDiscovery::ReadAdvertisementValue(SessionDiscoveryPrefix*, const char*, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReadValueIncoming) : "memory");
}

} // namespace nfs::net

NFS_BIND_CODE(0x0083ecf0, nfs::net::SessionDiscovery::ReadAdvertisements);
NFS_DIAGNOSTIC_CODE(0x0083ecf0, nfs::net::SessionDiscovery::ReadAdvertisements);
NFS_BIND_CODE(0x0083eca0, nfs::net::SessionDiscovery::ReadAdvertisementValue);
NFS_DIAGNOSTIC_CODE(0x0083eca0, nfs::net::SessionDiscovery::ReadAdvertisementValue);
