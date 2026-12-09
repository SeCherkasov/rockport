#pragma once

#include "game/input/bindings/cursor_state.h"

namespace nfs::input {

struct CursorPlatform {
    virtual void OuterRect(void* window, int* rectangle) = 0;
    virtual void PointerPosition(int* position) = 0;
    virtual void ClientRect(void* window, int* rectangle) = 0;
};

struct CursorReplay {
    virtual bool Playing() = 0;
    virtual unsigned Exchange(unsigned value, unsigned bits, unsigned count) = 0;
};

// Borrow the live window/input cells: platform and replay calls may publish them.
struct CursorEnvironment {
    CursorPlatform& platform;
    CursorReplay& replay;
    void* volatile& window;
    const volatile int& decorated;
    const volatile float& coordinateWidth;
    const volatile bool& pointerEnabled;
    const volatile bool& benchmark;
    const volatile unsigned& wheel;
    const volatile unsigned char* buttons[3];
};

} // namespace nfs::input
