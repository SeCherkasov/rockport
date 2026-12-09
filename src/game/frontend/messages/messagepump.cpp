#include "game/frontend/original_data/window_and_text_slots.h"
#include "game/runtime/process_state.h"
#include "platform/input.h"
#include "platform/window.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// 0x006C21A0, 231 bytes, cdecl -- bare `ret`, no stack words, nothing read
// from ecx. It answers eax, and eax is loaded on both exits from the same
// place: `mov eax,[esp+0x10]` at 0x006C2218 and 0x006C227D, which with two
// pushes over `sub esp,0x38` is R-0x30.
//
// The 0x38 bytes the frame reserves are two Win32 structures laid end to end.
// The lower one, at R-0x38, is the MSG every USER32 call here is handed
// (`lea eax,[esp+0x18]` at 0x006C21B1 with five pushes standing); R-0x34 is
// its `message` -- the 0x12 tested at 0x006C21F7 is WM_QUIT -- and R-0x30 its
// `wParam`, which is the answer. The upper one, at R-0x1C, is the INPUT the
// SendInput call describes as 0x1C bytes; only its fifth word is set, to 1,
// which is MOUSEEVENTF_MOVE over a zero delta. 0x1C plus 0x1C is the whole
// reserve, which is what says both sizes are right.
//
// The six calls go through the game's own import slots, read the way the
// original reads them -- `call DWORD PTR ds:0x0089xxxx` is a call through the
// slot, not a call to the address -- so the same addresses appear on both
// sides. They are USER32: 0x0089034C PeekMessageA, 0x00890350 ShowCursor,
// 0x00890354 GetMessageA, 0x00890358 TranslateMessage, 0x0089035C
// DispatchMessageA and 0x0089037C SendInput.
//
// The body is one turn of the message loop:
//
//   * a PeekMessageA with PM_NOREMOVE first, which only looks;
//   * when the byte at 0x00982C40 is set and the word at 0x00982BEC is not
//     zero, a zero-delta SendInput -- the nudge that keeps the cursor alive;
//   * WM_QUIT raises 0x009257EC (once) and shows the cursor, and that is the
//     whole of that path;
//   * otherwise the message is taken. Which call takes it is chosen by two
//     bits of [0x0091CF90]+0x12C -- bit 3 or bit 6 -- or by 0x00982BEC being
//     non-zero: any of the three takes PeekMessageA with PM_REMOVE, which does
//     not block, and none of them takes the blocking GetMessageA.
//   * a message actually taken is translated and dispatched.

namespace nfs::frontend {
#if defined(__linux__)
void ServiceFocusPause(bool active);
#endif
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The game's import slots, by the address the original loads them from.
using PeekMessageFn = int NFS_STDCALL(void* message, void* window,
                                      unsigned first, unsigned last,
                                      unsigned remove);
using GetMessageFn = int NFS_STDCALL(void* message, void* window,
                                     unsigned first, unsigned last);
using TranslateFn = int NFS_STDCALL(const void* message);
using DispatchFn = long NFS_STDCALL(const void* message);
using ShowCursorFn = int NFS_STDCALL(int show);
using SendInputFn = unsigned NFS_STDCALL(unsigned count, void* inputs,
                                         int size);

// MSG as the original lays it out on the frame: seven words, `message` second
// and `wParam` third.
struct Message {
    void* window;
    unsigned message;
    unsigned wParam;
    unsigned lParam;
    unsigned time;
    int x;
    int y;
};

// INPUT for a mouse event: the kind, then the six words of MOUSEINPUT.
struct MouseInput {
    unsigned kind;
    int dx;
    int dy;
    unsigned data;
    unsigned flags;
    unsigned time;
    unsigned extra;
};

}  // namespace

unsigned PumpWindowMessages_6c21a0() {
    // Windows retains the original MSG initialization behavior. The native
    // nonblocking poll also needs a defined answer when no message is queued.
#if defined(__linux__)
    // A nonblocking native poll may return no message, including while unfocused.
    Message message{};
#else
    Message message;
#endif
    MouseInput input;

    auto const peek = ::nfs::platform::window::CapturePeekMessage();
    (*peek)(&message, nullptr, 0u, 0u, 0u);

    if (Global<unsigned char>(NFS_AT(bss_00982C40)) != 0u &&
        NFS_OBJ(frontendWindowActive) != 0u) {
        input.kind = 0u;
        input.dx = 0;
        input.dy = 0;
        input.data = 0u;
        input.flags = 1u;
        input.time = 0u;
        input.extra = 0u;
        ::nfs::platform::input::SendEvents(1u, &input, 0x1c);
    }

    if (message.message == 0x12u) {
        ::nfs::game::ProcessState::RequestQuitOnce();
        ::nfs::platform::window::ShowPointer(1);
        return message.wParam;
    }

    int taken;
#if defined(__linux__)
    // GetMessage used to stop the entire frame while unfocused, including the
    // AV player/timer service at 0x00525F70. Pause the race through its normal
    // event instead; keep event polling, movie decoding and presentation alive.
    taken = (*peek)(&message, nullptr, 0u, 0u, 1u);
#else
    const unsigned flags = At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c);
    if (((flags >> 3) & 1u) != 0u || ((flags >> 6) & 1u) != 0u ||
        NFS_OBJ(frontendWindowActive) != 0u) {
        taken = (*peek)(&message, nullptr, 0u, 0u, 1u);
    } else {
        taken = ::nfs::platform::window::GetMessage(&message, nullptr, 0u,
                                                      0u);
    }
#endif

    if (taken != 0) {
        ::nfs::platform::window::TranslateMessage(&message);
        ::nfs::platform::window::DispatchMessage(&message);
    }

#if defined(__linux__)
    ServiceFocusPause(NFS_OBJ(frontendWindowActive) != 0u);
#endif
    return message.wParam;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x006c21a0, nfs::frontend::PumpWindowMessages_6c21a0);
NFS_DIAGNOSTIC_CODE(0x006c21a0, nfs::frontend::PumpWindowMessages_6c21a0);
