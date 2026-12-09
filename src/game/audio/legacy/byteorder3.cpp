#include "core/hook.h"
#include "core/original.h"

// More byte-order copies of the codec layer (unassigned_21.obj), next to
// Swap16_82887e and its neighbours in audio/byteorder2.cpp: a 16-bit
// value copied as is or with its bytes reversed, a 32-bit one reversed.
// None has a caller or a reference in the image; the placement is by the
// unit and the siblings. Every byte is read after the store before it, as
// the original does.

namespace nfs::audio {

// 0x0082886B, 19 bytes. to[0] = from[0], then to[1] = from[1]. Cdecl,
// `ret`.
void Copy16_82886b(unsigned char* to, const unsigned char* from) {
    to[0] = from[0];
    to[1] = from[1];
}

// 0x00828891, 19 bytes. to[0] = from[1], then to[1] = from[0]. Cdecl,
// `ret`.
void Swap16_828891(unsigned char* to, const unsigned char* from) {
    to[0] = from[1];
    to[1] = from[0];
}

// 0x008288C3, 31 bytes. to[0..3] = from[3..0]. Cdecl, `ret`.
void Swap32_8288c3(unsigned char* to, const unsigned char* from) {
    to[0] = from[3];
    to[1] = from[2];
    to[2] = from[1];
    to[3] = from[0];
}

// 0x00828919, 19 bytes. The body of 0x0082886B again. Cdecl, `ret`.
void Copy16_828919(unsigned char* to, const unsigned char* from) {
    to[0] = from[0];
    to[1] = from[1];
}

// 0x0082893F, 19 bytes. The body of 0x00828891 again. Cdecl, `ret`.
void Swap16_82893f(unsigned char* to, const unsigned char* from) {
    to[0] = from[1];
    to[1] = from[0];
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082886b, nfs::audio::Copy16_82886b);
NFS_DIAGNOSTIC_CODE(0x0082886b, nfs::audio::Copy16_82886b);
NFS_BIND_CODE(0x00828891, nfs::audio::Swap16_828891);
NFS_DIAGNOSTIC_CODE(0x00828891, nfs::audio::Swap16_828891);
NFS_BIND_CODE(0x008288c3, nfs::audio::Swap32_8288c3);
NFS_DIAGNOSTIC_CODE(0x008288c3, nfs::audio::Swap32_8288c3);
NFS_BIND_CODE(0x00828919, nfs::audio::Copy16_828919);
NFS_DIAGNOSTIC_CODE(0x00828919, nfs::audio::Copy16_828919);
NFS_BIND_CODE(0x0082893f, nfs::audio::Swap16_82893f);
NFS_DIAGNOSTIC_CODE(0x0082893f, nfs::audio::Swap16_82893f);
