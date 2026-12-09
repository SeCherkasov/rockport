#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::ai {

namespace {

using CtorFn3 = void* NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                   unsigned);

}  // namespace

template <unsigned Size, unsigned Ctor>
void* ConstructPooled3(unsigned first, unsigned second, unsigned third) {
    void* const block = memory::PoolAlloc(Size, nullptr);
    if (block == nullptr) {
        return nullptr;
    }
    void* const built =
        CodeAt<CtorFn3>(Ctor)(block, first, second, third, 0);
    if (built == nullptr) {
        return nullptr;
    }
    return static_cast<unsigned char*>(built) + 0x2c;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0043cd20,
            nfs::ai::ConstructPooled3<0x15c, 0x0043c8b0>);
NFS_DIAGNOSTIC_CODE(0x0043cd20,
            nfs::ai::ConstructPooled3<0x15c, 0x0043c8b0>);
