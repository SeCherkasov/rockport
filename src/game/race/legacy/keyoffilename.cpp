#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs



// KeyOfFileName, zGameplay.obj.

namespace nfs::race {
// 0x005DD970, 68 bytes. Key of a path's file name: scans back from the last
// character (bStrLen 0x00460C50, cdecl) for '/' or '\\' and hashes what
// follows it, or the whole path when there is none (Attrib::StringToKey
// 0x00454640, cdecl). Stdcall, `ret 0x4`.
using Key5dd970LengthFn = int(const char* text);
using Key5dd970KeyFn = unsigned(const char* text);

unsigned NFS_STDCALL KeyOfFileName_5dd970(const char* path) {
    const char* start = path;
    const char* cursor =
        path + ::nfs::CodeAt<Key5dd970LengthFn>(0x00460c50u)(path) - 1;
    for (; cursor >= path; --cursor) {
        if (*cursor == '/' || *cursor == '\\') {
            start = cursor + 1;
            break;
        }
    }
    return ::nfs::Named<Key5dd970KeyFn>(&::nfs::HashString)(start);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005dd970, nfs::race::KeyOfFileName_5dd970);
NFS_DIAGNOSTIC_CODE(0x005dd970, nfs::race::KeyOfFileName_5dd970);
