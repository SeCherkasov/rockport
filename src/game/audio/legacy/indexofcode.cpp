#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// IndexOfCode, zEAXSound2.obj.

namespace nfs::audio {
// 0x004DD490. Nought for nought, one for one, and all ones for anything else.
int NFS_STDCALL IndexOfCode_4dd490(unsigned code) {
    if (code == 0u) {
        return 0;
    }
    if (code == 1u) {
        return 1;
    }
    return -1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004dd490, nfs::audio::IndexOfCode_4dd490);
NFS_DIAGNOSTIC_CODE(0x004dd490, nfs::audio::IndexOfCode_4dd490);
