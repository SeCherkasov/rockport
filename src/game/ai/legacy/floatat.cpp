#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// FloatAt, zPhysicsBehaviors.obj.

namespace nfs::leaf {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// mov eax,[esp+4] / fld [ecx+eax*4+Off] / ret 4
template <unsigned Off>
float NFS_THISCALL FloatAt(void* self, unsigned index) {
    return At<float>(self, Off + index * 4);
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00409e40, nfs::leaf::FloatAt<0xacu>);
NFS_DIAGNOSTIC_CODE(0x00409e40, nfs::leaf::FloatAt<0xacu>);
