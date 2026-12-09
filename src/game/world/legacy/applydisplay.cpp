#include "game/render/device/resources.h"
#include "platform/resolutions.h"
#include "core/hook.h"

namespace nfs::world {

// 0x006DB2D0: apply the configured dimensions and reset the device.
void ApplyDisplay_6db2d0() {
    unsigned second;
    unsigned first;
    ::nfs::render::DeviceResources::ReadConfiguredDimensions(first, second);
    const unsigned mode = ::nfs::platform::resolutions::CurrentRefresh();
    ::nfs::render::DeviceResources::ConfigureDisplayMode(first, second, mode);
    ::nfs::render::DeviceResources::ResetDevice();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006db2d0, nfs::world::ApplyDisplay_6db2d0);
NFS_DIAGNOSTIC_CODE(0x006db2d0, nfs::world::ApplyDisplay_6db2d0);
