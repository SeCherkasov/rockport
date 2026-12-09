#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape2 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// three words from [ecx+Base] out through the pointer argument
template <unsigned Base>
void* NFS_THISCALL CopyThreeSaved(void* self, void* out) {
    At<unsigned>(out, 0) = At<unsigned>(self, Base);
    At<unsigned>(out, 4) = At<unsigned>(self, Base + 4u);
    At<unsigned>(out, 8) = At<unsigned>(self, Base + 8u);
    return out;
}

}  // namespace nfs::shape2

namespace {

NFS_BIND_CODE(0x00432570, nfs::shape2::CopyThreeSaved<0x14u>);
NFS_DIAGNOSTIC_CODE(0x00432570, nfs::shape2::CopyThreeSaved<0x14u>);

}  // namespace
