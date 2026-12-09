#include "game/render/particles/emittergroup.h"
#include "game/race/placements/gameplay_trigger.h"

#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void CrossIntoFirst(float*, const float*, const float*);
float* MultiplyAdd3IntoFirst(float*, const float*, const float*, float);
}
namespace nfs::render {
}
namespace nfs::race {

namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}

void GameplayTrigger::PlaceEmitters() {
    auto& storage = *static_cast<volatile GameplayTrigger*>(this);
    void* label = object.attributes.ValuePointer(0x5ef34802u, 0);
    if (label == nullptr) {
        label = attrib::DefaultValuePtr(4);
    }
    const char* const name = *static_cast<const char* const*>(label);
    if (name == nullptr || *name == '\0') {
        return;
    }
    // The native copy precedes the width lookup and preserves all raw bits.
    const unsigned baseWords[3] = {storage.placement.position.x,
                                  storage.placement.position.y,
                                  storage.placement.position.z};
    float base[3];
    __builtin_memcpy(base, baseWords, sizeof(base));
    void* width = object.attributes.ValuePointer(0x394abbc6u, 0);
    if (width == nullptr) {
        width = attrib::DefaultValuePtr(4);
    }
    float half;
    unsigned short status;
    // Native FST32 retains ST0 for FCOMP; do not compare a rounded reload.
    asm volatile("flds %2; fsts %0; fcomps %3; fnstsw %%ax"
                 : "=m"(half), "=a"(status)
                 : "m"(*static_cast<const float*>(width)),
                   "m"(NFS_OBJ(sharedFloatZero))
                 : "st", "memory");
    if ((status & 0x4100u) == 0) {
        const float up[3] = {0.0f, 1.0f, 0.0f};
        float across[3];
        math::CrossIntoFirst(across, up, reinterpret_cast<const float*>(&placement.direction));
        // Each native multiply has its own float store before the provider.
        for (unsigned index = 0; index < 3; ++index) {
            asm volatile("flds %1; fmuls %2; fstps %0"
                         : "=m"(across[index])
                         : "m"(across[index]), "m"(half) : "st", "memory");
        }
        float left[3], right[3];
        math::MultiplyAdd3IntoFirst(left, base, across, -1.0f);
        math::MultiplyAdd3IntoFirst(right, base, across, 1.0f);
        storage.emitterGroups[0] = SpawnEmitter(name, left);
        storage.emitterGroups[1] = SpawnEmitter(name, right);
    } else {
        // The second slot is deliberately untouched in the single-label case.
        storage.emitterGroups[0] = SpawnEmitter(name, base);
    }
}

void GameplayTrigger::EnableEmitters(unsigned char enable) {
    auto& storage = *static_cast<volatile GameplayTrigger*>(this);
    for (unsigned index = 0; index < 2; ++index) {
        void* const group = storage.emitterGroups[index];
        if (group != nullptr) {
            if (enable != 0) {
                reinterpret_cast<::nfs::render::EmitterGroup*>(group)->EnableEmission();
            } else {
                reinterpret_cast<::nfs::render::EmitterGroup*>(group)->DisableEmission();
            }
        }
    }
}

void GameplayTrigger::RefreshEmitters() {
    ReleaseEmitters();
    PlaceEmitters();
    EnableEmitters(static_cast<volatile GameplayTrigger*>(this)->active);
}
}  // namespace nfs::race
