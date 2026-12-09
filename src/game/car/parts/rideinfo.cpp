#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/rideinfo.h"

#include <cstdint>

namespace nfs::frontend {

__attribute__((noipa))
void* NFS_THISCALL RideInfo::PartAt(const RideInfo* self, unsigned slot) {
    static_assert(offsetof(RideInfo, field_48) == 0x48);
    // Preserve the unchecked indexed load, including 32-bit address wrap.
    const auto cell = reinterpret_cast<std::uintptr_t>(self) +
                      offsetof(RideInfo, field_48) + slot * sizeof(void*);
    void* part;
    __builtin_memcpy(&part, reinterpret_cast<const void*>(cell), sizeof part);
    return part;
}

// 0x0050DE20, 20 bytes. Constructor: initialises through 0x00739A70
// (thiscall `ret 0x10`) with handle -1 and three zero words. Thiscall, no
// stack words, `ret`, answers this.
void* NFS_THISCALL Construct_50de20(void* self) {
    RideInfo::Initialize(static_cast<RideInfo*>(self), 0xffffffffu, 0, 0, 0);
    return self;
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050de20, nfs::frontend::Construct_50de20);
NFS_DIAGNOSTIC_CODE(0x0050de20, nfs::frontend::Construct_50de20);
NFS_BIND_CODE(0x00739c70, nfs::frontend::RideInfo::PartAt);
NFS_DIAGNOSTIC_CODE(0x00739c70, nfs::frontend::RideInfo::PartAt);
