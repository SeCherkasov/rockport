#include "core/hook.h"
#include "core/original.h"

// The length of a 16-bit text, as the movie player's library counts it
// (called from 0x007F3D3F and 0x007F7605).

namespace nfs::frontend {

// 0x007F5FE3, 25 bytes. Counts the 16-bit characters before the zero one;
// a null text counts 0. Cdecl, one word, `ret`.
unsigned CountWide_7f5fe3(const unsigned short* text) {
    unsigned count = 0;
    if (text != nullptr) {
        while (*text != 0) {
            ++text;
            ++count;
        }
    }
    return count;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007f5fe3, nfs::frontend::CountWide_7f5fe3);
NFS_DIAGNOSTIC_CODE(0x007f5fe3, nfs::frontend::CountWide_7f5fe3);
