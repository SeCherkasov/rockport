#include "game/net/legacy/bitstreamrecord.h"
#include "core/hook.h"
#include "core/original.h"



// Fixed-width values in and out of the bit stream that arrives in ecx and
// is passed on untouched: 0x0078A310 writes (thiscall: value, bit count,
// `ret 8`), 0x0078A3A0 reads (thiscall: the word to fill, bit count,
// `ret 8`). The stream's other readers are world/readbool.cpp,
// world/readint.cpp and world/readfloat.cpp. zWorld; none of these has a
// caller left in the image.

namespace nfs::world {


// 0x00733000, 16 bytes. One bit: the byte argument zero-extended.
// thiscall, one stack word, `ret 4`.
void NFS_THISCALL WriteBit_733000(void* stream, unsigned char value) {
    ::nfs::net::BitStreamRecord::Write(stream, value, 1);
}

// 0x00733070, 16 bytes. Eight bits: the byte argument zero-extended.
// thiscall, one stack word, `ret 4`.
void NFS_THISCALL WriteByte_733070(void* stream, unsigned char value) {
    ::nfs::net::BitStreamRecord::Write(stream, value, 8);
}

// 0x007330D0, 16 bytes. Sixteen bits: the halfword argument sign-extended
// (`movsx`). thiscall, one stack word, `ret 4`.
void NFS_THISCALL WriteShort_7330d0(void* stream, short value) {
    ::nfs::net::BitStreamRecord::Write(
        stream, static_cast<unsigned>(static_cast<int>(value)), 0x10);
}

// 0x007330B0, 26 bytes. Eight bits into a cleared word; answers its low
// byte (`mov al`). thiscall, no stack words, `ret`.
unsigned char NFS_THISCALL ReadByte_7330b0(void* stream) {
    unsigned bits = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bits, 8);
    return static_cast<unsigned char>(bits);
}

// 0x007330E0, 27 bytes. Sixteen bits into a cleared word; answers its low
// halfword (`mov ax`). thiscall, no stack words, `ret`.
unsigned short NFS_THISCALL ReadShort_7330e0(void* stream) {
    unsigned bits = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bits, 0x10);
    return static_cast<unsigned short>(bits);
}

// 0x00733110, 26 bytes. Thirty-two bits into a cleared word; answers it.
// thiscall, no stack words, `ret`.
unsigned NFS_THISCALL ReadWord_733110(void* stream) {
    unsigned bits = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bits, 0x20);
    return bits;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00733000, nfs::world::WriteBit_733000);
NFS_DIAGNOSTIC_CODE(0x00733000, nfs::world::WriteBit_733000);
NFS_BIND_CODE(0x00733070, nfs::world::WriteByte_733070);
NFS_DIAGNOSTIC_CODE(0x00733070, nfs::world::WriteByte_733070);
NFS_BIND_CODE(0x007330d0, nfs::world::WriteShort_7330d0);
NFS_DIAGNOSTIC_CODE(0x007330d0, nfs::world::WriteShort_7330d0);
NFS_BIND_CODE(0x007330b0, nfs::world::ReadByte_7330b0);
NFS_DIAGNOSTIC_CODE(0x007330b0, nfs::world::ReadByte_7330b0);
NFS_BIND_CODE(0x007330e0, nfs::world::ReadShort_7330e0);
NFS_DIAGNOSTIC_CODE(0x007330e0, nfs::world::ReadShort_7330e0);
NFS_BIND_CODE(0x00733110, nfs::world::ReadWord_733110);
NFS_DIAGNOSTIC_CODE(0x00733110, nfs::world::ReadWord_733110);
