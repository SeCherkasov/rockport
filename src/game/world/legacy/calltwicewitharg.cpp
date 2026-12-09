#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape10 {

// The argument goes to two functions in turn, and the second one's answer is
// the answer.
template <unsigned First, unsigned Second>
unsigned CallTwiceWithArg(void* a) {
    CodeAt<void(void*)>(First)(a);
    return CodeAt<unsigned(void*)>(Second)(a);
}

}  // namespace nfs::shape10

namespace {

NFS_BIND_CODE(0x0075c4b0, nfs::shape10::CallTwiceWithArg<0x744d80u, 0x75b1e0u>);
NFS_DIAGNOSTIC_CODE(0x0075c4b0, nfs::shape10::CallTwiceWithArg<0x744d80u, 0x75b1e0u>);

}  // namespace
