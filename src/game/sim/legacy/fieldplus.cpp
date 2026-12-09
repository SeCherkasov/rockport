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

// mov eax,[ecx+Off] / test / je / add eax,Add / ret
template <unsigned Off, unsigned Add>
void* NFS_THISCALL FieldPlus(void* self) {
    unsigned char* const value = At<unsigned char*>(self, Off);
    return value == nullptr ? nullptr : value + static_cast<int>(Add);
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x006e9fa0, nfs::leaf::FieldPlus<0x34u, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x006e9fa0, nfs::leaf::FieldPlus<0x34u, 0x4u>);
