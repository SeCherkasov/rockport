#pragma once

#include <cstddef>

namespace nfs::platform::render { struct Material; }

namespace nfs::render {

// Proven prefixes of streamed lighting data; allocation sizes are unknown.
struct __attribute__((may_alias)) LightRecord {
    unsigned volatile kind;
    float volatile heading;
    float volatile pitch;
    float volatile colour[3];
    float volatile intensity;
};
static_assert(sizeof(LightRecord) == 0x1c);
static_assert(offsetof(LightRecord, colour) == 0x0c);
static_assert(offsetof(LightRecord, intensity) == 0x18);

struct __attribute__((may_alias)) LightRig {
    unsigned char unk_00[0x20];
    LightRecord lights[3];
    unsigned char unk_74[0x0c];
    float volatile position[3];
};
static_assert(offsetof(LightRig, lights) == 0x20);
static_assert(offsetof(LightRig, position) == 0x80);

// The built-in presets have a full 0xa0-byte stride. Streamed rigs
// keep their existing prefix type because their full size is not known.
struct LightRigPreset {
    LightRig rig;
    unsigned unk_8c[5];
};
static_assert(offsetof(LightRigPreset, rig) == 0);
static_assert(offsetof(LightRigPreset, unk_8c) == 0x8c);
static_assert(sizeof(LightRigPreset) == 0xa0);

enum class LightRigPresetId : unsigned {
    Default,
    Garage4,
    Garage5,
    Garage3,
    GarageDefault,
    Garage2,
    World,
    Count,
};

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern LightRigPreset lightRigPresets[static_cast<unsigned>(LightRigPresetId::Count)];
}
#endif

LightRigPreset& ResolveProfileLightRigPreset(LightRigPresetId id, LightRigPreset& baseline);

inline LightRigPreset& GetLightRigPreset(LightRigPresetId id) {
    const auto index = static_cast<unsigned>(id);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return ResolveProfileLightRigPreset(id, detail::lightRigPresets[index]);
#else
    return ResolveProfileLightRigPreset(id,
        *reinterpret_cast<LightRigPreset*>(0x008f2ab0u + index * sizeof(LightRigPreset)));
#endif
}

// The live dynamic rig and its restore template use the same 0xa0-byte
// record. The update routines copy raw words; the lighting reader uses LightRig.
struct DynamicLightRig {
    unsigned unk_00[8];
    unsigned lightWords[3][7];
    unsigned unk_74[3];
    unsigned positionWords[3];
    unsigned unk_8c;
    unsigned activeSlots;
    unsigned unk_94[3];

    LightRig* View() { return reinterpret_cast<LightRig*>(this); }
};
static_assert(offsetof(DynamicLightRig, lightWords) == offsetof(LightRig, lights));
static_assert(offsetof(DynamicLightRig, positionWords) == offsetof(LightRig, position));
static_assert(offsetof(DynamicLightRig, activeSlots) == 0x90);
static_assert(sizeof(DynamicLightRig) == 0xa0);

struct DynamicLightRigBank {
    DynamicLightRig scene;
    DynamicLightRig restore;
};
static_assert(offsetof(DynamicLightRigBank, restore) == 0xa0);
static_assert(sizeof(DynamicLightRigBank) == 0x140);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern DynamicLightRigBank dynamicLightRigs;
}
#endif

inline DynamicLightRigBank& DynamicLightRigs() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::dynamicLightRigs;
#else
    return *reinterpret_cast<DynamicLightRigBank*>(0x008f2f10u);
#endif
}

struct LightContextPlacement {
    unsigned worldMode;
    const volatile float& nearLimit;
    const volatile float& farLimit;
};
struct DirectionalLightRuntime;
// Reset 4FC6C0 and frame allocation 5029F0 establish the complete 0x130 bytes.
struct __attribute__((may_alias)) LightContext {
    unsigned volatile disabled;
    unsigned char unk_04[0x0c];
    unsigned volatile colourWords[4][4];
    unsigned volatile directionWords[4][4];
    unsigned volatile viewWords[16];
    union {
        unsigned volatile offsetWords[4];
        float volatile offsetValues[4];
    };
    unsigned volatile unk_e0[4];
    unsigned volatile environmentWords[16];

    void Reset();
    LightContext& CopyFrom(const LightContext& source);
    void RotateFrom(LightContext& source, const void* basis);
    int Place(const void* basis,const void* secondBasis,const float* point,
              const LightContextPlacement& placement);
    static int Clone(LightContext& context,const void* basis,const void* view,
                     const float* point,LightContext& source,const LightContextPlacement& placement);
    static int Initialize(LightContext* context,LightRig* rig,const void* basis,
                          const void* view,const float* point,const void* lightBasis,
                          const LightContextPlacement&,DirectionalLightRuntime&);
#if defined(__i386__)
    int Place(const void* basis, const void* secondBasis, const float* point);
    static int Initialize(LightContext* context, LightRig* rig, void* basis,
                          const void* view, const float* point, void* object);
    static int Clone(LightContext& context, const void* basis, const void* view,
                     const float* point, LightContext& source);
#endif
};
static_assert(offsetof(LightContext, colourWords) == 0x10);
static_assert(offsetof(LightContext, directionWords) == 0x50);
static_assert(offsetof(LightContext, viewWords) == 0x90);
static_assert(offsetof(LightContext, offsetWords) == 0xd0);
static_assert(offsetof(LightContext, unk_e0) == 0xe0);
static_assert(offsetof(LightContext, environmentWords) == 0xf0);
static_assert(sizeof(LightContext) == 0x130);

struct __attribute__((may_alias)) LightShaderParameters {
#if defined(__i386__)
    unsigned char unk_00[0x74];
#endif
    void* volatile colourVector;
#if defined(__i386__)
    unsigned char unk_78[0x18c];
#endif
    void* volatile ambientColour;
#if defined(__i386__)
    unsigned char unk_208[0x1dc];
#endif
    void* volatile environmentCube;
#if defined(__i386__)
    unsigned char unk_3e8[0x24];
#endif
    void* volatile packedColour;
#if defined(__i386__)
    unsigned char unk_410[0x524];
#endif
    void* volatile lightColours;
#if defined(__i386__)
    unsigned char unk_938[0x24];
#endif
    void* volatile lightDirections;
#if defined(__i386__)
    unsigned char unk_960[0x18c];
#endif
    void* volatile reflectionTexture;
#if defined(__i386__)
    unsigned char unk_af0[0x9c];
#endif
    void* volatile shadowColourTexture;
#if defined(__i386__)
    unsigned char unk_b90[0x74];
#endif
    void* volatile shadowTexture;
#if defined(__i386__)
    unsigned char unk_c08[0x24];
#endif
    void* volatile shadowShare;
#if defined(__i386__)
    unsigned char unk_c30[0x24];
#endif
    void* volatile shadowProjection;
#if defined(__i386__)
    unsigned char unk_c58[0x24];
#endif
    void* volatile sceneColour;
#if defined(__i386__)
    unsigned char unk_c80[0x74];
#endif
    void* volatile sharedScalar;
#if defined(__i386__)
    unsigned char unk_cf8[0x27c];
#endif
    void* volatile sharedTexture;
#if defined(__i386__)
    unsigned char unk_f78[0x24];
#endif
    void* volatile directionVector;
};
#if defined(__i386__)
static_assert(offsetof(LightShaderParameters, packedColour) == 0x40c);
static_assert(offsetof(LightShaderParameters, ambientColour) == 0x204);
static_assert(offsetof(LightShaderParameters, lightColours) == 0x934);
static_assert(offsetof(LightShaderParameters, lightDirections) == 0x95c);
static_assert(offsetof(LightShaderParameters, environmentCube) == 0x3e4);
static_assert(offsetof(LightShaderParameters, shadowColourTexture) == 0xb8c);
static_assert(offsetof(LightShaderParameters, shadowProjection) == 0xc54);
static_assert(offsetof(LightShaderParameters, sharedTexture) == 0xf74);
static_assert(offsetof(LightShaderParameters, reflectionTexture) == 0xaec);
static_assert(offsetof(LightShaderParameters, shadowTexture) == 0xc04);
static_assert(offsetof(LightShaderParameters, shadowShare) == 0xc2c);
static_assert(offsetof(LightShaderParameters, sharedScalar) == 0xcf4);
static_assert(offsetof(LightShaderParameters, sceneColour) == 0xc7c);
static_assert(offsetof(LightShaderParameters, directionVector) == 0xf9c);
#endif

struct __attribute__((may_alias)) LightShaderState {
#if defined(__i386__)
    unsigned char unk_00[4];
#endif
    int volatile kind;
#if defined(__i386__)
    unsigned char unk_08[0x30];
#endif
    int volatile shadowProjectionCount;
#if defined(__i386__)
    unsigned char unk_3c[4];
#endif
    unsigned char volatile vectorColourEnabled;
#if defined(__i386__)
    unsigned char unk_41[3];
#endif
    LightShaderParameters* volatile parameters;
    ::nfs::platform::render::Material* volatile material;
};
#if defined(__i386__)
static_assert(offsetof(LightShaderState, shadowProjectionCount) == 0x38);
static_assert(offsetof(LightShaderState, vectorColourEnabled) == 0x40);
static_assert(offsetof(LightShaderState, parameters) == 0x44);
static_assert(offsetof(LightShaderState, material) == 0x48);
#endif

}  // namespace nfs::render
