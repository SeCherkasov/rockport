#include "game/input/bindings/cursor_numeric.h"
#include "game/math/calculation.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/precision_arithmetic.h"
#include <bit>

namespace nfs::input {
#if defined(__x86_64__)
namespace cursor_state_data {
constinit CursorState state{};
}

void CursorState::ClearInput() {
    auto& fields = *static_cast<volatile CursorState*>(this);
    fields.deltaX = 0; fields.deltaY = 0; fields.wheel = 0;
    for (auto& button : fields.buttons) {
        button.held = 0; button.pressed = 0; button.released = 0;
    }
}
#endif
namespace {
int Difference(int a, int b) {
    return std::bit_cast<int>(unsigned(a) - unsigned(b));
}
void Snapshot(CursorState& state, CursorReplay& replay) {
    auto* bytes = reinterpret_cast<unsigned char*>(&state);
    for (unsigned i = offsetof(CursorState, x); i < offsetof(CursorState, reserved); ++i)
        bytes[i] = static_cast<unsigned char>(replay.Exchange(bytes[i], 8, 1));
}
}

void CursorState::SamplePosition(CursorEnvironment& environment) {
    auto& fields = *static_cast<volatile CursorState*>(this);
    const int oldX = fields.x, oldY = fields.y;
    fields.previousX = oldX;
    fields.previousY = oldY;
    int window[4]{}, pointer[2]{}, client[4]{};
    environment.platform.OuterRect(environment.window, window);
    environment.platform.PointerPosition(pointer);
    environment.platform.ClientRect(environment.window, client);
    const int height = Difference(client[3], client[1]);
    const int width = Difference(client[2], client[0]);
    const int drop = environment.decorated != 0 ? 24 : 0;
    math::WithPrecision([&]<class F> {
        using W = math::Calculation;
        auto R = [](W value) { return math::RoundCalculation<F>(value); };
        fields.y = height != 0 ? math::IntegerConversion::ToInt32(
            R(R(math::IntegerFloatProduct<F>(Difference(pointer[1], window[1]), 480.0f) / W(height)) - W(drop))) : 0;
        fields.x = width != 0 ? math::IntegerConversion::ToInt32(
            R(math::IntegerFloatProduct<F>(Difference(pointer[0], window[0]), environment.coordinateWidth) / W(width))) : 0;
    });
    fields.deltaX = Difference(fields.x, fields.previousX);
    fields.deltaY = Difference(fields.y, fields.previousY);
}

void CursorState::Initialize(CursorEnvironment& environment) {
    static_cast<volatile CursorState*>(this)->unk_00 = 0;
    for (auto& button : buttons) {
        button.held = 0; button.pressed = 0; button.released = 0;
    }
    SamplePosition(environment);
    SamplePosition(environment);
}

void CursorState::SampleFrame(CursorEnvironment& environment) {
    if (environment.benchmark && environment.replay.Playing()) {
        Snapshot(*this, environment.replay);
        return;
    }
    SamplePosition(environment);
    if (!environment.pointerEnabled) {
        auto& fields = *static_cast<volatile CursorState*>(this);
        fields.deltaX = 0; fields.deltaY = 0; fields.wheel = 0;
        for (auto& button : fields.buttons) {
            button.held = 0; button.pressed = 0; button.released = 0;
        }
    } else {
        auto& fields = *static_cast<volatile CursorState*>(this);
        fields.wheel = std::bit_cast<int>(unsigned(environment.wheel));
        for (unsigned i = 0; i < 3; ++i) {
            const unsigned char current = *environment.buttons[i];
            auto& button = fields.buttons[i];
            const unsigned char previous = button.held;
            button.pressed = static_cast<unsigned char>((previous == 0) & current);
            if (i == 2) button.held = current;
            button.released = static_cast<unsigned char>((current == 0) & previous);
            if (i != 2) button.held = current;
        }
    }
    if (environment.benchmark) Snapshot(*this, environment.replay);
}

bool CursorState::HasChanges(const CursorEnvironment& environment) const {
    if (!environment.pointerEnabled) return false;
    const auto& fields = *static_cast<const volatile CursorState*>(this);
    for (const auto& button : fields.buttons)
        if (button.pressed != 0 || button.released != 0) return true;
    return fields.wheel != 0 || fields.deltaX != 0 || fields.deltaY != 0;
}
} // namespace nfs::input
