#pragma once

#include "game/math/transforms/transform.h"
#include <cstddef>

namespace nfs::anim {
struct CWorldAnimCtrl;
struct WorldEntityEntries;
struct WorldEntityDefinition;
struct WorldEntityContext;
struct WorldEntitySpace;
struct WorldEntityModel;

// Only the prefix observed by this owner's methods is described. Its pool
// controls the allocation extent; the constructor leaves +18 and +20 alone.
struct __attribute__((may_alias)) CWorldAnimEntity {
    union { void** volatile table; void* volatile field_0; };
    union { unsigned volatile key; unsigned volatile field_4; };
    union { unsigned volatile flags; unsigned volatile field_8; };
    union { WorldEntitySpace* volatile spaceNode; void* volatile field_c; };
    union { WorldEntityModel* volatile model; void* volatile field_10; };
    union { CWorldAnimCtrl* volatile controller; void* volatile field_14; };
    union { WorldEntityDefinition* volatile definition; void* volatile field_18; };
    union { unsigned volatile kind; unsigned volatile field_1c; };
    union { WorldEntityContext* volatile context; void* volatile field_20; };

    unsigned GetKey() const;
    unsigned GetFlags() const;
    WorldEntitySpace* GetSpace() const;
    WorldEntityModel* GetModel() const;

    CWorldAnimEntity* Initialize();
    void Destroy();
    bool Configure(WorldEntityDefinition* description, void* parent);
    void Cleanup();
    void Rewind(unsigned elapsedWord);
    void Update(unsigned elapsedWord);
    CWorldAnimEntity* Delete(unsigned flags);

private:
    struct Configuration;
    bool ConfigureArguments(volatile unsigned* words);
    void CreateSpace(WorldEntityDefinition* description, volatile unsigned* words);
    void CreateController(WorldEntityDefinition* description);
    void BindChannels(WorldEntityDefinition* description, volatile unsigned* words);
    void ConfigurePlayback(WorldEntityDefinition* description, volatile unsigned* words,
                           CWorldAnimCtrl* captured);
    void ReleaseController(CWorldAnimCtrl* captured);
    void** PrepareRewind();
    void UpdateArgument(const volatile unsigned& elapsedWord);
    CWorldAnimEntity* DeleteArgument(const volatile unsigned& flags);
    friend struct WorldEntityEntries;
};

struct __attribute__((may_alias)) WorldEntitySpace {
    unsigned char unknown00[0x60];
    math::Matrix4 transform;
    unsigned char unknowna0[0x40];
    unsigned volatile flags;
    unsigned char unknowne4[0x10];
    unsigned volatile dirty;
    unsigned volatile poseDirty;
};
struct __attribute__((may_alias)) WorldEntityModel {
    unsigned char unknown00[0x28];
    unsigned char volatile visible;
};
struct __attribute__((may_alias)) WorldEntityVisibility {
    unsigned char unknown00[8];
    int volatile index;
};
struct __attribute__((may_alias)) WorldEntityContext {
    unsigned char unknown00[0x24];
    WorldEntityVisibility* volatile visibility;
};
struct __attribute__((may_alias)) WorldEntityAnimation {
    unsigned char unknown00[0xc];
    unsigned volatile flags;
    unsigned volatile speedWord;
    float volatile firstBlendSpan;
    float volatile secondBlendSpan;
    unsigned short volatile firstFrame;
    unsigned short volatile lastFrame;
    unsigned volatile firstOverride;
    unsigned volatile secondOverride;
};
struct __attribute__((may_alias)) WorldEntityDefinition {
    unsigned volatile key;
    unsigned volatile flags;
    unsigned volatile kind;
    unsigned volatile modelName;
    unsigned volatile modelVariant;
    unsigned volatile modelSkin;
    unsigned char unknown18[8];
    unsigned volatile modelComparison;
    unsigned volatile channelSeed;
    unsigned char volatile channels;
    unsigned char unknown29[3];
    WorldEntityAnimation* volatile animation;
    math::Matrix4 transform;
};
static_assert(sizeof(CWorldAnimEntity) == 0x24);
static_assert(offsetof(CWorldAnimEntity, field_0) == 0);
static_assert(offsetof(CWorldAnimEntity, field_4) == 4);
static_assert(offsetof(CWorldAnimEntity, field_8) == 8);
static_assert(offsetof(CWorldAnimEntity, field_c) == 0xc);
static_assert(offsetof(CWorldAnimEntity, field_10) == 0x10);
static_assert(offsetof(CWorldAnimEntity, field_14) == 0x14);
static_assert(offsetof(CWorldAnimEntity, field_18) == 0x18);
static_assert(offsetof(CWorldAnimEntity, field_1c) == 0x1c);
static_assert(offsetof(CWorldAnimEntity, field_20) == 0x20);
static_assert(sizeof(WorldEntityDefinition) == 0x70);
static_assert(offsetof(WorldEntityDefinition, animation) == 0x2c);
static_assert(offsetof(WorldEntityDefinition, transform) == 0x30);
static_assert(offsetof(WorldEntityAnimation, flags) == 0xc);
static_assert(offsetof(WorldEntityAnimation, lastFrame) == 0x1e);
static_assert(offsetof(WorldEntitySpace, flags) == 0xe0);
static_assert(offsetof(WorldEntitySpace, dirty) == 0xf4);
static_assert(offsetof(WorldEntitySpace, poseDirty) == 0xf8);
}  // namespace nfs::anim
