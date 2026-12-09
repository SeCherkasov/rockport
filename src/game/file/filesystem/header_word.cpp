#include "core/hook.h"

namespace nfs::file {
// 0x007F0EF2, 22 bytes. With the second argument 0, stores the low
// sixteen bits of the third into the word at +0xE of the first (the call
// 0x00518260 makes, file/loadlanguageblock.cpp, cleans its words and
// reads no answer). cdecl, three words, bare `ret`.
void SetWord_7f0ef2(void* block, int selector, int value) {
    if (selector == 0) {
        *reinterpret_cast<unsigned short*>(static_cast<unsigned char*>(block) + 0xe) = static_cast<unsigned short>(value);
    }
}

}  // namespace nfs::file

NFS_BIND_CODE(0x007f0ef2, nfs::file::SetWord_7f0ef2);
NFS_DIAGNOSTIC_CODE(0x007f0ef2, nfs::file::SetWord_7f0ef2);
