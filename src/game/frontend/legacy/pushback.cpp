#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// PushBack, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005AB340, 77 bytes. vector<word>::push_back: with room left (begin at
// +0x4 set and the size below the capacity, both in words) the value is
// stored at the end (+0x8) and the end moved on; otherwise _Insert_n
// (0x005AAC30, thiscall, `ret 0xc`) puts one copy at the end. thiscall,
// `ret 0x4`.
using InsertN5ab340Fn = void NFS_THISCALL(void* self, unsigned* where,
                                          unsigned count,
                                          const unsigned* value);

void NFS_THISCALL PushBack_5ab340(void* self, const unsigned* value) {
    unsigned* const begin = At<unsigned*>(self, 0x4);
    const unsigned size =
        begin == nullptr
            ? 0u
            : static_cast<unsigned>(At<unsigned*>(self, 0x8) - begin);
    if (begin != nullptr &&
        size < static_cast<unsigned>(At<unsigned*>(self, 0xc) - begin)) {
        unsigned* const end = At<unsigned*>(self, 0x8);
        *end = *value;
        At<unsigned*>(self, 0x8) = end + 1;
        return;
    }
    ::nfs::CodeAt<InsertN5ab340Fn>(0x005aac30u)(
        self, At<unsigned*>(self, 0x8), 1u, value);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005ab340, nfs::frontend::PushBack_5ab340);
NFS_DIAGNOSTIC_CODE(0x005ab340, nfs::frontend::PushBack_5ab340);
