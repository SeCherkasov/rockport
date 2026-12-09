#include "game/render/lighting/light_context.h"
#if defined(__i386__)
#include "game/runtime/flow/manager.h"
#include "game/render/lighting/directional_lights.h"
#include "game/render/lighting/xbox360_environment.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
void* eInvertRotationMatrix(void* result, const void* source);
void* eMulVector(void* result, const void* matrix, const void* vector);
void NormaliseFourIntoThree(float* result, const float* source);
}
namespace nfs::world {
void* eMulMatrix(void* result, const void* left, const void* right);
}
#endif
namespace nfs::render {
namespace detail {
// Keep separate mutable records even where the original presets start identical.
alignas(16) constinit LightRigPreset lightRigPresets[static_cast<unsigned>(LightRigPresetId::Count)]{
    {  // Default
        {{}, {
            {2u, 0.0f, 0.0f, {1.0f, 1.0f, 1.0f}, 0.2f},
            {3u, 0.0f, 0.0f, {1.0f, 1.0f, 1.0f}, 0.2f},
            {1u, 0.0f, 0.0f, {0.0f, 0.0f, 0.0f}, 0.0f},
        }, {}, {}},
        {},
    },
    {  // Garage4
        {{}, {
            {0u, 90.0f, 48.0f, {1.0f, 1.0f, 0.95f}, 0.98f},
            {0u, 134.0f, 185.0f, {0.83f, 0.83f, 1.0f}, 0.5f},
            {0u, 27.0f, 175.0f, {0.83f, 0.83f, 1.0f}, 0.35f},
        }, {}, {}},
        {},
    },
    {  // Garage5
        {{}, {
            {0u, -90.0f, 48.0f, {1.0f, 1.0f, 0.95f}, 0.98f},
            {0u, -134.0f, 185.0f, {0.83f, 0.83f, 1.0f}, 0.5f},
            {0u, -27.0f, 175.0f, {0.83f, 0.83f, 1.0f}, 0.35f},
        }, {}, {}},
        {},
    },
    {  // Garage3
        {{}, {
            {0u, 90.0f, 48.0f, {1.0f, 1.0f, 0.95f}, 0.98f},
            {0u, 134.0f, 185.0f, {0.83f, 0.83f, 1.0f}, 0.5f},
            {0u, 27.0f, 175.0f, {0.83f, 0.83f, 1.0f}, 0.35f},
        }, {}, {}},
        {},
    },
    {  // GarageDefault
        {{}, {
            {0u, 90.0f, 48.0f, {1.0f, 1.0f, 0.95f}, 0.98f},
            {0u, 134.0f, 185.0f, {0.83f, 0.83f, 1.0f}, 0.5f},
            {0u, 27.0f, 175.0f, {0.83f, 0.83f, 1.0f}, 0.35f},
        }, {}, {}},
        {},
    },
    {  // Garage2
        {{}, {
            {0u, 90.0f, 48.0f, {1.0f, 1.0f, 0.95f}, 0.98f},
            {0u, 134.0f, 185.0f, {0.83f, 0.83f, 1.0f}, 0.5f},
            {0u, 27.0f, 175.0f, {0.83f, 0.83f, 1.0f}, 0.35f},
        }, {}, {}},
        {},
    },
    {  // World
        {{}, {
            {2u, 0.0f, 350.0f, {0.85f, 0.9f, 1.0f}, 0.83f},
            {2u, 50.0f, 220.0f, {0.55f, 0.6f, 1.0f}, 0.4f},
            {2u, 310.0f, 220.0f, {0.65f, 0.7f, 1.0f}, 0.45f},
        }, {}, {}},
        {},
    },
};

#if defined(__x86_64__)
}  // namespace detail
// Only the PC world preset is selected by the native race renderer.
LightRigPreset& ResolveProfileLightRigPreset(LightRigPresetId, LightRigPreset& baseline) { return baseline; }
}  // namespace nfs::render
#else
alignas(16) constinit DynamicLightRigBank dynamicLightRigs{
    {  // Scene
        {}, {
            {0x00000001u, 0x42f5cccdu, 0x43420000u, 0x3f000000u, 0x3f000000u, 0x3f000000u, 0x3f07ae14u},
            {0x00000001u, 0x41e00000u, 0u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f170a3du},
            {0x00000001u, 0u, 0u, 0u, 0u, 0u, 0u},
        }, {}, {}, 0u, 0u, {},
    },
    {  // Restore template
        {}, {
            {0x00000002u, 0u, 0u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u},
            {0x00000001u, 0x41f0cccdu, 0u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f2147aeu},
            {0x00000001u, 0u, 0u, 0u, 0u, 0u, 0u},
        }, {}, {}, 0u, 0u, {},
    },
};
}  // namespace detail

namespace {
// ASI SetupShaperLights 1003c6c6..1003c73b (CarShaperLightType=0):
// FE 1004b4c0 replaces presets 8f2b50/8f2bf0/8f2c90/8f2d30/8f2dd0,
// then CarLot 1004b2e0 replaces 8f2bf0. Keep independently mutable records.
// World 1004b240 is already identical to our World preset and stays shared.
alignas(16) constinit LightRigPreset xboxGarageLightRigs[]{
    { // Garage4: FE
        {{}, {
            {0u, 90.0f, 48.0f, {1.0f, 1.0f, 0.95f}, 0.63f},
            {0u, 134.0f, 185.0f, {0.83f, 0.83f, 1.0f}, 0.33f},
            {0u, 27.0f, 175.0f, {0.83f, 0.83f, 1.0f}, 0.23f},
        }, {}, {}}, {},
    },
    { // Garage5: CarLot
        {{}, {
            {0u, -90.0f, 48.0f, {1.0f, 1.0f, 0.95f}, 0.63f},
            {0u, -134.0f, 185.0f, {0.83f, 0.83f, 1.0f}, 0.33f},
            {0u, -27.0f, 175.0f, {0.83f, 0.83f, 1.0f}, 0.23f},
        }, {}, {}}, {},
    },
    { // Garage3: FE
        {{}, {
            {0u, 90.0f, 48.0f, {1.0f, 1.0f, 0.95f}, 0.63f},
            {0u, 134.0f, 185.0f, {0.83f, 0.83f, 1.0f}, 0.33f},
            {0u, 27.0f, 175.0f, {0.83f, 0.83f, 1.0f}, 0.23f},
        }, {}, {}}, {},
    },
    { // GarageDefault: FE
        {{}, {
            {0u, 90.0f, 48.0f, {1.0f, 1.0f, 0.95f}, 0.63f},
            {0u, 134.0f, 185.0f, {0.83f, 0.83f, 1.0f}, 0.33f},
            {0u, 27.0f, 175.0f, {0.83f, 0.83f, 1.0f}, 0.23f},
        }, {}, {}}, {},
    },
    { // Garage2: FE
        {{}, {
            {0u, 90.0f, 48.0f, {1.0f, 1.0f, 0.95f}, 0.63f},
            {0u, 134.0f, 185.0f, {0.83f, 0.83f, 1.0f}, 0.33f},
            {0u, 27.0f, 175.0f, {0.83f, 0.83f, 1.0f}, 0.23f},
        }, {}, {}}, {},
    },
};
static_assert(sizeof(xboxGarageLightRigs) / sizeof(*xboxGarageLightRigs) ==
    static_cast<unsigned>(LightRigPresetId::World) -
    static_cast<unsigned>(LightRigPresetId::Garage4));

template<class T> volatile const T& At(const void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<const volatile Aliased*>(
        static_cast<const unsigned char*>(base) + offset);
}
template<class T> volatile const T& Global(unsigned address) {
    return At<T>(reinterpret_cast<const void*>(address), 0);
}
}  // namespace

LightRigPreset& ResolveProfileLightRigPreset(LightRigPresetId id, LightRigPreset& baseline) {
    if (id >= LightRigPresetId::Garage4 && id <= LightRigPresetId::Garage2 &&
        xbox360_environment::ActiveGraphicsProfile() == GraphicsProfile::Xbox360)
        return xboxGarageLightRigs[static_cast<unsigned>(id) -
            static_cast<unsigned>(LightRigPresetId::Garage4)];
    return baseline;
}

int LightContext::Place(const void* basis,const void* second,const float* point) {
    const LightContextPlacement placement{NFS_OBJ(publishedGameFlow,.state),
        NFS_OBJ(rdata_00899C58),NFS_OBJ(rdata_00899C5C)};
    return Place(basis,second,point,placement);
}

int LightContext::Initialize(LightContext* context, LightRig* rig, void* basis,
                             const void* view, const float* point, void* object) {
    if (context == nullptr) return 0;
    if (basis == nullptr) return 0;
    if (rig == nullptr) return 0;
    const void* lightBasis=view;
    if(object!=nullptr) {
        const void* selected=*reinterpret_cast<const void* const volatile*>(static_cast<unsigned char*>(object)+0x40);
        if(selected!=nullptr) lightBasis=selected;
    }
    const LightContextPlacement placement{NFS_OBJ(publishedGameFlow,.state),
        NFS_OBJ(rdata_00899C58),NFS_OBJ(rdata_00899C5C)};
    auto runtime=LegacyDirectionalLightRuntime();
    return Initialize(context,rig,basis,view,point,lightBasis,placement,runtime);
}

int LightContext::Clone(LightContext& context, const void* basis, const void* view,
                        const float* point, LightContext& source) {
    context.RotateFrom(source, basis);
    context.Place(basis, view, point);
    return 1;
}

void* NFS_THISCALL CopyCameraState_4fc470(void* self, const void* source) {
    return &static_cast<LightContext*>(self)->CopyFrom(*static_cast<const LightContext*>(source));
}
void elResetLightContext_4fc6c0(void* context) {
    static_cast<LightContext*>(context)->Reset();
}
}  // namespace nfs::render

// Keep the historical resource-namespace names only at the compatibility boundary.
namespace nfs::file {
void elRotateLightContext(void* destination, void* source, void* basis) {
    static_cast<render::LightContext*>(destination)->RotateFrom(
        *static_cast<render::LightContext*>(source), basis);
}
int elSetupEnvMap(void* context, void* basis, void* view, const float* point) {
    return static_cast<render::LightContext*>(context)->Place(basis, view, point);
}
int elSetupLightContext(void* context, void* rig, void* basis, void* view,
                        void* point, void* object) {
    return render::LightContext::Initialize(static_cast<render::LightContext*>(context),
        static_cast<render::LightRig*>(rig), basis, view, static_cast<const float*>(point), object);
}
int elCloneLightContext(void* context, void* basis, void* view, void* point, void*, void* source) {
    return render::LightContext::Clone(*static_cast<render::LightContext*>(context),
        basis, view, static_cast<const float*>(point), *static_cast<render::LightContext*>(source));
}
}  // namespace nfs::file

NFS_BIND_CODE(0x004fc470, nfs::render::CopyCameraState_4fc470);
NFS_DIAGNOSTIC_CODE(0x004fc470, nfs::render::CopyCameraState_4fc470);
NFS_BIND_CODE(0x004fc530, nfs::file::elSetupEnvMap);
NFS_DIAGNOSTIC_CODE(0x004fc530, nfs::file::elSetupEnvMap);
NFS_BIND_CODE(0x004fc6c0, nfs::render::elResetLightContext_4fc6c0);
NFS_DIAGNOSTIC_CODE(0x004fc6c0, nfs::render::elResetLightContext_4fc6c0);
NFS_BIND_CODE(0x00502030, nfs::file::elRotateLightContext);
NFS_DIAGNOSTIC_CODE(0x00502030, nfs::file::elRotateLightContext);
NFS_BIND_CODE(0x00502520, nfs::file::elSetupLightContext);
NFS_DIAGNOSTIC_CODE(0x00502520, nfs::file::elSetupLightContext);
NFS_BIND_CODE(0x00502580, nfs::file::elCloneLightContext);
NFS_DIAGNOSTIC_CODE(0x00502580, nfs::file::elCloneLightContext);

#endif
