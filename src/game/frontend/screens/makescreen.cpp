#include "core/field.h"
#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void* self, void* argument);
}  // namespace nfs::frontend


// MakeScreen, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00591B50, 85 bytes. Makes a screen: a 0x2C-byte block from 0x00652AD0
// built by the base screen 0x00586290 (thiscall, `ret 0x4`) with the
// argument and given vtable 0x008A0ED8. The EH frame only unwinds. cdecl,
// bare `ret`, answers the screen or null.
using Base591b50Fn = void* NFS_THISCALL(void* self, void* argument);

void* MakeScreen_591b50(void* argument) {
    void* const screen = ::nfs::memory::runtime::Allocate(0x2cu);
    if (screen == nullptr) {
        return nullptr;
    }
    ::nfs::Named<Base591b50Fn>(&::nfs::frontend::ConstructBaseScreen_586290)(screen, argument);
    At<unsigned>(screen, 0x0) = NFS_AT(rdata_008A0ECC, 0xc);
    return screen;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00591b50, nfs::frontend::MakeScreen_591b50);
NFS_DIAGNOSTIC_CODE(0x00591b50, nfs::frontend::MakeScreen_591b50);
