#include "core/hook.h"
#include "core/original.h"
#include "game/ai/goals/aiaction.h"
#include "game/memory/legacy/memory.h"

namespace nfs::ai {

template <unsigned Size, unsigned Second, unsigned Ctor>
void* ConstructPooled(unsigned first) {
    void* const block = memory::PoolAlloc(Size, nullptr);
    if (block == nullptr) {
        return nullptr;
    }
    return ConstructPooledTarget<Ctor, Second>(block, first);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00428290,
            nfs::ai::ConstructPooled<0x64, 0x3f800000, 0x00421cf0>);
NFS_DIAGNOSTIC_CODE(0x00428290,
            nfs::ai::ConstructPooled<0x64, 0x3f800000, 0x00421cf0>);
NFS_BIND_CODE(0x0042ef20,
            nfs::ai::ConstructPooled<0xb0, 0x00000000, 0x0042ede0>);
NFS_DIAGNOSTIC_CODE(0x0042ef20,
            nfs::ai::ConstructPooled<0xb0, 0x00000000, 0x0042ede0>);
