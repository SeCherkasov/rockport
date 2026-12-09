#include "game/world/streaming/car_loader_pools.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned stride, unsigned count,
                          const char* name, unsigned flags);
}

namespace nfs::world {
constinit CarLoaderPools carLoaderPools{};

void CarLoaderPools::CreatePackPools() {
    static_cast<memory::SlotPool* volatile&>(texturePacks) = static_cast<memory::SlotPool*>(
        memory::OpenNamedPool_4662e0(0x18, 0x3c,
            reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B4A48)), 0));
    static_cast<memory::SlotPool* volatile&>(solidPacks) = static_cast<memory::SlotPool*>(
        memory::OpenNamedPool_4662e0(0x18, 0x3c,
            reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B4A2C)), 0));
}

void CarLoaderPools::CreateRecordPools() {
    static_cast<memory::SlotPool* volatile&>(skinLayers) = static_cast<memory::SlotPool*>(
        memory::OpenNamedPool_4662e0(0x10, 0x5dc,
            reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B4A10)), 0));
    static_cast<memory::SlotPool* volatile&>(rideInfos) = static_cast<memory::SlotPool*>(
        memory::OpenNamedPool_4662e0(0x6d4, 0x28,
            reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B49F4)), 0));
}

void CarLoaderPools::Initialize() {
    auto& pools = Shared();
    pools.CreatePackPools();
    pools.CreateRecordPools();
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0073a350, nfs::world::CarLoaderPools::Initialize);
NFS_DIAGNOSTIC_CODE(0x0073a350, nfs::world::CarLoaderPools::Initialize);
