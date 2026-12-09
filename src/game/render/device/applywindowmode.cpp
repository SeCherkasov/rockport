#include "game/render/device/resources.h"
#include "game/render/device/presentation_record.h"
#include "platform/resolutions.h"
#include "platform/window.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep12 {
}  // namespace nfs::sweep12



// ApplyWindowMode, zSim.obj.

namespace nfs::render {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace


// 0x006DE150. The window put back the way the flag at 0x00982BF0 now says.
// The flag is toggled here and nowhere else on this path: whatever it was, it
// becomes the other, and everything below reads it back rather than the copy.
//
// The rectangle at 0x0093DAA4 is a left, top, right, bottom -- the two sizes
// are differences, which is what says which way round it lies -- and the style
// word is written whole, not merged into what the window already had.
void ApplyWindowMode_6de150() {
    using SetWindowPosFn =
        int NFS_STDCALL(void*, void*, int, int, int, int, unsigned);
    using SetWindowLongFn = int NFS_STDCALL(void*, int, int);
    using GetClientRectFn = int NFS_STDCALL(void*, void*);

    const int was = Global<int>(NFS_AT(bss_00982BF0));
    const int mode =
        ::nfs::platform::resolutions::CurrentRefresh();
    Global<int>(NFS_AT(bss_00982BF0)) = was == 0 ? 1 : 0;

    DeviceResources::ConfigureDisplayMode(
        NFS_OBJ(bss_00982BE4), NFS_OBJ(bss_00982BE8), mode);
    DeviceResources::ResetDevice();

    if (Global<int>(NFS_AT(bss_00982BF0)) != 0) {
        const int left = Global<int>(NFS_AT(bss_0093DAA4));
        const int top = Global<int>(NFS_AT(bss_0093DAA8));
        ::nfs::platform::window::SetPosition(
            Global<void*>(NFS_AT(bss_00982BF4)), reinterpret_cast<void*>(-2), left, top,
            Global<int>(NFS_AT(bss_0093DAAC)) - left, Global<int>(NFS_AT(bss_0093DAB0)) - top,
            0x40u);
        ::nfs::platform::window::SetProperty(Global<void*>(NFS_AT(bss_00982BF4)), -16,
                                                 0x10c00000);
    }
    ::nfs::platform::window::ClientRect(
        Global<void*>(NFS_AT(bss_00982BF4)), detail::ClientAreaStorage());
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006de150, nfs::render::ApplyWindowMode_6de150);
NFS_DIAGNOSTIC_CODE(0x006de150, nfs::render::ApplyWindowMode_6de150);
