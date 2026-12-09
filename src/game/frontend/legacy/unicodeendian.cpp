#include "core/hook.h"
#include "core/original.h"

// zBWare.obj: the byte swap of one 16-bit character, reached from
// UnicodeFile::FixEndian (0x005120A0, frontend/rows.cpp).

namespace nfs::frontend {

// 0x0045D8F0, 13 bytes. The two bytes of the word at `value` trade
// places: the word is read whole first, then the low byte is stored at +1
// and the high byte at +0. Cdecl, `ret`.
void Swap_45d8f0(unsigned char* value) {
    const unsigned char low = value[0];
    const unsigned char high = value[1];
    value[1] = low;
    value[0] = high;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0045d8f0, nfs::frontend::Swap_45d8f0);
NFS_DIAGNOSTIC_CODE(0x0045d8f0, nfs::frontend::Swap_45d8f0);
