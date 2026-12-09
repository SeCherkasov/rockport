#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// ApplyInPlace, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005B3990, 54 bytes. In-place form of 0x005AD0F0 (thiscall, `ret 0x8`,
// answers its out block): the four words it produces from this block and
// the argument go to a local first and are then copied over this block,
// which is answered. thiscall, `ret 0x4`.
using Make5b3990Fn = unsigned* NFS_THISCALL(void* self, unsigned* out,
                                            const void* other);

void* NFS_THISCALL ApplyInPlace_5b3990(void* self, const void* other) {
    unsigned local[4];
    const unsigned* const made =
        ::nfs::CodeAt<Make5b3990Fn>(0x005ad0f0u)(self, local, other);
    At<unsigned>(self, 0x0) = made[0];
    At<unsigned>(self, 0x4) = made[1];
    At<unsigned>(self, 0x8) = made[2];
    At<unsigned>(self, 0xc) = made[3];
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b3990, nfs::frontend::ApplyInPlace_5b3990);
NFS_DIAGNOSTIC_CODE(0x005b3990, nfs::frontend::ApplyInPlace_5b3990);
