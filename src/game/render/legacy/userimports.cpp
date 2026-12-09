#include "platform/window.h"
#include "core/hook.h"
#include "core/original.h"

// The USER32.dll window-rectangle import thunks: six bytes of `jmp DWORD
// PTR ds:<IAT slot>` each. No code calls them; the game calls both slots
// itself when it sets the window mode (render/applywindowmode.cpp,
// render/startplatform.cpp). Each body reads the slot and calls through
// it, stdcall (WINAPI), and compiles to the bare `jmp *<slot>`.

namespace nfs::render {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007E8808, 6 bytes. GetClientRect (slot 0x00890390): window, rectangle.
// stdcall, two words.
int NFS_STDCALL GetClientRect_7e8808(void* window, void* rect) {
    return ::nfs::platform::window::ClientRect(window,
                                                                  rect);
}

// 0x007E880E, 6 bytes. GetWindowRect (slot 0x0089038C): window, rectangle.
// stdcall, two words.
int NFS_STDCALL GetWindowRect_7e880e(void* window, void* rect) {
    return ::nfs::platform::window::OuterRect(window,
                                                                  rect);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x007e8808, nfs::render::GetClientRect_7e8808);
NFS_DIAGNOSTIC_CODE(0x007e8808, nfs::render::GetClientRect_7e8808);
NFS_BIND_CODE(0x007e880e, nfs::render::GetWindowRect_7e880e);
NFS_DIAGNOSTIC_CODE(0x007e880e, nfs::render::GetWindowRect_7e880e);
