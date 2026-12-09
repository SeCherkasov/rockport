#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// bStrCpy_Dup1, zBWare.obj.

namespace nfs::string {
// 0x00461180. Copies wide characters up to and including the terminator.
unsigned short* bStrCpy_Dup1(unsigned short* destination,
                                const unsigned short* source) {
    unsigned short* out = destination;
    unsigned short value = *source;
    *out = value;
    while (value != 0) {
        ++source;
        ++out;
        value = ::nfs::Opaque(*source);
        *out = value;
    }
    return destination;
}

}  // namespace nfs::string

NFS_BIND_CODE(0x00461180, nfs::string::bStrCpy_Dup1);
NFS_DIAGNOSTIC_CODE(0x00461180, nfs::string::bStrCpy_Dup1);
