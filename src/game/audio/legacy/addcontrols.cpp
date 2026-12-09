#include "game/audio/legacy/cstate_base.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// AddControls, zEAXSound2.obj.

namespace nfs::audio {

// 0x004F2C20, 49 bytes. Add a control (0x004EB8E0, thiscall, `ret 0x4`)
// for every bit set in the mask, lowest first. thiscall, `ret 0x4`.
void NFS_THISCALL AddControls_4f2c20(void* self, unsigned mask) {
    for (unsigned bit = 0; bit < 0x20u; ++bit) {
        if ((mask & (1u << bit)) != 0u) {
            CSTATE_Base::AddControl(static_cast<CSTATE_Base*>(self), static_cast<int>(bit));
        }
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f2c20, nfs::audio::AddControls_4f2c20);
NFS_DIAGNOSTIC_CODE(0x004f2c20, nfs::audio::AddControls_4f2c20);
