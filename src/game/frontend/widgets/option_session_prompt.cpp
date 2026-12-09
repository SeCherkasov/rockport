#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { void* NFS_THISCALL FirstPayload_586d90(void*); }
namespace nfs::sweep22 {
void* NFS_THISCALL FindOwnerOfName_586950(void*, const char*);
}
namespace nfs::sweep13 { void* GetSingleton_79bac0(); }
namespace nfs::str { int Compare(const char*, const char*); }

namespace nfs::frontend {
namespace {
template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}
void* Settings() { return Global<void*>(NFS_AT(bss_0091CF90)); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
using FindSession = void* NFS_THISCALL(void*, void*);
using EmitPrompt = void*(void*, const char*, int, unsigned, unsigned, int,
                         unsigned, int, int, unsigned);
} // namespace

bool OptionScrollScreen::ResolveSessionForPrompt(void*& session) {
    if (FirstPayload_586d90(&scrollRegion) == nullptr) {
        return false;
    }
    // The second selected-text lookup observes the first callback.
    void* const owner = ::nfs::sweep22::FindOwnerOfName_586950(
        &scrollRegion, static_cast<const char*>(FirstPayload_586d90(&scrollRegion)));
    if (At<int>(owner, 0x18) < 0) {
        return false;
    }
    session = CodeAt<FindSession>(0x00796280u)(
        ::nfs::sweep13::GetSingleton_79bac0(),
        static_cast<unsigned char*>(owner) + 0x1c);
    return true;
}

void OptionScrollScreen::QueueUnavailableSessionPrompt() {
    const unsigned text = ::nfs::frontend::FindOrFallback(0x4b5c9721u);
    field_1b4 = 0x417b2601u;
    field_1b8 = 0x0b1fb0b6u;
    field_1bc = 0x0b1fb0b6u;
    field_1c0 = text;
    At<unsigned char>(this, 0x1b0) = 1;
}

void OptionScrollScreen::CaptureSessionPromptMode(void* session) {
    if ((At<unsigned>(session, 0xc) & 0x200u) != 0) {
        At<unsigned char>(Settings(), 0x141) = 1;
    } else {
        At<unsigned char>(Settings(), 0x141) = 0;
        Global<unsigned>(NFS_AT(bss_0091CA74)) = 0;
        field_1a8 = At<unsigned char>(Settings(), 0x175);
    }
}

bool OptionScrollScreen::HasSessionPromptSelection() {
    if (FirstPayload_586d90(&scrollRegion) == nullptr) {
        return false;
    }
    // Do not reuse the first payload across the lookup callback.
    return ::nfs::str::Compare(
        static_cast<const char*>(FirstPayload_586d90(&scrollRegion)),
        Text(NFS_AT(sharedZeroSentinel))) != 0;
}

void* OptionScrollScreen::ShowSessionJoinPrompt() {
    return CodeAt<EmitPrompt>(0x00598bb0u)(
        field_10, Text(NFS_AT(sharedZeroSentinel)), 1, 0x1a294dadu,
        0x417b2601u, -1, 0x59337816u, 0, 1,
        ::nfs::frontend::FindOrFallback(0xd157c200u));
}

void OptionScrollScreen::PostSessionJoin(void* target) {
    // The target is held before the hub lookup, as in the original Post helper.
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_AT(publishedFrontendController))), 0x59337816u,
        static_cast<const char*>(static_cast<const void*>(target)), -1, 0xff);
}

// Both original entries are thiscall0 and accept native DWORD stack alignment.
void NFS_THISCALL __attribute__((force_align_arg_pointer))
OptionScrollScreen::PublishSessionJoinPrompt(OptionScrollScreen* screen) {
    if (!screen->HasSessionPromptSelection()) {
        return;
    }
    if (At<unsigned char>(Settings(), 0x141) == 1) {
        screen->field_19c = screen->ShowSessionJoinPrompt();
        return;
    }
    if (((At<unsigned>(Settings(), 0x12c) >> 6) & 1u) != 0) {
        PostSessionJoin(screen->field_10);
        return;
    }
    screen->ShowSessionJoinPrompt();
}

void NFS_THISCALL __attribute__((force_align_arg_pointer))
OptionScrollScreen::RefreshSessionJoinPrompt(OptionScrollScreen* screen) {
    void* session;
    if (!screen->ResolveSessionForPrompt(session)) {
        return;
    }
    if (session == nullptr) {
        screen->QueueUnavailableSessionPrompt();
        return;
    }
    screen->CaptureSessionPromptMode(session);
    PublishSessionJoinPrompt(screen);
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x00521fe0, nfs::frontend::OptionScrollScreen::PublishSessionJoinPrompt);
NFS_DIAGNOSTIC_CODE(0x00521fe0, nfs::frontend::OptionScrollScreen::PublishSessionJoinPrompt);
NFS_BIND_CODE(0x00522470, nfs::frontend::OptionScrollScreen::RefreshSessionJoinPrompt);
NFS_DIAGNOSTIC_CODE(0x00522470, nfs::frontend::OptionScrollScreen::RefreshSessionJoinPrompt);
