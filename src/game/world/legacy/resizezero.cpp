#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// ResizeZero, zWorld2.obj.

namespace nfs::world {
namespace {
// Ten words: the element of the forty-byte vectors below.
struct Words10_7808c0 {
    unsigned word[10];
};

}  // namespace

// 0x00781F70, 107 bytes. resize(n) of the forty-byte vector with an
// all-zero filler: the original zeroes ten words of its frame and passes
// them by value to 0x007808C0. Thiscall, `ret 0x4`.
void NFS_THISCALL ResizeZero_781f70(void* self, unsigned wanted) {
    using ResizeFn = void NFS_THISCALL(void* self, unsigned wanted,
                                       Words10_7808c0 value);
    Words10_7808c0 zero;
    for (unsigned& word : zero.word) {
        word = 0u;
    }
    ::nfs::CodeAt<ResizeFn>(0x007808c0u)(self, wanted, zero);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00781f70, nfs::world::ResizeZero_781f70);
NFS_DIAGNOSTIC_CODE(0x00781f70, nfs::world::ResizeZero_781f70);
