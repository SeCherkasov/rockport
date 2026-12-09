#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// More typed readers over 0x004A0B10, next to anim/typedfetch.cpp: the
// signed twins of FetchShort_4a0c10 and FetchByte_4a0d10. The original
// uses its own key argument slot as the output word (`lea edi,[esp+0x18]`
// right after three pushes); a local word is the same scratch.

namespace nfs::anim {
namespace {

// 0x004A0B10 takes the object in ecx, the lookup argument in edx and the
// output slot in edi, and the key as its one stack word (only the low half
// is read, `mov cx,[esp+0x18]` at 0x004A0B41); caller-cleaned, answer in al.
NFS_PASS_ECX_EDX_EDI_CDECL_R(1, unsigned char, Fetch_4a0b10Call2,
                             ([[maybe_unused]] unsigned key,
                              [[maybe_unused]] void* source,
                              [[maybe_unused]] unsigned lookup,
                              [[maybe_unused]] void* out),
                             0x004a0b10u)

}  // namespace

// 0x004A0BD0, 63 bytes. Hands on the low 16 bits of the fetched word
// (`mov ax,[esp+0x14]` / `mov [edx],ax`) and answers 1; answers 0 and
// leaves `out` alone when 0x004A0B10 fails. cdecl, four words, bare
// `ret`, answer in al. No caller in the image.
unsigned char FetchWord_4a0bd0(void* source, unsigned lookup,
                               unsigned short key, short* out) {
    short slot[2];
    if (Fetch_4a0b10Call2(key, source, lookup, slot) == 0) {
        return 0;
    }
    *out = slot[0];
    return 1;
}

// 0x004A0CD0, 61 bytes. The same, handing on the low byte (`mov al,
// [esp+0x14]` / `mov [edx],al`). No caller in the image.
unsigned char FetchSignedByte_4a0cd0(void* source, unsigned lookup,
                                     unsigned short key, signed char* out) {
    signed char slot[4];
    if (Fetch_4a0b10Call2(key, source, lookup, slot) == 0) {
        return 0;
    }
    *out = slot[0];
    return 1;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a0bd0, nfs::anim::FetchWord_4a0bd0);
NFS_DIAGNOSTIC_CODE(0x004a0bd0, nfs::anim::FetchWord_4a0bd0);
NFS_BIND_CODE(0x004a0cd0, nfs::anim::FetchSignedByte_4a0cd0);
NFS_DIAGNOSTIC_CODE(0x004a0cd0, nfs::anim::FetchSignedByte_4a0cd0);
