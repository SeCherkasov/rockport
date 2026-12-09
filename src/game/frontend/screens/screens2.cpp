#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// The third switch on the handle at +0xC8, beside Enable_518200 and
// Disable_518230 in frontend/screens.cpp (belongs next to it).

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007F3F44 (Release_7f3f44, net/memcardrelays.cpp): deletes the object
// held at 0x009BB424 and clears the pointer; no stack words, bare `ret`.
// It loads ecx itself before reading it, so the handle riding there is
// never read; thiscall with no words is the same call as cdecl with none.
using Release5181f0Fn = void NFS_THISCALL(void* handle);

// 0x005181F0, 11 bytes. Loads the handle at +0xC8 into ecx and tail-jumps
// to 0x007F3F44. No call site or table entry in the image. Thiscall, no
// stack words, the target's bare `ret`.
void NFS_THISCALL ReleaseHandle_5181f0(void* self) {
    ::nfs::CodeAt<Release5181f0Fn>(0x007f3f44u)(At<void*>(self, 0xc8));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005181f0, nfs::frontend::ReleaseHandle_5181f0);
NFS_DIAGNOSTIC_CODE(0x005181f0, nfs::frontend::ReleaseHandle_5181f0);
