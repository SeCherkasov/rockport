#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::leaf {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// push ebp / mov eax,[ebp+8] / mov [ecx+Off],eax / ret 4
template <unsigned Off>
void NFS_THISCALL SetField(void* self, unsigned value) {
    At<unsigned>(self, Off) = value;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x0082b7f0, nfs::leaf::SetField<0x60u>);
NFS_DIAGNOSTIC_CODE(0x0082b7f0, nfs::leaf::SetField<0x60u>);
