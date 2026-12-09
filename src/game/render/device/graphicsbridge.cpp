#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"

// Bridges from original game entry addresses to our graphics and math APIs.
// Calls use the original stdcall arguments and native implementations directly.

namespace nfs::render {

// 0x007E7D52: SDK version word in, our graphics API out; stdcall.
void* NFS_STDCALL CreateGraphicsApi_7e7d52([[maybe_unused]] unsigned sdk_version) {
    return ::nfs::platform::render::CreateGraphicsApi();
}

}  // namespace nfs::render

NFS_BIND_CODE(0x007e7d52, nfs::render::CreateGraphicsApi_7e7d52);
NFS_DIAGNOSTIC_CODE(0x007e7d52, nfs::render::CreateGraphicsApi_7e7d52);
