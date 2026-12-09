#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape4 {

// Twelve bytes holding two arguments and what the third points at
inline void* NFS_STDCALL AllocThreeFields(void* first, void* second,
                                          void** third) {
    unsigned* block = static_cast<unsigned*>(
        nfs::memory::PoolAlloc(0xcu, nullptr));
    if (block == nullptr) {
        return nullptr;
    }
    block[0] = reinterpret_cast<unsigned>(first);
    block[1] = reinterpret_cast<unsigned>(second);
    block[2] = reinterpret_cast<unsigned>(*third);
    return block;
}

// count * 5 << Shift bytes back to the small-block pool, and nothing at all for
// a null block. The tag is a name the pool keeps for its own accounting.
template <unsigned Shift, unsigned Tag>
void NFS_STDCALL FreeFiveScaled(void* block, unsigned count) {
    if (block == nullptr) {
        return;
    }
    nfs::memory::PoolFree(block, (count * 5u) << Shift,
                          reinterpret_cast<const char*>(Tag));
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x0041c370, nfs::shape4::AllocThreeFields);
NFS_DIAGNOSTIC_CODE(0x0041c370, nfs::shape4::AllocThreeFields);
NFS_BIND_CODE(0x00769c90, nfs::shape4::FreeFiveScaled<0x3u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x00769c90, nfs::shape4::FreeFiveScaled<0x3u, 0x0u>);

}  // namespace
