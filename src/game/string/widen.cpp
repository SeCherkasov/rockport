#include "core/field.h"
#include "platform/imports.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Widen, zMain.obj.

namespace nfs::init {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// Import slot 0x008900FC, MultiByteToWideChar: stdcall, six words.
using Widen627cc0Fn = int NFS_STDCALL(unsigned page, unsigned flags,
                                      const char* text, int length,
                                      unsigned short* wide, int room);

}  // namespace

// 0x00627CC0, 28 bytes. MultiByteToWideChar (import slot 0x008900FC) with
// code page 0, no flags, the whole NUL-terminated text (-1) and the
// target and its room; answers its result. Cdecl, three words, bare `ret`.
int Widen_627cc0(const char* text, unsigned short* wide, int room) {
    return Global<Widen627cc0Fn*>(NFS_IMPORT_AT(MultiByteToWideChar))(0u, 0u, text, -1, wide, room);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00627cc0, nfs::init::Widen_627cc0);
NFS_DIAGNOSTIC_CODE(0x00627cc0, nfs::init::Widen_627cc0);
