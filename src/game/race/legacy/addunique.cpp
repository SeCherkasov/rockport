#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// AddUnique, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005F3480, vector<unsigned>::push_back: thiscall, `ret 0x4`.
using Push5f62b0Fn = void NFS_THISCALL(void* vector, const unsigned* value);

// 0x005F62B0, 53 bytes. Appends `value` to the vector at +0x7C (items
// [+0x80, +0x84)) unless it is already there. Thiscall, `ret 0x4`.
void NFS_THISCALL AddUnique_5f62b0(void* self, unsigned value) {
    unsigned* at = At<unsigned*>(self, 0x80u);
    unsigned* const end = At<unsigned*>(self, 0x84u);
    while (at != end && *at != value) {
        ++at;
    }
    if (at == end) {
        ::nfs::CodeAt<Push5f62b0Fn>(0x005f3480u)(
            static_cast<unsigned char*>(self) + 0x7c, &value);
    }
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005f62b0, nfs::race::AddUnique_5f62b0);
NFS_DIAGNOSTIC_CODE(0x005f62b0, nfs::race::AddUnique_5f62b0);
