#pragma once

#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::runtime {

inline constexpr unsigned kLocaleCategoryCount = 6;

struct LocaleCategorySlot {
    const char* name;
    char* locale;
    int (*install)();
};

// The last four bytes of the 140-byte expanded-name cache are the
// representation of entries[0].name (LC_ALL). Its locale is also the
// dynamically allocated composite-name buffer.
struct LocaleCategoryRegistry {
    char expandedNamePrefix[0x88];
    LocaleCategorySlot entries[kLocaleCategoryCount];
};
struct LocaleCategoryHandles {
    unsigned values[kLocaleCategoryCount];
};
static_assert(sizeof(LocaleCategorySlot) == 0x0c);
static_assert(offsetof(LocaleCategorySlot, locale) == 4);
static_assert(offsetof(LocaleCategorySlot, install) == 8);
static_assert(offsetof(LocaleCategoryRegistry, entries) == 0x88);
static_assert(sizeof(LocaleCategoryRegistry) == 0xd0);
static_assert(sizeof(LocaleCategoryHandles) == 0x18);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern LocaleCategoryRegistry localeCategoryRegistry __asm__("localeCategoryRegistry");
extern LocaleCategoryHandles localeCategoryHandles __asm__("localeCategoryHandles");
#endif

inline volatile LocaleCategorySlot& LocaleCategorySlotAt(unsigned category) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    auto& slots = localeCategoryRegistry.entries;
    if (category < kLocaleCategoryCount) return slots[category];
    const auto address = reinterpret_cast<unsigned>(&slots[0]);
#else
    const auto address = NFS_AT(data_00906C78);
#endif
    // The physical entry reads the borrowed category again after callbacks.
    return *reinterpret_cast<volatile LocaleCategorySlot*>(address + category * 12u);
}
inline volatile unsigned& LocaleCategoryHandleAt(unsigned category) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    auto& handles = localeCategoryHandles.values;
    if (category < kLocaleCategoryCount) return handles[category];
    const auto address = reinterpret_cast<unsigned>(&handles[0]);
#else
    const auto address = NFS_AT(bss_009BAD98);
#endif
    return *reinterpret_cast<volatile unsigned*>(address + category * 4u);
}
inline char* volatile& LocaleCompositeNameBuffer() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return static_cast<volatile LocaleCategorySlot&>(localeCategoryRegistry.entries[0]).locale;
#else
    return *reinterpret_cast<char* volatile*>(NFS_AT(data_00906C7C));
#endif
}
inline char* ExpandedLocaleNameCache() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    // Character access to the whole object allows the original overlap.
    return reinterpret_cast<char*>(&localeCategoryRegistry);
#else
    return reinterpret_cast<char*>(NFS_AT(data_00906BF0));
#endif
}

}  // namespace nfs::runtime
