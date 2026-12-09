#include "game/render/capture/screenshot_service.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::file {
int Exists(const char* path);
}  // namespace nfs::file
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str



// DriveScreenshots, zPlatform.obj.

namespace nfs::render {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// 0x004647C0 bSPrintf and 0x0065F7A0 bFileExists.
using FormatFn = int(char* destination, const char* format, ...);
using FileExistsFn = int(const char* path);

}  // namespace

// 0x006C0910. The per-frame screenshot driver. Mode 2 at 0x00982BB8 is the
// frame recorder: the total and the period at 0x008F934C and 0x008F9350 are
// held at one or more, the countdown at 0x00982BB0 restarts from the period
// when it runs out and a numbered StreamAnim frame is captured, and the
// recording flag at 0x00982BC0 drops when the frame before the last one has
// been taken. Any other mode resets the frame number to -1 and the
// countdown to zero. Mode 1, read again, takes one screenshot under the
// first free number, the number stepping past every name that exists, and
// clears its request at 0x00982BBC.
void ScreenshotService::Update() {
    char path[0x80];
    if (Global<int>(NFS_AT(bss_00982BB8)) == 2) {
        if (Global<int>(NFS_AT(data_008F934C)) < 1) {
            Global<int>(NFS_AT(data_008F934C)) = 1;
        }
        int period = Global<int>(NFS_AT(data_008F9350));
        if (period < 1) {
            period = 1;
            Global<int>(NFS_AT(data_008F9350)) = 1;
        }
        const int left = Global<int>(NFS_AT(bss_00982BB0)) - 1;
        Global<int>(NFS_AT(bss_00982BB0)) = left;
        if (left <= 0) {
            Global<int>(NFS_AT(bss_00982BB0)) = period;
            const int frame = Global<int>(NFS_AT(data_008F9354)) + 1;
            Global<int>(NFS_AT(data_008F9354)) = frame;
            ::nfs::Named<FormatFn>(&::nfs::str::Format)(
                path, OpaqueAt<const char>(NFS_AT(rdata_008AE950)), frame);
            Capture(path);
        }
        if (Global<int>(NFS_AT(data_008F9354)) == Global<int>(NFS_AT(data_008F934C)) - 1) {
            NFS_OBJ(bss_00982BC0) = 0u;
        }
    } else {
        Global<int>(NFS_AT(data_008F9354)) = -1;
        Global<int>(NFS_AT(bss_00982BB0)) = 0;
    }

    if (Global<int>(NFS_AT(bss_00982BB8)) != 1) {
        return;
    }
    do {
        ::nfs::Named<FormatFn>(&::nfs::str::Format)(path, OpaqueAt<const char>(NFS_AT(rdata_008AE93C)),
                                      Global<int>(NFS_AT(bss_00982BB4)));
        Global<int>(NFS_AT(bss_00982BB4)) = Global<int>(NFS_AT(bss_00982BB4)) + 1;
    } while (::nfs::Named<FileExistsFn>(&::nfs::file::Exists)(path) != 0);
    Capture(path);
    NFS_OBJ(bss_00982BBC) = 0u;
}

void DriveScreenshots_6c0910() { ScreenshotService::Update(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006c0910, nfs::render::DriveScreenshots_6c0910);
NFS_DIAGNOSTIC_CODE(0x006c0910, nfs::render::DriveScreenshots_6c0910);
