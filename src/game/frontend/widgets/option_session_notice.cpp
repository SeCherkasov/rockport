#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned FindOrFallback(unsigned key);

namespace {
template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}
inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}
inline void* Settings() { return Global<void*>(NFS_AT(bss_0091CF90)); }
using Emit6Fn = void*(void*, const char*, int, unsigned, unsigned, unsigned);
using Emit7Fn = void*(void*, const char*, int, unsigned, int, int, unsigned);
}  // namespace

// 0x005373E0, void thiscall0: latch only after all guards, before publishing
// the retained dialog. A callback may change fields not yet consumed.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL OptionScrollScreen::AnnounceSessionNotice(OptionScrollScreen* screen) {
    if (screen->field_195 != 0) {
        return;
    }
    if (At<unsigned>(Settings(), 0x19c) != 2u) {
        return;
    }
    if (OptionScrollScreen::StartSessionSearch(screen) >= 0) {
        return;
    }
    void* const package = screen->field_10;
    screen->field_195 = 1;
    screen->field_19c = ::nfs::CodeAt<Emit6Fn>(0x00598a30u)(
        package, Text(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u, 0x911ab364u,
        ::nfs::frontend::FindOrFallback(0x8173fc6bu));
}

// 0x00537500, void thiscall0: dismiss first, then clear the handle and read
// the current package for the withdrawal publication. The latch is not reset.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL OptionScrollScreen::WithdrawSessionNotice(OptionScrollScreen* screen) {
    if (OptionScrollScreen::StartSessionSearch(screen) >= 0) {
        return;
    }
    if (screen->field_19c != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(screen->field_19c);
    }
    screen->field_19c = nullptr;
    ::nfs::CodeAt<Emit7Fn>(0x00598970u)(
        screen->field_10, Text(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u, -1, -1,
        ::nfs::frontend::FindOrFallback(0x8173fc6bu));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005373e0, nfs::frontend::OptionScrollScreen::AnnounceSessionNotice);
NFS_DIAGNOSTIC_CODE(0x005373e0, nfs::frontend::OptionScrollScreen::AnnounceSessionNotice);
NFS_BIND_CODE(0x00537500, nfs::frontend::OptionScrollScreen::WithdrawSessionNotice);
NFS_DIAGNOSTIC_CODE(0x00537500, nfs::frontend::OptionScrollScreen::WithdrawSessionNotice);
