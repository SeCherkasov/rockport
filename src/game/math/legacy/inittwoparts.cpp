#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape11 {

// The same work is done twice over, on the object and on a part of it that lies
// a fixed distance in.
template <unsigned Target, unsigned Second>
void InitTwoParts(unsigned char* a, void* b) {
    CodeAt<void(void*, void*, unsigned, unsigned)>(Target)(a, b, 0u, 0u);
    CodeAt<void(void*, void*, unsigned, unsigned)>(Target)(a + Second, b,
                                                               0u, 0u);
}

}  // namespace nfs::shape11

namespace {

NFS_BIND_CODE(0x00651ae0, nfs::shape11::InitTwoParts<0x6519e0u, 0x2cu>);
NFS_DIAGNOSTIC_CODE(0x00651ae0, nfs::shape11::InitTwoParts<0x6519e0u, 0x2cu>);

}  // namespace
