#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// The whole-word typed readers over 0x004A0B10, next to
// anim/typedfetch2.cpp: three copies of one body, byte for byte, which
// differ only in the type the caller expected. The original uses its own
// key argument slot as the output word (`lea edi,[esp+0x18]` right after
// three pushes); a local word is the same scratch. With them the direct
// form 0x004A0D90, which hands the caller's own output slot on.

namespace nfs::anim {
namespace {

// 0x004A0B10 takes the object in ecx, the lookup argument in edx and the
// output slot in edi, and the key as its one stack word (only the low half
// is read); caller-cleaned, answer in al.
NFS_PASS_ECX_EDX_EDI_CDECL_R(1, unsigned char, Fetch_4a0b10Call3,
                             ([[maybe_unused]] unsigned key,
                              [[maybe_unused]] void* source,
                              [[maybe_unused]] unsigned lookup,
                              [[maybe_unused]] void* out),
                             0x004a0b10u)

}  // namespace

// 0x004A0C50, 0x004A0C90 and 0x004A0D50, 61 bytes each. Hand on the whole
// fetched word (`mov eax,[esp+0x14]` / `mov [edx],eax`) and answer 1;
// answer 0 and leave `out` alone when 0x004A0B10 fails. The address is the
// template parameter only so that each copy is its own body. cdecl, four
// words, bare `ret`, answer in al. No caller in the image.
template <unsigned Address>
unsigned char FetchWhole(void* source, unsigned lookup, unsigned short key,
                         unsigned* out) {
    unsigned slot;
    if (Fetch_4a0b10Call3(key, source, lookup, &slot) == 0) {
        return 0;
    }
    *out = slot;
    return 1;
}

// 0x004A0D90, 38 bytes. Hands the source, the lookup and `out` straight to
// 0x004A0B10, the key's low half in a local word, and answers its al. The
// original then stores the local's address into its own fourth argument
// slot (`mov [esp+0x18],esp`) after edi has taken the slot's value; that
// store is dead (a cdecl callee owns its argument slots) and is not
// reproduced. cdecl, four words, bare `ret`. No caller in the image.
unsigned char FetchDirect_4a0d90(void* source, unsigned lookup,
                                 unsigned short key, void* out) {
    return Fetch_4a0b10Call3(key, source, lookup, out);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a0c50, nfs::anim::FetchWhole<0x004a0c50u>);
NFS_DIAGNOSTIC_CODE(0x004a0c50, nfs::anim::FetchWhole<0x004a0c50u>);
NFS_BIND_CODE(0x004a0c90, nfs::anim::FetchWhole<0x004a0c90u>);
NFS_DIAGNOSTIC_CODE(0x004a0c90, nfs::anim::FetchWhole<0x004a0c90u>);
NFS_BIND_CODE(0x004a0d50, nfs::anim::FetchWhole<0x004a0d50u>);
NFS_DIAGNOSTIC_CODE(0x004a0d50, nfs::anim::FetchWhole<0x004a0d50u>);
NFS_BIND_CODE(0x004a0d90, nfs::anim::FetchDirect_4a0d90);
NFS_DIAGNOSTIC_CODE(0x004a0d90, nfs::anim::FetchDirect_4a0d90);
