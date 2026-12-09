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

// mov eax,ecx / three constants into three fields / ret
template <unsigned V0, unsigned O1, unsigned V1, unsigned O2, unsigned V2>
void* NFS_THISCALL InitThree(void* self) {
    At<unsigned>(self, 0) = V0;
    At<unsigned>(self, O1) = V1;
    At<unsigned>(self, O2) = V2;
    return self;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x005ad890, nfs::leaf::InitThree<0x00000000u, 0x4u, 0xffffffffu, 0x8u, 0x00000000u>);
NFS_DIAGNOSTIC_CODE(0x005ad890, nfs::leaf::InitThree<0x00000000u, 0x4u, 0xffffffffu, 0x8u, 0x00000000u>);
