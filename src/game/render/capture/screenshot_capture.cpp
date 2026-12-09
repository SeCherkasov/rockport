#include "game/render/capture/screenshot_service.h"
#include "platform/render.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// CaptureScreenshot, zPlatform.obj.

namespace nfs::render {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006C05E0. The back buffer at 0x00982A28 copied into a lockable
// A8R8G8B8 render target of the screen's size, locked read-only and written
// out through SaveScreenshotTarga when its format is A8R8G8B8 or X8R8G8B8.
// Every failure returns at once; one that comes after the target exists
// leaves it unreleased, which is the original's doing.
void ScreenshotService::Capture(const char* path) {
    void* surface = nullptr;
    struct {
        int pitch;
        void* bits;
    } locked;
    platform::render::ImageInfo desc;

    void* const device = NFS_OBJ(bss_00982BDC, .field_00);
    if (::nfs::platform::render::CreateSurface(device, {{Global<unsigned>(NFS_AT(bss_00982BE4)), Global<unsigned>(NFS_AT(bss_00982BE8))}, ::nfs::platform::render::gpu::Format::BGRA8, 1, 1, 1, true}, &surface) != 0) {
        return;
    }
    void* const again = NFS_OBJ(bss_00982BDC, .field_00);
    if (::nfs::platform::render::CopySurface(again, NFS_OBJ(bss_00982A28), surface) != 0) {
        return;
    }
    if (::nfs::platform::render::MapSurface(surface, &locked, ::nfs::platform::render::MapAccess::Read) != 0) {
        return;
    }
    ::nfs::platform::render::GetSurfaceInfo(surface, &desc);
    if (desc.format == platform::render::gpu::Format::BGRA8) {
        SaveTarga(&desc, &locked, path);
    }
    ::nfs::platform::render::UnlockSurface(surface);
    ::nfs::platform::render::ReleaseObject(surface);
}

void CaptureScreenshot_6c05e0(const char* path) {
    ScreenshotService::Capture(path);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c05e0, nfs::render::CaptureScreenshot_6c05e0);
NFS_DIAGNOSTIC_CODE(0x006c05e0, nfs::render::CaptureScreenshot_6c05e0);
