#include "game/runtime/locale/locale_resolution.h"
#include "game/runtime/locale/resolution_state.h"
#include "platform/imports.h"

namespace nfs::runtime {
namespace {
using DefaultLocaleFn = unsigned NFS_STDCALL();
}
void LocaleResolution::UseUserDefault() {
    auto& state = LocaleNameResolutionState();
    state.flags = state.flags | 0x104u;
    auto* const getDefault = *reinterpret_cast<DefaultLocaleFn* volatile*>(NFS_IMPORT_AT(GetUserDefaultLCID));
    state.country = getDefault();
    // The published country slot is reread after the callback and the store.
    state.language = state.country;
}
} // namespace nfs::runtime
