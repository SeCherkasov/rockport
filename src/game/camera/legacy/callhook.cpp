#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// CallHook, zCamera.obj.

namespace nfs::camera {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::camera

namespace nfs::camera {
namespace {using HookFn_46e090 = unsigned(unsigned value);

}  // namespace

// 0x0046E090, 25 bytes. Calls the hook at +0x14 (cdecl, one word) when
// set; otherwise answers zero (eax is the null field, `xor al,al`).
// Thiscall, one stack word, `ret 0x4`.
unsigned NFS_THISCALL CallHook_46e090(void* self, unsigned value) {
    HookFn_46e090* const hook = At<HookFn_46e090*>(self, 0x14u);
    if (hook == nullptr) {
        return 0u;
    }
    return hook(value);
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x0046e090, nfs::camera::CallHook_46e090);
NFS_DIAGNOSTIC_CODE(0x0046e090, nfs::camera::CallHook_46e090);
