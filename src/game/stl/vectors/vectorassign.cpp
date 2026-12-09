#include "game/containers/word_vector.h"
#include "core/hook.h"

namespace nfs::stl {
Vector* NFS_THISCALL AssignVector_712040(Vector* self, const Vector* right) {
    if (self == nullptr) __builtin_trap();
    return self->AssignFrom(right);
}
}  // namespace nfs::stl

NFS_BIND_CODE(0x00712040, nfs::stl::AssignVector_712040);
NFS_DIAGNOSTIC_CODE(0x00712040, nfs::stl::AssignVector_712040);
