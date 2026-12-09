#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/eastereggs.h"

namespace nfs::sweep23 {

// 0x006530B0. Clear the flag byte of every 0x34-byte record whose +0x28 names
// the given key. Key zero is not looked for.
void NFS_THISCALL EasterEggs_ClearGroup(void* self, unsigned key) {
    auto* const easterEggs = static_cast<::nfs::frontend::EasterEggs*>(self);
    if (key == 0) {
        return;
    }
    for (unsigned index = 0; index < easterEggs->codeCount; ++index) {
        volatile auto& code = easterEggs->codes[index];
        if (code.group == key) {
            code.active = 0;
        }
    }
}

}  // namespace nfs::sweep23

NFS_BIND_CODE(0x006530b0, nfs::sweep23::EasterEggs_ClearGroup);
NFS_DIAGNOSTIC_CODE(0x006530b0, nfs::sweep23::EasterEggs_ClearGroup);
