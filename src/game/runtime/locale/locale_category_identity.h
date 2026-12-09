#pragma once

#include "game/runtime/locale/locale_category_registry.h"

namespace nfs::runtime {

struct __attribute__((may_alias)) LocaleIdentity {
    unsigned short language;
    unsigned short country;
    unsigned short codePage;
};
static_assert(sizeof(LocaleIdentity) == 6);
static_assert(offsetof(LocaleIdentity, country) == 2);
static_assert(offsetof(LocaleIdentity, codePage) == 4);

struct LocaleCategoryIdentities {
    LocaleIdentity values[kLocaleCategoryCount];
};
static_assert(sizeof(LocaleCategoryIdentities) == 0x24);

enum class LocaleIdentityCategory : unsigned {
    Character = 2,
    Monetary = 3,
    Numeric = 4,
    Time = 5,
};

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern LocaleCategoryIdentities localeCategoryIdentities __asm__("localeCategoryIdentities");
#endif

inline LocaleIdentity* LocaleIdentityAt(unsigned category) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    auto& values = localeCategoryIdentities.values;
    if (category < kLocaleCategoryCount)
        return &values[category];
    const auto address = reinterpret_cast<unsigned>(&values[0]);
#else
    const auto address = NFS_AT(bss_009BAEFC, 4);
#endif
    // Preserve the physical entry's 32-bit address arithmetic for a
    // category read again from the borrowed argument after a call.
    return reinterpret_cast<LocaleIdentity*>(
        address + category * static_cast<unsigned>(sizeof(LocaleIdentity)));
}

inline const volatile LocaleIdentity& LocaleIdentityFor(LocaleIdentityCategory category) {
    return *LocaleIdentityAt(static_cast<unsigned>(category));
}

}  // namespace nfs::runtime
