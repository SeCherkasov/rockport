#include "game/file/filesystem/platform_services.h"
#include "game/file/filesystem/platform_settings.h"

#include "game/memory/pools/platform_block_transfers.h"
#include "game/thread/periodic_timer.h"
#include "platform/threads.h"
#include "core/original.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {

constinit PlatformFileSettings gPlatformFileSettings{
    .bytes = sizeof(PlatformFileSettings),
    .allocator = nullptr,
    .handleCount = 8,
    .operationCount = 0x80,
    .searchPathCount = 2,
    .searchPathBytes = 0x400,
    .deviceCount = 0x1c,
    .deviceThreadStackSize = 0,
    .unk_20 = {},
    .transferChunkBytes = 0x2000,
    .allocationNoteValue = 0x80,
    .cacheDirectory = nullptr,
    .sourceDirectory = nullptr,
    .maximumCacheBytesLow = 0,
    .maximumCacheBytesHigh = 0,
    .minimumFreeBytesLow = 0,
    .minimumFreeBytesHigh = 0,
    .unk_48 = {},
};

unsigned THREAD_yield(unsigned milliseconds) {
    return platform::SleepAlertable(milliseconds, 1);
}
unsigned CurrentTick() {
    return thread::PeriodicTimer::TicksCell();
}
bool AdoptSettings(void* settings) {
    const unsigned bytes = *static_cast<unsigned*>(settings);
    if (bytes < sizeof(unsigned) || bytes > sizeof(PlatformFileSettings)) {
        return false;
    }
    ::nfs::memory::PlatformBlockTransfers::Copy(settings, &FileSettings(), bytes);
    return true;
}
bool StoreSettings(void* settings) {
    auto* const platformSettings = &FileSettings();
    const unsigned bytes = *static_cast<unsigned*>(settings);
    constexpr auto minimumBytes = offsetof(PlatformFileSettings, allocationNoteValue)
        + sizeof(PlatformFileSettings::allocationNoteValue);
    if (bytes < minimumBytes || bytes > sizeof(PlatformFileSettings)) {
        return false;
    }
    if (bytes < sizeof(PlatformFileSettings)) {
        memory::PlatformBlockTransfers::Clear(platformSettings, sizeof(PlatformFileSettings));
    }
    memory::PlatformBlockTransfers::Copy(platformSettings, settings, bytes);
    *OpaqueAt<unsigned>(NFS_AT(data_0090772C)) = platformSettings->allocationNoteValue;
    return true;
}
}  // namespace nfs::file
NFS_BIND_CODE(0x007ec298, nfs::file::THREAD_yield);
NFS_DIAGNOSTIC_CODE(0x007ec298, nfs::file::THREAD_yield);
NFS_BIND_CODE(0x007ecd3d, nfs::file::CurrentTick);
NFS_DIAGNOSTIC_CODE(0x007ecd3d, nfs::file::CurrentTick);
NFS_BIND_CODE(0x007ecddf, nfs::file::AdoptSettings);
NFS_DIAGNOSTIC_CODE(0x007ecddf, nfs::file::AdoptSettings);
NFS_BIND_CODE(0x007ece0c, nfs::file::StoreSettings);
NFS_DIAGNOSTIC_CODE(0x007ece0c, nfs::file::StoreSettings);
