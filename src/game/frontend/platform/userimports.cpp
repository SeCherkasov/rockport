#include "platform/input.h"
#include "platform/window.h"
#include "core/hook.h"
#include "core/original.h"

// The USER32.dll message-pump and input import thunks: six bytes of
// `jmp DWORD PTR ds:<IAT slot>` each. No code calls them; the game calls
// the three slots itself in its message pump (frontend/messagepump.cpp,
// frontend/nudgeinput.cpp). Each body reads the slot and calls through
// it, stdcall (WINAPI), and compiles to the bare `jmp *<slot>`.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007E8814, 6 bytes. SendInput (slot 0x0089037C): count, inputs, size
// of one. stdcall, three words.
unsigned NFS_STDCALL SendInput_7e8814(unsigned count, void* inputs,
                                      int size) {
    return ::nfs::platform::input::SendEvents(count, inputs, size);
}

// 0x007E881A, 6 bytes. DispatchMessageA (slot 0x0089035C): message.
// stdcall, one word.
int NFS_STDCALL DispatchMessageA_7e881a(const void* message) {
    return ::nfs::platform::window::DispatchMessage(message);
}

// 0x007E8820, 6 bytes. TranslateMessage (slot 0x00890358): message.
// stdcall, one word.
int NFS_STDCALL TranslateMessage_7e8820(const void* message) {
    return ::nfs::platform::window::TranslateMessage(message);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007e8814, nfs::frontend::SendInput_7e8814);
NFS_DIAGNOSTIC_CODE(0x007e8814, nfs::frontend::SendInput_7e8814);
NFS_BIND_CODE(0x007e881a, nfs::frontend::DispatchMessageA_7e881a);
NFS_DIAGNOSTIC_CODE(0x007e881a, nfs::frontend::DispatchMessageA_7e881a);
NFS_BIND_CODE(0x007e8820, nfs::frontend::TranslateMessage_7e8820);
NFS_DIAGNOSTIC_CODE(0x007e8820, nfs::frontend::TranslateMessage_7e8820);
