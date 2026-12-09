#include "game/ai/pursuit/aiperpvehicle.h"
#include "core/hook.h"

namespace nfs::ai {
// The cause interface is the existing +0x760 part. This is only the external
// thiscall boundary; the complete policy belongs to AIPerpVehicle.
unsigned NFS_THISCALL PerpExplosionEntry(void* part, void* blast, void* other) {
    auto* const owner = reinterpret_cast<AIPerpVehicle*>(
        static_cast<unsigned char*>(part) - 0x760);
    return owner->OnCausedExplosion(blast, other);
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x004163f0, nfs::ai::PerpExplosionEntry);
NFS_DIAGNOSTIC_CODE(0x004163f0, nfs::ai::PerpExplosionEntry);
