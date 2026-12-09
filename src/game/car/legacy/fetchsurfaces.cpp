#include "platform/render.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// FetchSurfaces, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x006BCF60, 52 bytes. Clears the word at 0x00982A24 and fetches from the
// device held at 0x00982BDC the back buffer (slot +0x48, GetBackBuffer
// 0, 0, 0 into 0x00982A28) and the depth-stencil surface (slot +0xA0 into
// 0x00982A2C), the device re-read before the second call. Both slots are
// COM stdcall with the device as the first stack word; the second call's
// eax is the answer. cdecl, bare `ret`.

int FetchSurfaces_6bcf60() {
    void* const device = NFS_OBJ(bss_00982BDC, .field_00);
    Global<unsigned>(NFS_AT(bss_00982A24)) = 0;
    ::nfs::platform::render::GetBackBuffer(device, reinterpret_cast<void**>(NFS_AT(bss_00982A28)));
    void* const again = NFS_OBJ(bss_00982BDC, .field_00);
    return ::nfs::platform::render::GetDepthSurface(
        again, reinterpret_cast<void**>(NFS_AT(bss_00982A2C)));
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006bcf60, nfs::car::FetchSurfaces_6bcf60);
NFS_DIAGNOSTIC_CODE(0x006bcf60, nfs::car::FetchSurfaces_6bcf60);
