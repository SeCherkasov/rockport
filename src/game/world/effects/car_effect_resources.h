#pragma once

namespace nfs::world {

struct CarEffectEmitterTransform {
    using Word = unsigned __attribute__((may_alias));
    Word words[16];

    void ResetIdentity() volatile;
};
static_assert(sizeof(CarEffectEmitterTransform) == 0x40);

// Track-wide car-emitter pool, named effect keys and initial emitter state.
// The published storage is shared with existing render/effect consumers.
class CarEffectResources {
public:
    static void Initialize();
    static void InitializeEmitterDescriptors();
    static void* Shutdown();

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    alignas(16) static CarEffectEmitterTransform emitterTransform;
#endif

    static CarEffectEmitterTransform& EmitterMatrix() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return emitterTransform;
#else
        return *reinterpret_cast<CarEffectEmitterTransform*>(0x009b34b0u);
#endif
    }

private:
    static void HashEffectNames();
    static void ResetEmitterState();
};

}  // namespace nfs::world
