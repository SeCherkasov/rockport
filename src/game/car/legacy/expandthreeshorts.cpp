#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

// ExpandThreeShorts, zPhysics.obj.

namespace nfs::car {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// Три подряд лежащих int16 объекта, каждый в float с общим множителем из
// .rdata (по 0x00890D60 лежит 0.001f). Знак сохраняется: оригинал берёт их
// через movsx и загружает fild как 32-битное целое.
template <unsigned Offset, auto Scale>
void NFS_THISCALL ExpandThreeShorts(void* self, float* result) {
    const float scale = *reinterpret_cast<const float*>(Scale.Address());
    for (unsigned i = 0; i < 3; ++i) {
        result[i] = static_cast<float>(At<short>(self, Offset + i * 2)) * scale;
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00668520, nfs::car::ExpandThreeShorts<0x10u, NFS_COPY_LOCATION(earlySharedFloat0p001)>);
NFS_DIAGNOSTIC_CODE(0x00668520, nfs::car::ExpandThreeShorts<0x10u, NFS_COPY_LOCATION(earlySharedFloat0p001)>);
