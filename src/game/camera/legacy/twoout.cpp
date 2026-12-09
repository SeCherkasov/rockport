#include <stdarg.h>
#include "core/fill.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/string/string.h"
#include "game/camera/controllers/ice_manager.h"
#include "core/original_data/shared/objects.h"

// Bodies of zCamera.obj that have no file of their own yet.

namespace nfs::camera {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

}  // namespace nfs::camera

namespace nfs::leaf {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// mov edx,[ecx+A] / mov [out],edx / mov ecx,[ecx+B] / mov [out+O],ecx
template <unsigned A, unsigned B, unsigned O>
void* NFS_THISCALL TwoOut(void* self, void* out) {
    At<unsigned>(out, 0) = At<unsigned>(self, A);
    At<unsigned>(out, O) = At<unsigned>(self, B);
    return out;
}

}  // namespace nfs::leaf



NFS_BIND_CODE(0x00651700, nfs::leaf::TwoOut<0xcu, 0x38u, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x00651700, nfs::leaf::TwoOut<0xcu, 0x38u, 0x4u>);
