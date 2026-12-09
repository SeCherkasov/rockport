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
void* NFS_THISCALL ConstructOptionScrollScreen_5615f0(void* self, void* first);
}  // namespace nfs::frontend


namespace nfs::frontend {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00563B20, 101 bytes. Factory of the lobby-room screen: the byte
// 0x0091CA71 cleared, 0x26C bytes (0x00652AD0) constructed by 0x005615F0
// with the argument, or null. Cdecl, `ret`.
using Create563b20CtorFn = void* NFS_THISCALL(void* self, void* data);

void* Create_563b20(void* data) {
    Global<unsigned char>(NFS_AT(bss_0091CA71)) = 0;
    void* const screen = ::nfs::memory::runtime::Allocate(0x26c);
    if (screen == nullptr) {
        return nullptr;
    }
    return ::nfs::Named<Create563b20CtorFn>(&::nfs::frontend::ConstructOptionScrollScreen_5615f0)(screen, data);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00563b20, nfs::frontend::Create_563b20);
NFS_DIAGNOSTIC_CODE(0x00563b20, nfs::frontend::Create_563b20);
