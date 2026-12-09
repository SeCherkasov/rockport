#include "game/video/playback/movie_playback_state.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/movie_screen_transition.h"
#include "game/frontend/screens/feanytutorialscreen.h"
#include "game/frontend/screens/ingameanytutorialscreen.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL StepTimedEntries_54f350(void*, unsigned);
namespace {
void* ScreenStack() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
}
bool IsDone(unsigned message) {
    return message == 0x406415e3u || message == 0xb5af2461u;
}
}
void FEAnyTutorialScreen::HandleMessage(unsigned message) {
    auto* const view = &subtitles;
    StepTimedEntries_54f350(view, message);
    if (!IsDone(message)) {
        if (message == 0xc3960eb9u)
            ::nfs::frontend::ScreenPackageStack::PopAs<void NFS_THISCALL(void*, unsigned)>(ScreenStack(), 1);
        return;
    }
    ::nfs::frontend::ScreenPackageStack::PopAs<void NFS_THISCALL(void*, unsigned)>(ScreenStack(), 1);
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(ScreenStack()), 0xc3960eb9u,
        reinterpret_cast<const char*>(NFS_AT(data_008F37D0)), -1, 0xff);
    void* const owner = *reinterpret_cast<::nfs::video::MoviePlayer* volatile*>(NFS_ADDR(::nfs::video::MoviePlayback().player));
    if (owner == nullptr) return;
    *reinterpret_cast<volatile unsigned char*>(reinterpret_cast<unsigned char*>(view) + 0x1d) =
        *reinterpret_cast<volatile unsigned char*>(static_cast<unsigned char*>(owner) + 0x129) != 0;
    void* const block = static_cast<volatile SubTitler*>(view)->field_4;
    if (block != nullptr) {
        CodeAt<void(void*)>(0x004655f0u)(block);
        static_cast<volatile SubTitler*>(view)->field_4 = nullptr;
    }
}
void InGameAnyTutorialScreen::HandleMessage(unsigned message) {
    auto* const view = &subtitles;
    StepTimedEntries_54f350(view, message);
    if (IsDone(message)) {
        MovieScreenTransition::CompleteAndNotify();
        StepTimedEntries_54f350(view, 0xc3960eb9u);
    } else if (message == 0xc3960eb9u) {
        MovieScreenTransition::CompleteAndNotify();
    }
}
}  // namespace nfs::frontend
