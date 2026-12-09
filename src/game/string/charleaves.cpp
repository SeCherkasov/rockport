#include "core/hook.h"
#include "core/original.h"

// Unreferenced character-string leaves, placed by content: an ASCII upper
// case of one character, and the empty-string constructor of a fixed char
// buffer together with its two byte copies elsewhere in the image.

namespace nfs::string {

// 0x0045C7D0, 15 bytes. Clears bit 0x20 of a character between 'a' and
// 'z' (a signed compare, so bytes from 0x80 pass through); the answer is
// al. Cdecl, `ret`.
char UpperAscii_45c7d0(char value) {
    if (value >= 'a' && value <= 'z') {
        return static_cast<char>(value & 0x5f);
    }
    return value;
}

// 0x00408C90, 6 bytes. The first byte of the buffer cleared and the buffer
// answered: an empty string. Thiscall, `ret`.
char* NFS_THISCALL MakeEmpty_408c90(char* self) {
    self[0] = 0;
    return self;
}

}  // namespace nfs::string

NFS_BIND_CODE(0x0045c7d0, nfs::string::UpperAscii_45c7d0);
NFS_DIAGNOSTIC_CODE(0x0045c7d0, nfs::string::UpperAscii_45c7d0);
NFS_BIND_CODE(0x00408c90, nfs::string::MakeEmpty_408c90);
NFS_DIAGNOSTIC_CODE(0x00408c90, nfs::string::MakeEmpty_408c90);
// 0x00603AA0 and 0x0078AE70, 6 bytes each: the same three instructions.
NFS_BIND_CODE(0x00603aa0, nfs::string::MakeEmpty_408c90);
NFS_DIAGNOSTIC_CODE(0x00603aa0, nfs::string::MakeEmpty_408c90);
NFS_BIND_CODE(0x0078ae70, nfs::string::MakeEmpty_408c90);
NFS_DIAGNOSTIC_CODE(0x0078ae70, nfs::string::MakeEmpty_408c90);
