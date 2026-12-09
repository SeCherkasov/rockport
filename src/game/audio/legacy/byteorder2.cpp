#include "core/hook.h"
#include "core/original.h"

// More byte-order copies of the sound library, unassigned_21.obj, the
// same shape as audio/byteorder.cpp (unassigned_19.obj): the value at the
// second argument copied to the first with its bytes reversed, each byte
// read after the previous store, so a copy onto itself behaves as the
// original's does. No code refers to these four.

namespace nfs::audio {

// 0x0082887E, 19 bytes. to[0] = from[1], then to[1] = from[0]. Cdecl,
// two words, bare `ret`.
void Swap16_82887e(unsigned char* to, const unsigned char* from) {
    to[0] = from[1];
    to[1] = from[0];
}

// 0x008288A4, 31 bytes. to[0..3] = from[3..0]. Cdecl, two words, bare
// `ret`.
void Swap32_8288a4(unsigned char* to, const unsigned char* from) {
    to[0] = from[3];
    to[1] = from[2];
    to[2] = from[1];
    to[3] = from[0];
}

// 0x008288E2, 55 bytes. to[0..7] = from[7..0]. Cdecl, two words, bare
// `ret`.
void Swap64_8288e2(unsigned char* to, const unsigned char* from) {
    to[0] = from[7];
    to[1] = from[6];
    to[2] = from[5];
    to[3] = from[4];
    to[4] = from[3];
    to[5] = from[2];
    to[6] = from[1];
    to[7] = from[0];
}

// 0x0082892C, 19 bytes. The body of 0x0082887E again. Cdecl, two words,
// bare `ret`.
void Swap16_82892c(unsigned char* to, const unsigned char* from) {
    to[0] = from[1];
    to[1] = from[0];
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082887e, nfs::audio::Swap16_82887e);
NFS_DIAGNOSTIC_CODE(0x0082887e, nfs::audio::Swap16_82887e);
NFS_BIND_CODE(0x008288a4, nfs::audio::Swap32_8288a4);
NFS_DIAGNOSTIC_CODE(0x008288a4, nfs::audio::Swap32_8288a4);
NFS_BIND_CODE(0x008288e2, nfs::audio::Swap64_8288e2);
NFS_DIAGNOSTIC_CODE(0x008288e2, nfs::audio::Swap64_8288e2);
NFS_BIND_CODE(0x0082892c, nfs::audio::Swap16_82892c);
NFS_DIAGNOSTIC_CODE(0x0082892c, nfs::audio::Swap16_82892c);
