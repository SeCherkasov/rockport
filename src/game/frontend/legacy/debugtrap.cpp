#include "core/hook.h"
#include "platform/imports.h"
#include "core/original.h"

// The debug break of the movie player's library (called from 0x007F78E6
// and 0x007F831A on a failed check).

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x008900A8, KERNEL32!IsDebuggerPresent; 0x00890110, KERNEL32!DebugBreak
// (import slots, read and called).
using Present862d24Fn = int NFS_STDCALL();
using Break862d24Fn = void NFS_STDCALL();

// 0x00862D24, 18 bytes. With a debugger attached an `int3` in place;
// otherwise the tail jump to DebugBreak. Cdecl, no stack words, `ret`.
void Break_862d24() {
    if (Global<Present862d24Fn*>(NFS_IMPORT_AT(IsDebuggerPresent))() != 0) {
        __asm__ volatile("int3");
        return;
    }
    Global<Break862d24Fn*>(NFS_IMPORT_AT(DebugBreak))();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00862d24, nfs::frontend::Break_862d24);
NFS_DIAGNOSTIC_CODE(0x00862d24, nfs::frontend::Break_862d24);
