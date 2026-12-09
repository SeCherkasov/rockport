#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape19 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

template <unsigned Field, void (*Target)(void*)>
void NFS_THISCALL ReleaseFieldAt(void* self) {
    Target(At<void*>(self, Field));
}

}  // namespace nfs::shape19

namespace {

NFS_BIND_CODE(0x00463da0, nfs::shape19::ReleaseFieldAt<0x8u, &nfs::memory::runtime::Release>);
NFS_DIAGNOSTIC_CODE(0x00463da0, nfs::shape19::ReleaseFieldAt<0x8u, &nfs::memory::runtime::Release>);

}  // namespace
