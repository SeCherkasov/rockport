#include "core/hook.h"
#include "core/original.h"

// The service block cleared by net/serviceopen.cpp before it opens.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00848540, 25 bytes. Clears the first byte of the two texts at +0x1D4
// and +0x2D4 and the word at +0x4DC; eax keeps the block. Called from
// 0x00839EB0. cdecl, one word, `ret`.
void* Clear_848540(void* block) {
    At<unsigned char>(block, 0x1d4) = 0;
    At<unsigned char>(block, 0x2d4) = 0;
    At<unsigned>(block, 0x4dc) = 0;
    return block;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00848540, nfs::net::Clear_848540);
NFS_DIAGNOSTIC_CODE(0x00848540, nfs::net::Clear_848540);
