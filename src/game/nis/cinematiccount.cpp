#include "core/hook.h"
#include "core/original_data/shared/scene_visibility_override.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// This comparison entry takes one scene visibility override credit.

namespace nfs::nis {

// 0x004683A0, 7 bytes. `inc dword [0x009A3A70]`. Cdecl, `ret`.
void RaiseCount_4683a0() {
    ++::nfs::SceneVisibilityOverrideCount();
}

}  // namespace nfs::nis

NFS_BIND_CODE(0x004683a0, nfs::nis::RaiseCount_4683a0);
NFS_DIAGNOSTIC_CODE(0x004683a0, nfs::nis::RaiseCount_4683a0);
