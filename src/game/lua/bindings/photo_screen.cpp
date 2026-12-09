#include "game/frontend/engine/frontend_presentation_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/lua/bindings/photo_screen.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::frontend {
unsigned BitOfIndex_573020(unsigned);
}
namespace nfs::lua {
namespace {
using RawWord = unsigned __attribute__((may_alias));

struct __attribute__((may_alias)) Session {
    unsigned char unk_00[12];
    volatile signed char controller;
};
static_assert(offsetof(Session, controller) == 12);
Session* CurrentSession() {
    return *reinterpret_cast<Session* volatile*>(NFS_AT(bss_0091CF90));
}
volatile unsigned char& PhotoActive() {
    return *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CF41));
}
volatile RawWord& PhotoReward() {
    return *reinterpret_cast<volatile RawWord*>(&::nfs::frontend::PhotoTrapBounty());
}
volatile float& PhotoSpeed() {
    return ::nfs::frontend::PhotoTrapSpeed();
}
} // namespace

void ScriptPhotoScreen::Queue(unsigned mode, unsigned controller) {
    const unsigned players = frontend::BitOfIndex_573020(controller);
    // The screen engine is read only after the controller-mask query returns.
    void* const engine = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    ::nfs::frontend::ScreenPackageStack::Push(engine,
        reinterpret_cast<unsigned char*>(NFS_AT(rdata_00897420)),
        reinterpret_cast<void*>(mode), reinterpret_cast<void*>(players), 1);
}

void ScriptPhotoScreen::OpenPhoto() {
    Session* const session = CurrentSession();
    PhotoActive() = 1;
    const unsigned controller = static_cast<unsigned>(static_cast<int>(session->controller));
    Queue(1, controller);
}

void ScriptPhotoScreen::ShowSpeedTrap(float speed, unsigned reward) {
    long double scaled;
    // Native605730..605738 consumes both input words before multiplying.
    // Keep that product wide until the ordered F32 screen publication below.
    asm volatile("flds %[speed]\n\tfmuls %[factor]"
        : "=t"(scaled), "+r"(reward)
        : [speed] "m"(speed),
          [factor] "m"(*reinterpret_cast<const volatile float*>(NFS_AT(rdata_008A0294)))
        : "memory");
    Session* const session = CurrentSession();
    PhotoReward() = reward;
    PhotoActive() = 1;
    PhotoSpeed() = scaled;
    const unsigned controller = static_cast<unsigned>(static_cast<int>(session->controller));
    Queue(2, controller);
}
} // namespace nfs::lua
