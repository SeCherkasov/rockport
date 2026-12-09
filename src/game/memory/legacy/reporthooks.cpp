#include "core/hook.h"
#include "core/original.h"
#include "game/memory/original_data/objects.h"

// Two optional hooks of zBWare.obj, installed together by the setter
// 0x0045D060 (dead/twoglobals.cpp) into 0x0090E640 and 0x0090E644. The
// second is called first thing by the allocation report line
// ReportAllocationLine_659290 (file/splitpermtempchunks.cpp), which puts the
// pair with the memory report.
//
// Each body is `mov eax,[hook]; test eax,eax; je ret; jmp eax`: without a
// hook a plain `ret` (the caller cleans); with one, a bare jump that leaves
// the caller's stack words and the answer to the hook, so the hook's arity
// does not enter.

namespace nfs::memory {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A hook as it is entered: whatever the caller pushed is its.
using Hook45d080Fn = void();

}  // namespace

// 0x0045D080, 12 bytes. The hook at 0x0090E640, if any. Cdecl, `ret`.
void CallFirstHook_45d080() {
    Hook45d080Fn* const hook = Global<Hook45d080Fn*>(NFS_AT(bss_0090E640));
    if (hook != nullptr) {
        hook();
    }
}

// 0x0045D090, 12 bytes. The hook at 0x0090E644, if any. Cdecl, `ret`.
void CallSecondHook_45d090() {
    Hook45d080Fn* const hook = Global<Hook45d080Fn*>(NFS_AT(bss_0090E644));
    if (hook != nullptr) {
        hook();
    }
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x0045d080, nfs::memory::CallFirstHook_45d080);
NFS_DIAGNOSTIC_CODE(0x0045d080, nfs::memory::CallFirstHook_45d080);
NFS_BIND_CODE(0x0045d090, nfs::memory::CallSecondHook_45d090);
NFS_DIAGNOSTIC_CODE(0x0045d090, nfs::memory::CallSecondHook_45d090);
