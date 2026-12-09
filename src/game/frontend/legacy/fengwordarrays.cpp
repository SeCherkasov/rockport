#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"



// Two register-argument helpers over arrays of words from zFEng.obj
// (the EA split puts both addresses there; their address neighbours are
// frontend/textleaves.cpp and frontend/animstate.cpp). Neither has a call
// site or a pointer left in the image.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005B0400, 20 bytes. The index of the first word equal to `key` among
// `count` words, or -1. Unsigned count (`test ecx,ecx; jbe`, `cmp eax,ecx;
// jb`). cdecl, bare `ret`, answer in eax.
int FindWordBody_5b0400(unsigned count, const unsigned* words,
                        unsigned key) {
    unsigned index = 0u;
    if (count != 0u) {
        do {
            if (words[index] == key) {
                return static_cast<int>(index);
            }
            ++index;
        } while (index < count);
    }
    return -1;
}

// 0x00652AD0 -- allocate (a jump to 0x007C66D0); cdecl, one word.
// 0x00652B10 -- free (a jump to 0x007C7250); cdecl, one word.

// 0x005B6FE0, 60 bytes. Widens the word array held at *slot by `extra`
// words: a new block of (count + extra) * 4 bytes from 0x00652AD0, the
// old count * 4 bytes copied in (`rep movsd` then `rep movsb`, the count
// read again after the allocation), the old block handed to 0x00652B10
// and the new one stored. cdecl, bare `ret`, nothing for the caller.
void GrowWordsBody_5b6fe0(unsigned* count, unsigned extra, void** slot) {
    void* const fresh = ::nfs::memory::runtime::Allocate(
        (*count + extra) << 2);
    ::nfs::CopyBlock(fresh, *slot, *count << 2);
    ::nfs::memory::runtime::Release(*slot);
    *slot = fresh;
}

}  // namespace

// Outside the unnamed namespace: a replacement declared inside one has no
// external symbol and `make abi` reports it missing from the module.

// The count in ecx, the array in esi, the key in edx (0x005B0402,
// 0x005B0406).
NFS_TAKE_ECX_ESI_EDX_CDECL_R(0, int, FindWord_5b0400,
                             ([[maybe_unused]] unsigned count,
                              [[maybe_unused]] const unsigned* words,
                              [[maybe_unused]] unsigned key),
                             FindWordBody_5b0400)

// The count holder in eax (`mov esi,eax; mov eax,[esi]`), the extra words
// in ecx (0x005B6FE6), the slot of the array pointer in ebx (0x005B6FF4).
NFS_TAKE_EAX_ECX_EBX_CDECL_R(0, void, GrowWords_5b6fe0,
                             ([[maybe_unused]] unsigned* count,
                              [[maybe_unused]] unsigned extra,
                              [[maybe_unused]] void** slot),
                             GrowWordsBody_5b6fe0)

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b0400, nfs::frontend::FindWord_5b0400);
NFS_DIAGNOSTIC_CODE(0x005b0400, nfs::frontend::FindWord_5b0400);
NFS_BIND_CODE(0x005b6fe0, nfs::frontend::GrowWords_5b6fe0);
NFS_DIAGNOSTIC_CODE(0x005b6fe0, nfs::frontend::GrowWords_5b6fe0);
