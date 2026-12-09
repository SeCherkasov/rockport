#include "game/memory/byte_memory.h"
#include "platform/imports.h"
#include "platform/clock.h"
#include "platform/window.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The platform layer of the VP6 decoder (EA library unit 15, the codec
// run 0x007FB0F9..0x008026AA): thin cdecl wrappers over user32/kernel32
// imports, and the copy routines the decoder keeps by pointer. Belongs
// next to video/vp6.cpp and video/blockroutines.cpp. Wrappers with no
// caller or reference left in the image are placed by that unit.

namespace nfs::video {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0089039C, MessageBoxA; 0x008900DC, Sleep; 0x00890164, GlobalAlloc;
// 0x00890160, GlobalFree. The import slots, stdcall.
using MessageBox7fded7Fn = int NFS_STDCALL(void* owner, const char* text,
                                           const char* caption,
                                           unsigned type);
using Sleep7fdeeeFn = void NFS_STDCALL(unsigned milliseconds);
using GlobalAlloc7fdefcFn = void* NFS_STDCALL(unsigned flags,
                                              unsigned bytes);
using GlobalFree7fdf0cFn = void* NFS_STDCALL(void* block);

// 0x007FDED7, 23 bytes. MessageBoxA(null, text, null, 0x2030); its answer
// returned. Cdecl, bare `ret`.
int Warn_7fded7(const char* text) {
    return ::nfs::platform::window::MessageBox(nullptr, text, nullptr,
                                                    0x2030u);
}

// 0x007FDEEE, 14 bytes. Sleep(milliseconds). Cdecl, bare `ret`.
void Sleep_7fdeee(unsigned milliseconds) {
    ::nfs::platform::SleepMilliseconds(milliseconds);
}

// 0x007FDEFC, 16 bytes. GlobalAlloc(0x40 = GPTR, bytes); the block
// returned. Cdecl, bare `ret`.
void* Alloc_7fdefc(unsigned bytes) {
    return Global<GlobalAlloc7fdefcFn*>(NFS_IMPORT_AT(GlobalAlloc))(0x40u, bytes);
}

// 0x007FDF0C, 14 bytes. GlobalFree(block); its answer returned. Cdecl,
// bare `ret`.
void* Free_7fdf0c(void* block) {
    return Global<GlobalFree7fdf0cFn*>(NFS_IMPORT_AT(GlobalFree))(block);
}

// 0x007C4840, CopyBytes (msvc/copybytes.cpp): the CRT memcpy, cdecl,
// three words, answers dst.

// 0x007FC5EC, 9 bytes. A frame and a tail jump into 0x007C4840 with the
// caller's words. Cdecl, bare `ret` through the target.
void* Copy_7fc5ec(void* dst, const void* src, unsigned count) {
    return ::nfs::memory::Copy(dst, src, count);
}

// 0x007FE8F2, 33 bytes. Copies `count` bytes from `src` to `dst` (note
// the order of the words): count/4 dwords by `rep movsd`, the rest by
// `rep movsb`. eax leaves holding the count. Kept by pointer by
// 0x007FF730. Cdecl, bare `ret`.
unsigned CopyBlock_7fe8f2(const void* src, unsigned count, void* dst) {
    ::nfs::CopyBlock(dst, src, count);
    return count;
}

// 0x007FEF7F, 29 bytes. Copies `count` bytes one at a time, forward, from
// `src` to `src + delta`; eax leaves holding the source cursor past the
// last byte (`src` itself for a zero count). `rep movsb` moves bytes in
// the same order, so overlap lands the same. Stored as a routine at
// 0x009C6AC0 by 0x00801939. Cdecl, bare `ret`.
unsigned char* CopyForward_7fef7f(unsigned char* src, int delta,
                                  unsigned count) {
    ::nfs::CopyBytes(src + delta, src, count);
    return src + count;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fded7, nfs::video::Warn_7fded7);
NFS_DIAGNOSTIC_CODE(0x007fded7, nfs::video::Warn_7fded7);
NFS_BIND_CODE(0x007fdeee, nfs::video::Sleep_7fdeee);
NFS_DIAGNOSTIC_CODE(0x007fdeee, nfs::video::Sleep_7fdeee);
NFS_BIND_CODE(0x007fdefc, nfs::video::Alloc_7fdefc);
NFS_DIAGNOSTIC_CODE(0x007fdefc, nfs::video::Alloc_7fdefc);
NFS_BIND_CODE(0x007fdf0c, nfs::video::Free_7fdf0c);
NFS_DIAGNOSTIC_CODE(0x007fdf0c, nfs::video::Free_7fdf0c);
NFS_BIND_CODE(0x007fc5ec, nfs::video::Copy_7fc5ec);
NFS_DIAGNOSTIC_CODE(0x007fc5ec, nfs::video::Copy_7fc5ec);
NFS_BIND_CODE(0x007fe8f2, nfs::video::CopyBlock_7fe8f2);
NFS_DIAGNOSTIC_CODE(0x007fe8f2, nfs::video::CopyBlock_7fe8f2);
NFS_BIND_CODE(0x007fef7f, nfs::video::CopyForward_7fef7f);
NFS_DIAGNOSTIC_CODE(0x007fef7f, nfs::video::CopyForward_7fef7f);
