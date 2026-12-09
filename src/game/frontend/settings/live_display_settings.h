#pragma once

#include <cstddef>

#include "game/frontend/settings/option_records.h"

namespace nfs::frontend {

struct LiveDisplaySettingsStorage {
    DisplaySettings settings;
    // Preserve the original bytes following Shadow Detail, outside the record.
    unsigned trailingWords[3];
};

static_assert(offsetof(LiveDisplaySettingsStorage, settings) == 0x00);
static_assert(offsetof(DisplaySettings, unk_04) == 0x04);
static_assert(offsetof(DisplaySettings, unk_80) == 0x80);
static_assert(offsetof(LiveDisplaySettingsStorage, trailingWords) == 0x84);
static_assert(sizeof(LiveDisplaySettingsStorage) == 0x90);
static_assert(alignof(LiveDisplaySettingsStorage) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern LiveDisplaySettingsStorage liveDisplaySettingsStorage
    __asm__("liveDisplaySettingsStorage");
#endif

inline DisplaySettings& LiveDisplaySettings() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return liveDisplaySettingsStorage.settings;
#else
    return *reinterpret_cast<DisplaySettings*>(0x009017b0u);
#endif
}

}  // namespace nfs::frontend

// Registry import and export tables still use the legacy name for the size word.
namespace nfs::copy::raw {
extern unsigned char data_009017B4[] __asm__("data_009017B4");
}  // namespace nfs::copy::raw

namespace nfs::copy::at {
inline constexpr unsigned data_009017B4 = 0x009017b4u;
}  // namespace nfs::copy::at
