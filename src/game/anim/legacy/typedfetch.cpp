#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Typed readers over 0x004A0B10: the source object, the lookup argument its
// slot 0xC takes, and a 16-bit key. 0x004A0B10 resolves the key through
// 0x0048EB80 and writes the record's 4-byte word through edi; each reader
// then hands on the part of it its type needs.

namespace nfs::anim {
namespace {

// 0x004A0B10 takes the object in ecx, the lookup argument in edx and the
// output slot in edi, and the key as its one stack word (only the low half
// is read, `mov cx,[esp+0x18]` at 0x004A0B41); caller-cleaned, answer in al.
NFS_PASS_ECX_EDX_EDI_CDECL_R(1, unsigned char, Fetch_4a0b10Call,
                             ([[maybe_unused]] unsigned key,
                              [[maybe_unused]] void* source,
                              [[maybe_unused]] unsigned lookup,
                              [[maybe_unused]] void* out),
                             0x004a0b10u)

}  // namespace

// 0x004A0B90, 61 bytes. On success the word goes to `out` as a float,
// `fld`/`fstp` at 0x004A0BB9: through the coprocessor, so a signalling
// not-a-number lands quiet; answers 1. Otherwise answers 0 and leaves
// `out` alone. cdecl, four words, bare `ret`, answer in al. No caller
// in the image.
unsigned char FetchFloat_4a0b90(void* source, unsigned lookup,
                                unsigned short key, float* out) {
    float slot;
    if (Fetch_4a0b10Call(key, source, lookup, &slot) == 0) {
        return 0;
    }
    long double wide;
    __asm__("flds %1" : "=t"(wide) : "m"(slot));
    *out = static_cast<float>(wide);
    return 1;
}

// 0x004A0C10, 63 bytes. The same, handing on the low 16 bits (`mov ax` /
// `mov [edx],ax`). No caller in the image.
unsigned char FetchShort_4a0c10(void* source, unsigned lookup,
                                unsigned short key, unsigned short* out) {
    unsigned short slot[2];
    if (Fetch_4a0b10Call(key, source, lookup, slot) == 0) {
        return 0;
    }
    *out = slot[0];
    return 1;
}

// 0x004A0D10, 61 bytes. The same, handing on the low byte (`mov al` /
// `mov [edx],al`). No caller in the image.
unsigned char FetchByte_4a0d10(void* source, unsigned lookup,
                               unsigned short key, unsigned char* out) {
    unsigned char slot[4];
    if (Fetch_4a0b10Call(key, source, lookup, slot) == 0) {
        return 0;
    }
    *out = slot[0];
    return 1;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a0b90, nfs::anim::FetchFloat_4a0b90);
NFS_DIAGNOSTIC_CODE(0x004a0b90, nfs::anim::FetchFloat_4a0b90);
NFS_BIND_CODE(0x004a0c10, nfs::anim::FetchShort_4a0c10);
NFS_DIAGNOSTIC_CODE(0x004a0c10, nfs::anim::FetchShort_4a0c10);
NFS_BIND_CODE(0x004a0d10, nfs::anim::FetchByte_4a0d10);
NFS_DIAGNOSTIC_CODE(0x004a0d10, nfs::anim::FetchByte_4a0d10);
