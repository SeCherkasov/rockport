#include "game/anim/initialization.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name,
                         unsigned flags);
}  // namespace nfs::memory

namespace nfs::anim {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

void InitAnimCtrls() {
    NFS_OBJ(data_0090D9DC, .field_00) = memory::OpenNamedPool_4662e0(
        0x80u, 0x40u, reinterpret_cast<const char*>(NFS_AT(rdata_008933E8)), 0u);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00445c10, nfs::anim::InitAnimCtrls);
NFS_DIAGNOSTIC_CODE(0x00445c10, nfs::anim::InitAnimCtrls);
