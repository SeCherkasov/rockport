#include "game/frontend/input/frontend_reference_height.h"
#include "game/frontend/input/frontend_cursor.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/widescreen.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
bool PointInsideSpannedBox(float, float, const float*, const float*);
}  // namespace nfs::math

namespace nfs::frontend {
namespace {

// The hit-test's two floating arguments have already been published as F32.
// Carry those exact words through its cdecl packet, with no extra FLD/FSTPS.
bool __attribute__((naked, noipa)) TestPositionWords(
    unsigned, unsigned, const float*, const float*) {
    asm volatile("jmp %P0" : : "i"(&::nfs::math::PointInsideSpannedBox));
}

const volatile int& AcrossCounter() {
    return input::CursorState::Published().x;
}

const volatile int& DownCounter() {
    return input::CursorState::Published().y;
}

const volatile float& DownBias() {
    return static_cast<const volatile float&>(::nfs::frontend::FrontendReferenceHalfHeight());
}

}  // namespace

unsigned FrontendCursor::AcrossWord() {
    // Keep the existing port's horizontal bias while retaining the original
    // single F32 publication after the extended integer-minus-bias operation.
    const float bias = widescreen::HudHalfWidth();
    unsigned word;
    asm volatile("fildl %1\n\tfsubs %2\n\tfstps %0"
                 : "=m"(word)
                 : "m"(AcrossCounter()), "m"(bias)
                 : "st", "memory");
    return word;
}

unsigned FrontendCursor::DownWord() {
    unsigned word;
    asm volatile("fildl %1\n\tfsubs %2\n\tfstps %0"
                 : "=m"(word)
                 : "m"(DownCounter()), "m"(DownBias())
                 : "st", "memory");
    return word;
}

long double FrontendCursor::AcrossWide() {
    const float bias = widescreen::HudHalfWidth();
    long double value;
    asm volatile("fildl %1\n\tfsubs %2"
                 : "=t"(value)
                 : "m"(AcrossCounter()), "m"(bias)
                 : "memory");
    return value;
}

long double FrontendCursor::DownWide() {
    long double value;
    asm volatile("fildl %1\n\tfsubs %2"
                 : "=t"(value)
                 : "m"(DownCounter()), "m"(DownBias())
                 : "memory");
    return value;
}

template <unsigned Sample>
bool FrontendCursor::TestFromCells(volatile unsigned* incoming) {
    static_assert(Sample < 6);
    if (input::CursorState::ButtonFlag<Sample>(input::CursorState::Published()) == 0) {
        return false;
    }
    const auto* const span = reinterpret_cast<const float*>(incoming[1]);
    const auto* const corner = reinterpret_cast<const float*>(incoming[0]);
    const unsigned down = DownWord();
    const unsigned across = AcrossWord();
    return TestPositionWords(across, down, corner, span);
}

template bool FrontendCursor::TestFromCells<0>(volatile unsigned*);
template bool FrontendCursor::TestFromCells<1>(volatile unsigned*);
template bool FrontendCursor::TestFromCells<2>(volatile unsigned*);
template bool FrontendCursor::TestFromCells<3>(volatile unsigned*);
template bool FrontendCursor::TestFromCells<4>(volatile unsigned*);
template bool FrontendCursor::TestFromCells<5>(volatile unsigned*);

void FrontendCursor::WriteSnapshotFromCells(volatile unsigned* incoming) {
    const int across = math::IntegerConversion::ToInt32(AcrossWide());
    auto* const destination =
        reinterpret_cast<volatile short*>(incoming[0]);
    destination[0] = static_cast<short>(across);
    const int down = math::IntegerConversion::ToInt32(DownWide());
    destination[1] = static_cast<short>(down);
    const unsigned second = input::CursorState::Published().buttons[1].held;
    const unsigned first = input::CursorState::Published().buttons[0].held;
    destination[3] = static_cast<short>((second << 1) | first);
}

}  // namespace nfs::frontend
