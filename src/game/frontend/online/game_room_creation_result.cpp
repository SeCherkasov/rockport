#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/game_room_screen.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Push_56e300(void* state, void* value);

// The failed response chooses both the localized text and the two option words.
// Publish the pending byte after all four dialog words, as at 0x00522CF0.
void OnlineGameRoomScreen::PublishRoomCreationFailure(unsigned responseKey) {
    unsigned word;
    unsigned text;
    if (responseKey == 0x696e7670u) {
        text = ::nfs::frontend::FindOrFallback(0xf2aab6b5u);
        word = 0xd828e52cu;
    } else {
        text = ::nfs::frontend::FindOrFallback(0x3f920248u);
        word = 0x2c0e485au;
    }
    launchError.button = 0x417b2601u;
    launchError.first = __builtin_bit_cast(int, word);
    launchError.second = __builtin_bit_cast(int, word);
    launchError.text = text;
    launchErrorPending = 1;
}

// Native cdecl2/void callback. Its callers may supply four-byte stack alignment.
__attribute__((force_align_arg_pointer))
void OnlineGameRoomScreen::HandleRoomCreationResult(void* record, void* context) {
    auto* const screen = static_cast<OnlineGameRoomScreen*>(context);
    // This store precedes the response read even when record aliases the screen.
    screen->unk_11a2 = 1;
    const unsigned responseKey = *reinterpret_cast<const unsigned*>(
        static_cast<const unsigned char*>(record) + 0xc);
    if (responseKey == 0) {
        void* const hub = *reinterpret_cast<void**>(NFS_AT_INT(publishedFrontendController));
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(hub), 0xeced0b24u, screen->base.packageName, -1,
            0xff);
    } else {
        screen->PublishRoomCreationFailure(responseKey);
    }
    // Posting or localization can replace settings; borrow the fresh state here.
    void* const settings = *reinterpret_cast<void**>(NFS_AT_INT(bss_0091CF90));
    Push_56e300(static_cast<unsigned char*>(settings) + 0x134,
                reinterpret_cast<void*>(2u));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00522cf0, nfs::frontend::OnlineGameRoomScreen::HandleRoomCreationResult);
NFS_DIAGNOSTIC_CODE(0x00522cf0, nfs::frontend::OnlineGameRoomScreen::HandleRoomCreationResult);
