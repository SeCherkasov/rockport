#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape11 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// What the field holds is let go and the field is emptied.
template <unsigned Field, unsigned Target>
void NFS_THISCALL FreeFieldAndClear(void* self) {
    CodeAt<void(void*)>(Target)(At<void*>(self, Field));
    At<unsigned>(self, Field) = 0u;
}

}  // namespace nfs::shape11

namespace {

NFS_BIND_CODE(0x0078dfd0, nfs::shape11::FreeFieldAndClear<0x73cu, 0x56c6e0u>);
NFS_DIAGNOSTIC_CODE(0x0078dfd0, nfs::shape11::FreeFieldAndClear<0x73cu, 0x56c6e0u>);
NFS_BIND_CODE(0x0078dff0, nfs::shape11::FreeFieldAndClear<0x73cu, 0x56c6e0u>);
NFS_DIAGNOSTIC_CODE(0x0078dff0, nfs::shape11::FreeFieldAndClear<0x73cu, 0x56c6e0u>);

}  // namespace
