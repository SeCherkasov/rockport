#include "core/field.h"
#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// InitArray, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00652AD0: runtime heap allocation, cdecl (size), through 0x007C66D0.

// 0x005DD7B0, 38 bytes. Clears the words +0x2BC and +0x2C0 and allocates
// the 0x320-byte array stored at +0x2C4. Thiscall, bare `ret`.
void NFS_THISCALL InitArray_5dd7b0(void* self) {
    At<unsigned>(self, 0x2bcu) = 0;
    At<unsigned>(self, 0x2c0u) = 0;
    At<void*>(self, 0x2c4u) =
        ::nfs::memory::runtime::Allocate(0x320u);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005dd7b0, nfs::race::InitArray_5dd7b0);
NFS_DIAGNOSTIC_CODE(0x005dd7b0, nfs::race::InitArray_5dd7b0);
