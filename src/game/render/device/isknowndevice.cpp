#include "game/render/device/resources.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// IsKnownDevice, zPlatform.obj.

namespace nfs::render {
namespace {
template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006C50E0. Two device identifiers of one vendor.
bool IsKnownDevice_6c50e0() {
    if (DeviceResources::AdapterIdentity().vendorId != 0x8086u) {
        return false;
    }
    const unsigned device = DeviceResources::AdapterIdentity().deviceId;
    return device == 0x2772u || device == 0x2582u;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c50e0, nfs::render::IsKnownDevice_6c50e0);
NFS_DIAGNOSTIC_CODE(0x006c50e0, nfs::render::IsKnownDevice_6c50e0);
