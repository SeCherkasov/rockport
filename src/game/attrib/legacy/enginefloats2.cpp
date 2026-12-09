#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
float EngineRedLine_66c560(void* owner);
}  // namespace nfs::attrib



// A member reaching the engine red line of attrib/enginefloats.cpp through
// the attribute owner embedded at +0x08. Next to attrib/enginefloats.cpp.

namespace nfs::attrib {

// 0x007A49C0, 13 bytes. EngineRedLine (0x0066C560: cdecl, the owner, the
// answer a float loaded by `fld DWORD`) for this + 8; st(0) is handed back
// untouched. thiscall, no stack words, `ret`.
using RedLine7a49c0Fn = float(void* owner);

float NFS_THISCALL RedLine_7a49c0(void* self) {
    return ::nfs::Named<RedLine7a49c0Fn>(&::nfs::attrib::EngineRedLine_66c560)(
        static_cast<unsigned char*>(self) + 0x8);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x007a49c0, nfs::attrib::RedLine_7a49c0);
NFS_DIAGNOSTIC_CODE(0x007a49c0, nfs::attrib::RedLine_7a49c0);
