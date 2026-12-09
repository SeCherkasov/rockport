#pragma once

#include <cstddef>

namespace nfs::text::formatter_storage {

inline constexpr unsigned kOutputCount = 5;
inline constexpr unsigned kOutputBytes = 0x800;

struct FormatterStorage {
    unsigned short outputs[kOutputCount][kOutputBytes / sizeof(unsigned short)];
    volatile unsigned nextOutput;
    void* lookupCallback;
};

static_assert(sizeof(unsigned) == 4 && sizeof(unsigned short) == 2 && sizeof(void*) == 4);
static_assert(alignof(FormatterStorage) == 4);
static_assert(offsetof(FormatterStorage, outputs) == 0);
static_assert(offsetof(FormatterStorage, nextOutput) == 0x2800);
static_assert(offsetof(FormatterStorage, lookupCallback) == 0x2804);
static_assert(sizeof(FormatterStorage) == 0x2808);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern FormatterStorage localizedFormatterStorage __asm__("localizedFormatterStorage");
#endif

inline __attribute__((always_inline)) FormatterStorage& State() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return localizedFormatterStorage;
#else
    return *reinterpret_cast<FormatterStorage*>(0x009bb550u);
#endif
}

} // namespace nfs::text::formatter_storage
