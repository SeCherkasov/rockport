#pragma once

#include <cstddef>
#include "game/math/transforms/transform.h"

namespace nfs::anim {
struct AnimationSpace;
struct BasicWorldEntityEntries;
struct BasicWorldEntityDefinition {
    unsigned volatile key;
    unsigned volatile flags;
    unsigned volatile unknown08;
    unsigned unknown0c;
    math::Matrix4 transform;
    unsigned modelNames[4];
};

// This scene entity has a 0x18-byte allocation; it is not CWorldAnimEntity.
struct __attribute__((may_alias)) CBasicWorldAnimEntity {
    void** volatile table;
    unsigned volatile key;
    unsigned volatile flags;
    void* volatile spaceNode;
    void* volatile model;
    unsigned char volatile placementEnabled;
    unsigned char unknown15[3];

    unsigned GetKey() const;
    unsigned GetFlags() const;
    AnimationSpace* GetSpace() const;
    void* GetModel() const;
    // Shared playback-table slots are intentionally empty for a static entity.
    void Restart(unsigned elapsedWord);
    void Update(unsigned elapsedWord);

    CBasicWorldAnimEntity* Initialize();
    void Cleanup();
    void Destroy();
    bool Configure(BasicWorldEntityDefinition* description, void* parent);
    CBasicWorldAnimEntity* Delete(unsigned flags);

private:
    struct Configuration;
    struct Destruction;
    bool ConfigureArguments(volatile unsigned* words);
    void ReleaseModel(void* capturedModel);
    CBasicWorldAnimEntity* DeleteArgument(const volatile unsigned& flags);
    friend struct BasicWorldEntityEntries;
};

static_assert(sizeof(CBasicWorldAnimEntity) == 0x18);
static_assert(offsetof(CBasicWorldAnimEntity, placementEnabled) == 0x14);
}  // namespace nfs::anim
