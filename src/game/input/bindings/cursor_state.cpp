#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/input/bindings/cursor_state.h"
#include "game/input/replay/session.h"
#include "game/runtime/exit_registry.h"

#include <bit>

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widescreen.h"
#include "game/input/controller.h"
#include "platform/window.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace cursor_state_data {
constinit CursorState state{};
}

namespace {

// Only the benchmark stream carries the published mouse snapshot. Sampling
// the host pointer during replay would otherwise change frontend hit tests.
__attribute__((noinline, cold)) void BenchCursorSnapshot(CursorState& cursor) {
    auto& session = replay::CurrentSession();
    auto* bytes = reinterpret_cast<unsigned char*>(&cursor);
    for (unsigned offset = offsetof(CursorState, x);
         offset < offsetof(CursorState, reserved); ++offset) {
        bytes[offset] = static_cast<unsigned char>(session.Exchange(bytes[offset], 8, 1));
    }
}

using AliasHalf = unsigned short __attribute__((may_alias));

template<class T>
volatile T& ReadGlobal(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

__attribute__((naked, noipa)) unsigned char ReadFirstCursorButton() {
    asm volatile("movb %0, %%al\n\tret"
        :: "m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091F1D4))) : "eax");
}

__attribute__((naked, noipa)) unsigned char ReadSecondCursorButton() {
    asm volatile("movb %0, %%al\n\tret"
        :: "m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091F1DC))) : "eax");
}

__attribute__((naked, noipa)) unsigned char ReadThirdCursorButton() {
    asm volatile("movb %0, %%al\n\tret"
        :: "m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091F14C))) : "eax");
}

int Difference(int first, int second) {
    return std::bit_cast<int>(static_cast<unsigned>(first) -
                              static_cast<unsigned>(second));
}

// Keep the existing port's representable truncation policy. Exceptional _ftol
// inputs remain outside this conversion contract.
int TruncateToInt(long double value) {
    return static_cast<int>(static_cast<long long>(value));
}

void ClearButton(CursorButtonState& button) {
    const unsigned address = reinterpret_cast<unsigned>(&button);
    *reinterpret_cast<volatile AliasHalf*>(address) = 0u;
    *reinterpret_cast<volatile unsigned char*>(address + 2u) = 0u;
}

void TrackButton(volatile CursorButtonState& button, unsigned char current,
                 bool publishHeldBeforeRelease) {
    const unsigned char previous = button.held;
    button.pressed = static_cast<unsigned char>((previous == 0u) & current);
    if (publishHeldBeforeRelease) {
        button.held = current;
        button.released = static_cast<unsigned char>((current == 0u) & previous);
    } else {
        button.released = static_cast<unsigned char>((current == 0u) & previous);
        button.held = current;
    }
}

}  // namespace

int CursorState::InitializeGlobal() {
    Global().SamplePosition();
    Global().SamplePosition();
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(CodeAddress<void (*)()>(0x0088ea00u));
}

void CursorState::Initialize() {
    static_cast<volatile CursorState*>(this)->unk_00 = 0u;
    ClearButton(buttons[0]);
    ClearButton(buttons[1]);
    ClearButton(buttons[2]);
    SamplePosition();
    SamplePosition();
}

void CursorState::SamplePosition() {
    auto* const fields = static_cast<volatile CursorState*>(this);
    const int oldX = fields->x;
    const int oldY = fields->y;
    fields->previousX = oldX;
    fields->previousY = oldY;

    int window[4] = {0, 0, 0, 0};
    platform::window::OuterRect(ReadGlobal<void*>(NFS_AT(bss_00982BF4)), window);
    int cursor[2] = {0, 0};
    platform::window::PointerPosition(cursor);
    int client[4] = {0, 0, 0, 0};
    platform::window::ClientRect(ReadGlobal<void*>(NFS_AT(bss_00982BF4)), client);

    const int height = Difference(client[3], client[1]);
    const int width = Difference(client[2], client[0]);
    const int drop = ReadGlobal<int>(NFS_AT(bss_00982BF0)) != 0 ? 0x18 : 0;
    if (height != 0) {
        fields->y = TruncateToInt(
            static_cast<long double>(Difference(cursor[1], window[1])) *
                ReadGlobal<const float>(NFS_AT(sharedFloat480)) / height - drop);
    } else {
        fields->y = 0;
    }
    if (width != 0) {
        fields->x = TruncateToInt(
            static_cast<long double>(Difference(cursor[0], window[0])) *
            (2.0L * frontend::widescreen::HudHalfWidth()) / width);
    } else {
        fields->x = 0;
    }

    const int priorX = fields->previousX;
    const int currentX = fields->x;
    const int priorY = fields->previousY;
    const int currentY = fields->y;
    fields->deltaX = Difference(currentX, priorX);
    fields->deltaY = Difference(currentY, priorY);
}

void CursorState::SampleFrame() {
    if (replay::BenchFrontendV2Enabled() && replay::CurrentSession().IsPlaying()) {
        BenchCursorSnapshot(*this);
        return;
    }
    SamplePosition();
    if (!controller::MousePointerEnabled()) {
        ClearInput();
        if (replay::BenchFrontendV2Enabled()) BenchCursorSnapshot(*this);
        return;
    }
    auto* const fields = static_cast<volatile CursorState*>(this);
    fields->wheel = std::bit_cast<int>(ReadGlobal<unsigned>(NFS_AT(bss_0091F148)));
    TrackButton(fields->buttons[0], ReadFirstCursorButton(), false);
    TrackButton(fields->buttons[1], ReadSecondCursorButton(), false);
    TrackButton(fields->buttons[2], ReadThirdCursorButton(), true);
    if (replay::BenchFrontendV2Enabled()) BenchCursorSnapshot(*this);
}

void CursorState::ClearInput() {
    auto* const fields = static_cast<volatile CursorState*>(this);
    fields->deltaX = 0;
    fields->deltaY = 0;
    fields->wheel = 0;
    for (auto& button : buttons) {
        ClearButton(button);
    }
}

bool CursorState::HasChanges() const {
    if (!controller::MousePointerEnabled()) return false;
    const auto* const fields = static_cast<const volatile CursorState*>(this);
    const bool first = fields->buttons[0].pressed != 0u ||
                       fields->buttons[0].released != 0u;
    const bool second = fields->buttons[1].pressed != 0u ||
                        fields->buttons[1].released != 0u;
    const bool third = fields->buttons[2].pressed != 0u ||
                       fields->buttons[2].released != 0u;
    if (first) return true;
    if (second) return true;
    if (fields->wheel != 0) return true;
    if (third) return true;
    if (fields->deltaX != 0) return true;
    if (fields->deltaY != 0) return true;
    return false;
}

}  // namespace nfs::input

NFS_BIND_CODE(0x00628cd0, nfs::input::ReadFirstCursorButton);
NFS_DIAGNOSTIC_CODE(0x00628cd0, nfs::input::ReadFirstCursorButton);

NFS_BIND_CODE(0x00628ce0, nfs::input::ReadSecondCursorButton);
NFS_DIAGNOSTIC_CODE(0x00628ce0, nfs::input::ReadSecondCursorButton);

NFS_BIND_CODE(0x00628cf0, nfs::input::ReadThirdCursorButton);
NFS_DIAGNOSTIC_CODE(0x00628cf0, nfs::input::ReadThirdCursorButton);
