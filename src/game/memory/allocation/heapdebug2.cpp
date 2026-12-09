#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::memory {
namespace {

// 0x004642E0, 6 bytes: `mov byte [eax],0; xor eax,eax; ret`. The same
// "empty the caller's string, nothing written" as 0x004642F0
// (memory/heapdebug.cpp), but the string arrives in eax, outside any
// convention: the body reads [eax] having written nothing. No call site
// and no pointer to it remain in the image. cdecl, bare `ret`, answer 0.
int ClearFirstBody_4642e0(char* destination) {
    destination[0] = '\0';
    return 0;
}

}  // namespace

// Outside the unnamed namespace: a replacement declared inside one has no
// external symbol and `make abi` reports it missing from the module.
NFS_TAKE_EAX_CDECL_R(0, int, ClearFirst_4642e0,
                     ([[maybe_unused]] char* destination),
                     ClearFirstBody_4642e0)

}  // namespace nfs::memory

NFS_BIND_CODE(0x004642e0, nfs::memory::ClearFirst_4642e0);
NFS_DIAGNOSTIC_CODE(0x004642e0, nfs::memory::ClearFirst_4642e0);
