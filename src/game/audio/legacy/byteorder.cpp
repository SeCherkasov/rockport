#include "core/hook.h"
#include "core/original.h"

// Byte-order copies of the sound library, unassigned_19.obj: a 16-bit and
// a 32-bit value copied from the second word to the first with its bytes
// reversed, each written twice over by the library.

namespace nfs::audio {

// 0x0081C5BC, 19 bytes. to[0] = from[1], then to[1] = from[0] (read after
// the first store, as the original does). Cdecl, `ret`.
void Swap16_81c5bc(unsigned char* to, const unsigned char* from) {
    to[0] = from[1];
    to[1] = from[0];
}

// 0x0081C5CF, 19 bytes. The same body again. Cdecl, `ret`.
void Swap16_81c5cf(unsigned char* to, const unsigned char* from) {
    to[0] = from[1];
    to[1] = from[0];
}

// 0x0081C5E2, 31 bytes. to[0..3] = from[3..0], each byte read after the
// previous store. Cdecl, `ret`.
void Swap32_81c5e2(unsigned char* to, const unsigned char* from) {
    to[0] = from[3];
    to[1] = from[2];
    to[2] = from[1];
    to[3] = from[0];
}

// 0x0081C601, 31 bytes. The same body again. Cdecl, `ret`.
void Swap32_81c601(unsigned char* to, const unsigned char* from) {
    to[0] = from[3];
    to[1] = from[2];
    to[2] = from[1];
    to[3] = from[0];
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081c5bc, nfs::audio::Swap16_81c5bc);
NFS_DIAGNOSTIC_CODE(0x0081c5bc, nfs::audio::Swap16_81c5bc);
NFS_BIND_CODE(0x0081c5cf, nfs::audio::Swap16_81c5cf);
NFS_DIAGNOSTIC_CODE(0x0081c5cf, nfs::audio::Swap16_81c5cf);
NFS_BIND_CODE(0x0081c5e2, nfs::audio::Swap32_81c5e2);
NFS_DIAGNOSTIC_CODE(0x0081c5e2, nfs::audio::Swap32_81c5e2);
NFS_BIND_CODE(0x0081c601, nfs::audio::Swap32_81c601);
NFS_DIAGNOSTIC_CODE(0x0081c601, nfs::audio::Swap32_81c601);
