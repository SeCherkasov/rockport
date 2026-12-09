#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::audio {

// The original decoder registry records use DWORD key/table/instance at
// 0x00866852, 0x0086685D, 0x008668A7 and 0x008668B2. This prefix does not
// constrain the mutable count, index, callback targets or allocation graph.
struct DecoderRegistryEntry {
    std::uint32_t key;
    void* table;
    void* instance;
};

static_assert(sizeof(void*) == 4);
static_assert(sizeof(DecoderRegistryEntry) == 0x0C);
static_assert(offsetof(DecoderRegistryEntry, key) == 0x00);
static_assert(offsetof(DecoderRegistryEntry, table) == 0x04);
static_assert(offsetof(DecoderRegistryEntry, instance) == 0x08);

// LEA/SHL addressing in 0x0086682D/0x00866830 and the current-entry
// consumers wraps in 32 bits even for an unchecked signed count/index.
inline DecoderRegistryEntry* DecoderRegistryEntryAtWord(unsigned base,
                                                        unsigned index) {
    return reinterpret_cast<DecoderRegistryEntry*>(base + index * 0x0Cu);
}

}  // namespace nfs::audio
