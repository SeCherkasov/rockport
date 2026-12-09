#pragma once

#include "game/math/transforms/transform.h"
#include <cstddef>

namespace nfs::anim {
struct CAnimCtrl;
struct CharacterEntityEntries;
struct CharacterEntityDefinition;
struct CharacterEntitySpace;

// The constructor observes this prefix and leaves +1b and +1c untouched.
struct __attribute__((may_alias)) CBasicCharacterAnimEntity {
    union { void** volatile table; unsigned field_0; };
    union { unsigned volatile key; unsigned field_4; };
    union { unsigned volatile flags; unsigned field_8; };
    union { CharacterEntitySpace* volatile spaceNode; void* field_c; };
    union { void* volatile model; void* field_10; };
    union { CAnimCtrl* volatile controller; void* field_14; };
    union { unsigned char volatile groundSnapEnabled; unsigned char field_18; };
    union { unsigned char volatile groundHeightKnown; unsigned char field_19; };
    union { unsigned char volatile markerEnabled; unsigned char volatile unknown1a; unsigned char field_1a; };
    unsigned char pad_1b[1];
    union { float volatile groundHeight; unsigned volatile groundHeightWord; float field_1c; };
    union { int volatile attachmentKind; int field_20; };
    union { unsigned volatile unknown24; unsigned field_24; };
    union { unsigned volatile unknown28; unsigned field_28; };
    union { unsigned volatile unknown2c; unsigned field_2c; };

    unsigned GetKey() const;
    unsigned GetFlags() const;
    CharacterEntitySpace* GetSpace() const;
    void* GetModel() const;

    CBasicCharacterAnimEntity* Initialize();
    bool Configure(CharacterEntityDefinition* description, void* parent);
    void Cleanup();
    void Destroy();
    CBasicCharacterAnimEntity* Delete(unsigned flags);
    void Restart(unsigned elapsedWord);
    void Update(unsigned elapsedWord);
    void Render(void* sink, int quiet);
    // The final transform writes four words to the caller's buffer.
    void FindWorldBonePosition(int index, float* output);

private:
    struct Configuration;
    bool ConfigureArguments(const volatile unsigned* words);
    void CreateSpace(const volatile unsigned* words);
    void CreateController(CharacterEntityDefinition* description, void* pool);
    bool BindChannels(CharacterEntityDefinition* description, void*& capturedPart,
                      volatile bool& started);
    void ConfigureGround();
    void UpdateArgument(const volatile unsigned& elapsedWord);
    void UpdateGround();
    void ApplyFrame(unsigned char* frame, CharacterEntitySpace* captured, bool followsFrame);
    void UpdateVelocity(const volatile unsigned& elapsedWord, const unsigned* previous);
    void RenderArguments(const volatile unsigned* words);
    void** PrepareRestart();
    void FindWorldBonePositionArguments(const volatile unsigned* words);
    CBasicCharacterAnimEntity* DeleteArgument(const volatile unsigned& flags);
    friend struct CharacterEntityEntries;
};
struct __attribute__((may_alias)) CharacterEntitySpace {
    unsigned char unknown00[0x20];
    union {
        math::Matrix4 worldTransform;
        struct { unsigned char unknown20[0x38]; union { float volatile baseHeight; unsigned volatile baseHeightWord; }; unsigned char unknown5c[4]; };
    };
    union {
        math::Matrix4 transform;
        struct {
            unsigned char unknown60[0x30];
            union { float volatile position[3]; unsigned volatile positionWords[3]; };
            unsigned unknown9c;
        };
    };
    unsigned char unknowna0[0x10];
    union { float volatile velocity[3]; unsigned volatile velocityWords[3]; };
    unsigned char unknownbc[0x24];
    unsigned volatile flags;
    unsigned char unknowne4[0x10];
    unsigned volatile dirty;
    void* volatile poseFrame;
};
struct __attribute__((may_alias)) CharacterEntityDefinition {
    unsigned volatile key;
    unsigned volatile flags;
    unsigned volatile unknown08;
    unsigned volatile options;
    math::Matrix4 transform;
    unsigned modelNames[4];
    unsigned volatile channels[3];
    unsigned volatile initialChannel;
    unsigned volatile skeleton;
    unsigned volatile speedWord;
    float volatile firstBlendSpan;
    unsigned unknown7c;
    int volatile firstFrame;
    int volatile lastFrame;
};
static_assert(sizeof(CBasicCharacterAnimEntity) == 0x30);
static_assert(offsetof(CharacterEntitySpace, baseHeight) == 0x58);
static_assert(offsetof(CharacterEntitySpace, transform) == 0x60);
static_assert(offsetof(CharacterEntitySpace, flags) == 0xe0);
static_assert(offsetof(CharacterEntitySpace, dirty) == 0xf4);
static_assert(offsetof(CharacterEntitySpace, position) == 0x90);
static_assert(offsetof(CharacterEntitySpace, velocity) == 0xb0);
static_assert(offsetof(CharacterEntitySpace, poseFrame) == 0xf8);
static_assert(offsetof(CharacterEntityDefinition, modelNames) == 0x50);
static_assert(offsetof(CharacterEntityDefinition, skeleton) == 0x70);
static_assert(offsetof(CharacterEntityDefinition, lastFrame) == 0x84);
static_assert(offsetof(CBasicCharacterAnimEntity, field_0) == 0x0);
static_assert(offsetof(CBasicCharacterAnimEntity, field_4) == 0x4);
static_assert(offsetof(CBasicCharacterAnimEntity, field_8) == 0x8);
static_assert(offsetof(CBasicCharacterAnimEntity, field_c) == 0xc);
static_assert(offsetof(CBasicCharacterAnimEntity, field_10) == 0x10);
static_assert(offsetof(CBasicCharacterAnimEntity, field_14) == 0x14);
static_assert(offsetof(CBasicCharacterAnimEntity, field_18) == 0x18);
static_assert(offsetof(CBasicCharacterAnimEntity, field_19) == 0x19);
static_assert(offsetof(CBasicCharacterAnimEntity, field_1a) == 0x1a);
static_assert(offsetof(CBasicCharacterAnimEntity, field_1c) == 0x1c);
static_assert(offsetof(CBasicCharacterAnimEntity, field_20) == 0x20);
static_assert(offsetof(CBasicCharacterAnimEntity, field_24) == 0x24);
static_assert(offsetof(CBasicCharacterAnimEntity, field_28) == 0x28);
static_assert(offsetof(CBasicCharacterAnimEntity, field_2c) == 0x2c);
}  // namespace nfs::anim
