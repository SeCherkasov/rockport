#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape4 {

// As above, but the object is the fourth argument rather than the first, and
// the first is not passed on at all.
template <unsigned Target>
unsigned CallAsMethodFourth(void*, void* b, void* c, void* self) {
    return CodeAt<unsigned NFS_THISCALL(void*, void*, void*)>(Target)(
        self, b, c);
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x0078f4d0, nfs::shape4::CallAsMethodFourth<0x78c6c0u>);
NFS_DIAGNOSTIC_CODE(0x0078f4d0, nfs::shape4::CallAsMethodFourth<0x78c6c0u>);

}  // namespace
