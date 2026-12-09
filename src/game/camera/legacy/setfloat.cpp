#include "core/hook.h"
#include "core/original.h"

// SetFloat, zCamera.obj.

namespace nfs::camera {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x0046A170
void NFS_THISCALL SetFloat_46a170(void* self, float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    const float previous = At<float>(self, 0xc);
    At<unsigned>(self, 0x4) = bits;
    if (!(value == previous)) {
        At<unsigned short>(self, 0x28) = 2;
    }
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x0046a170, nfs::camera::SetFloat_46a170);
NFS_DIAGNOSTIC_CODE(0x0046a170, nfs::camera::SetFloat_46a170);
