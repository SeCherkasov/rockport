#include "core/hook.h"
#include "game/render/device/resources.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep02 {

// 0x006C5090: cdecl, no arguments, no `this`. Checks the cached PCI
// vendor/device identifiers against a fixed exclusion list: vendor must be
// 0x10DE (nVidia), a second device word must be below 0xFFFF0300, and the
// device id must not be one of five listed values.
bool IsVendorDeviceExcluded() {
    if (::nfs::render::DeviceResources::AdapterIdentity().vendorId != 0x10DE) {
        return false;
    }
    if (::nfs::render::DeviceResources::Capabilities().advancedMaterials) {
        return false;
    }
    unsigned device = ::nfs::render::DeviceResources::AdapterIdentity().deviceId;
    if (device == 0x330 || device == 0x331 || device == 0x332 ||
        device == 0x333 || device == 0x334) {
        return false;
    }
    return true;
}

}  // namespace nfs::sweep02

NFS_BIND_CODE(0x006c5090, nfs::sweep02::IsVendorDeviceExcluded);
NFS_DIAGNOSTIC_CODE(0x006c5090, nfs::sweep02::IsVendorDeviceExcluded);
