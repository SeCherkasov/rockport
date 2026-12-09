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

// mov eax,[ecx+Off] / test / je / mov [eax+Inner],V / ret
template <unsigned Off, unsigned Inner, unsigned V>
void* NFS_THISCALL SetThrough(void* self) {
    void* const target = At<void*>(self, Off);
    if (target != nullptr) {
        At<unsigned>(target, Inner) = V;
    }
    return target;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x004d29b0, nfs::leaf::SetThrough<0x10u, 0x3cu, 0x00000001u>);
NFS_DIAGNOSTIC_CODE(0x004d29b0, nfs::leaf::SetThrough<0x10u, 0x3cu, 0x00000001u>);
NFS_BIND_CODE(0x004dc270, nfs::leaf::SetThrough<0x10u, 0x3cu, 0x00000001u>);
NFS_DIAGNOSTIC_CODE(0x004dc270, nfs::leaf::SetThrough<0x10u, 0x3cu, 0x00000001u>);
