#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// three fields out through the pointer argument, which stays in eax
template <unsigned F1, unsigned F2, unsigned F3>
void* NFS_THISCALL CopyThreeOut(void* self, void* out) {
    At<unsigned>(out, 0) = At<unsigned>(self, F1);
    At<unsigned>(out, 4) = At<unsigned>(self, F2);
    At<unsigned>(out, 8) = At<unsigned>(self, F3);
    return out;
}

}  // namespace nfs::shape

namespace {

NFS_BIND_CODE(0x00651940, nfs::shape::CopyThreeOut<0x8u, 0x34u, 0x60u>);
NFS_DIAGNOSTIC_CODE(0x00651940, nfs::shape::CopyThreeOut<0x8u, 0x34u, 0x60u>);

}  // namespace
