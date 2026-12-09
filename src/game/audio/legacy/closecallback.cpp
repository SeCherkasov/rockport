#include "game/file/async/operations.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// CloseCallback, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004B29F0, 62 bytes. Close callback of a streamed request (third
// argument): the finished operation at +0x184 is completed
// (FILESYS_completeop 0x007EDAB2, cdecl), the file named at +0x78 is
// opened again (FILESYS_open 0x007EE03A, cdecl: name, 1, the mode at
// +0x4C, the request) into +0x184, and a successful open gets the
// completion callback 0x004B2990 (0x007EDABB, cdecl). Cdecl, bare `ret`.
using Close4b29f0OpenFn = void*(void* name, int flag, int mode,
                                void* request);
using Close4b29f0CallbackFn = void(void* operation, unsigned callback);

void CloseCallback_4b29f0(void* first, void* second, void* request) {
    (void)first;
    (void)second;
    unsigned char* const at = static_cast<unsigned char*>(request);
    file::FileOperations::Complete(At<unsigned>(at, 0x184));
    void* const operation = ::nfs::CodeAt<Close4b29f0OpenFn>(0x007ee03au)(
        at + 0x78, 1, At<int>(at, 0x4c), request);
    At<void*>(at, 0x184) = operation;
    if (operation != nullptr) {
        ::nfs::CodeAt<Close4b29f0CallbackFn>(0x007edabbu)(operation,
            CodeAddress(0x004b2990u));
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b29f0, nfs::audio::CloseCallback_4b29f0);
NFS_DIAGNOSTIC_CODE(0x004b29f0, nfs::audio::CloseCallback_4b29f0);
