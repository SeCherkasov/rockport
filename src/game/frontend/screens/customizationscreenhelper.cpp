#include "game/frontend/language/language_services.h"
#include "game/frontend/packages/fepackage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/customizationscreenhelper.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// CustomizationScreenHelper, unassigned_03.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00525220 -- FEngSetLanguageHash, cdecl, three words; 0x00524920 --
// FEngSetScript, cdecl, four words.

// 0x007A69F0, 74 bytes. CustomizationScreenHelper::SetUnlockOverlayState:
// the flag goes to +0xC; when set, the text hash (second word) goes on
// object 0xA6298E25 and the script is 0x5079C8F8, otherwise 0x033113AC;
// the script runs on object 0xEBC3E6B7 of the package at +0x4 with 1.
// Thiscall, `ret 0x8`.
void NFS_THISCALL SetUnlockOverlay_7a69f0(void* self, unsigned char shown,
                                          unsigned hash) {
    auto* const customizationscreenhelper = static_cast<CustomizationScreenHelper*>(self);
    customizationscreenhelper->field_c = shown;
    unsigned script = 0x5079C8F8u;
    if (shown != 0) {
        ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x4),
                                                   0xA6298E25u, hash);
    } else {
        script = 0x033113ACu;
    }
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, 0x4)), 0xEBC3E6B7u, script, 1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a69f0, nfs::frontend::SetUnlockOverlay_7a69f0);
NFS_DIAGNOSTIC_CODE(0x007a69f0, nfs::frontend::SetUnlockOverlay_7a69f0);
