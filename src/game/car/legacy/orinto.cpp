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

// mov edx,[ecx+Off] / or edx,[esp+4] / mov [ecx+Off],edx / ret 4
template <unsigned Off>
void NFS_THISCALL OrInto(void* self, unsigned bits) {
    At<unsigned>(self, Off) |= bits;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00669360, nfs::leaf::OrInto<0x9cu>);
NFS_DIAGNOSTIC_CODE(0x00669360, nfs::leaf::OrInto<0x9cu>);
