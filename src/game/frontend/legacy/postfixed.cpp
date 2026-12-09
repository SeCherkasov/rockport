#include "game/frontend/language/language_services.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// PostFixed, zFe.obj.

namespace nfs::sweep48 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Not yet ours. The `ret` operand of each is written beside it; that operand
// is what fixes the convention, and `make abi` re-checks every one.
// 0x00525220 takes exactly three arguments; 0x005252D0 is the printf-shaped
// twin of it -- 0x00541830 calls the latter once with three arguments and
// once with four under one `add esp,0x10`, which is what proves it variadic.
using PostValueFn = void(void* owner, unsigned key, unsigned value);      // ret

}  // namespace

// ---------------------------------------------------------------------
// 0x00542050 -- post one fixed value under one fixed key.
// ---------------------------------------------------------------------
void NFS_THISCALL PostFixed_542050(void* self) {
    ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10),
                                               0x7326e44cu, 0xb90429eau);
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x00542050, nfs::sweep48::PostFixed_542050);
NFS_DIAGNOSTIC_CODE(0x00542050, nfs::sweep48::PostFixed_542050);
