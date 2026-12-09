#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::sim {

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

}  // namespace nfs::sim

NFS_BIND_CODE(0x006faec0,
            nfs::sim::ConstructPooled3<0x90, 0x006f9b10>);
NFS_DIAGNOSTIC_CODE(0x006faec0,
            nfs::sim::ConstructPooled3<0x90, 0x006f9b10>);
NFS_BIND_CODE(0x006fd280,
            nfs::sim::ConstructPooled3<0x8c, 0x006fca30>);
NFS_DIAGNOSTIC_CODE(0x006fd280,
            nfs::sim::ConstructPooled3<0x8c, 0x006fca30>);
