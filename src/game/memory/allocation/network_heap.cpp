#include "game/memory/allocation/network_heap.h"

#include <bit>

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/allocation/heap.h"
#include "game/net/original_data/objects.h"

namespace nfs::memory {

void* AllocateNetworkBlock(unsigned size) {
    auto& requests = *reinterpret_cast<unsigned*>(NFS_AT(data_00905E14));
    ++requests;
    const unsigned pool = std::bit_cast<int>(size) > 0x3e800 ? 0u : 8u;
    return HeapAlloc(size, pool);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x0078af30, nfs::memory::AllocateNetworkBlock);
NFS_DIAGNOSTIC_CODE(0x0078af30, nfs::memory::AllocateNetworkBlock);
