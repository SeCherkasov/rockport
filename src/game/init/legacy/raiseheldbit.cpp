#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/init/legacy/class_008a6af8.h"
#include "core/original_data/shared/objects.h"

// RaiseHeldBit, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x00621930. The same bit raised.
void NFS_THISCALL RaiseHeldBit_621930(void* self) {
    auto* const obj = static_cast<Class_008A6AF8*>(self);
    void* const held = obj->field_8;
    obj->field_0 = NFS_AT(rdata_008A6AE8, __builtin_offsetof(::nfs::copy::Rdata_008A6AE8, field_10));
    if (held != nullptr) {
        At<unsigned>(held, 0x10) |= 0x100u;
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00621930, nfs::init::RaiseHeldBit_621930);
NFS_DIAGNOSTIC_CODE(0x00621930, nfs::init::RaiseHeldBit_621930);
