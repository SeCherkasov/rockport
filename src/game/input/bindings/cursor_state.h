#pragma once

#include <cstddef>

namespace nfs::input {

struct CursorEnvironment;

struct __attribute__((may_alias)) CursorButtonState {
    unsigned char held;
    unsigned char pressed;
    unsigned char released;
};

// The three button records are byte-aligned; position and wheel are 32-bit words.
struct __attribute__((may_alias)) CursorState {
    unsigned unk_00;
    int x;
    int y;
    int previousX;
    int previousY;
    int deltaX;
    int deltaY;
    int wheel;
    CursorButtonState buttons[3];
    unsigned char reserved[0x47];

    static inline __attribute__((always_inline)) CursorState& Global();
    static inline __attribute__((always_inline)) const volatile CursorState& Published() {
        return Global();
    }

    template <unsigned Sample, class State>
    static auto& ButtonFlag(State& state) {
        static_assert(Sample < 6);
        const auto& button = state.buttons[Sample / 3];
        if constexpr (Sample % 3 == 0) return button.held;
        if constexpr (Sample % 3 == 1) return button.pressed;
        return button.released;
    }

    static int InitializeGlobal();
    void Initialize();
    void SamplePosition();
    void SampleFrame();
    void ClearInput();
    bool HasChanges() const;
    void Initialize(CursorEnvironment& environment);
    void SamplePosition(CursorEnvironment& environment);
    void SampleFrame(CursorEnvironment& environment);
    bool HasChanges(const CursorEnvironment& environment) const;
};

static_assert(sizeof(CursorButtonState) == 3);
static_assert(alignof(CursorButtonState) == 1);
static_assert(offsetof(CursorButtonState, pressed) == 1);
static_assert(offsetof(CursorButtonState, released) == 2);
static_assert(sizeof(CursorState) == 0x70);
static_assert(alignof(CursorState) == 4);
static_assert(offsetof(CursorState, x) == 0x04);
static_assert(offsetof(CursorState, y) == 0x08);
static_assert(offsetof(CursorState, previousX) == 0x0c);
static_assert(offsetof(CursorState, previousY) == 0x10);
static_assert(offsetof(CursorState, deltaX) == 0x14);
static_assert(offsetof(CursorState, deltaY) == 0x18);
static_assert(offsetof(CursorState, wheel) == 0x1c);
static_assert(offsetof(CursorState, buttons) == 0x20);
static_assert(offsetof(CursorState, reserved) == 0x29);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace cursor_state_data {
extern CursorState state;
}
#endif

inline CursorState& CursorState::Global() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return cursor_state_data::state;
#else
    return *reinterpret_cast<CursorState*>(0x00987f50u);
#endif
}

}  // namespace nfs::input
