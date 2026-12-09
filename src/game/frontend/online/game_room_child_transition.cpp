#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/game_room_screen.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep13 {
void* GetSingleton_796d30();
}

namespace nfs::frontend {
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

inline void* Hub() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline void* Settings() { return Global<void*>(NFS_AT(bss_0091CF90)); }

using ShowFn = void NFS_THISCALL(void*, const void*, int, int, int);
inline void Show(const void* screen, int a, int b, int c) {
    ScreenPackageStack::SwitchAs<ShowFn>(Hub(), screen, a, b, c);
}

using ShowWithFn = void NFS_THISCALL(void*, const void*, void*, int, int);
inline void ShowWith(const void* screen, void* owner, int a, int b) {
    ScreenPackageStack::PushAs<ShowWithFn>(Hub(), screen, owner, a, b);
}

}  // namespace

// 0x00538230: native void thiscall0. Clear the closing request before either
// package handoff; the lobby continuation remains the existing operation.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL OnlineGameRoomScreen::CompleteClosing(OnlineGameRoomScreen* screen) {
    if (screen->closing != 1) {
        return;
    }
    screen->closing = 0;
    void* const settings = Settings();
    if (At<char>(settings, 0x16c) == 0 &&
        At<unsigned>(settings, 0x13c) != 0) {
        Show(Global<void*>(NFS_AT(data_008F32B4)), 0, 0, 0);
        return;
    }
    screen->ResumeLobby();
}

// 0x00539450: native void cdecl2. Hold the selected record across the singleton
// lookup, then read fresh settings after the package callback before publishing.
__attribute__((force_align_arg_pointer))
void OnlineGameRoomScreen::HandleCarSelectionResult(void*, OnlineGameRoomScreen* screen) {
    unsigned char* const block =
        static_cast<unsigned char*>(Global<void*>(NFS_AT(bss_0091CA80)));
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*, void*, void*)>(0x007996b0u)(::nfs::sweep13::GetSingleton_796d30(), block + 0x2a,
                     block + 0x18, block + 0x1c);
    ShowWith(Text(NFS_AT(gameRoomPlayerDetailsPackageName)), nullptr, 0, 0);
    const unsigned mode = At<unsigned>(Settings(), 0x13c);
    screen->carRequestPending = 0;
    if (mode != 0) {
        screen->unk_119d = 1;
    } else {
        screen->carSelectionOpen = 1;
    }
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00538230, nfs::frontend::OnlineGameRoomScreen::CompleteClosing);
NFS_DIAGNOSTIC_CODE(0x00538230, nfs::frontend::OnlineGameRoomScreen::CompleteClosing);
NFS_BIND_CODE(0x00539450, nfs::frontend::OnlineGameRoomScreen::HandleCarSelectionResult);
NFS_DIAGNOSTIC_CODE(0x00539450, nfs::frontend::OnlineGameRoomScreen::HandleCarSelectionResult);
