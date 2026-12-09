#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape20 {

template <unsigned Field, unsigned Target>
void NFS_THISCALL TailAtFieldOne(void* self, void* value) {
    CodeAt<void NFS_THISCALL(void*, void*)>(Target)(
        static_cast<unsigned char*>(self) + Field, value);
}

}  // namespace nfs::shape20

namespace {

NFS_BIND_CODE(0x006b7d70, nfs::shape20::TailAtFieldOne<0x50u, 0x45be30u>);
NFS_DIAGNOSTIC_CODE(0x006b7d70, nfs::shape20::TailAtFieldOne<0x50u, 0x45be30u>);

}  // namespace
