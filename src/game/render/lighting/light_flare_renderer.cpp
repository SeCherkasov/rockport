#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/runtime/flow/manager.h"
#include "game/render/device/resources.h"
#include "game/render/scene/frame_matrices.h"
#include "game/math/matrices/matrix.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/scalar/power.h"
#include "game/render/lighting/flare_glow_parameters.h"
#include "game/render/lighting/light_flare_renderer.h"
#include "game/render/scene/scene_view.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}
namespace nfs::ai {
void* NFS_THISCALL FirstListOwner_410d40(void* self);
}
namespace nfs::anim {
int bDegToShort(float value);
}

namespace nfs::render {

void* NFS_THISCALL Reset_6c0a30(void* self);
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);

// These are the nine physical cdecl cells. Native 0x50572f writes intensity
// back to its caller cell, and later callbacks can precede further reads.
struct __attribute__((may_alias)) LightFlareRenderer::RenderArguments {
    SceneView* volatile view;
    void* volatile flare;
    const void* volatile localWorld;
    float volatile intensity;
    int volatile reflection;
    int volatile kind;
    float volatile height;
    unsigned volatile colourOverride;
    float volatile sizeScale;
};

namespace {

template <class T>
volatile T& Field(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}
template <class T>
volatile T& Global(unsigned address) {
    return Field<T>(reinterpret_cast<void*>(address), 0);
}
void* Offset(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return Field<Fn*>(Field<void*>(object, 0), offset);
}
long double Wide(float value) { return value; }
float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}
void CopyWord(void* destination, const void* source) {
    Field<unsigned>(destination, 0) =
        Field<unsigned>(const_cast<void*>(source), 0);
}
void PutCorner(void* poly, void* corner, unsigned offset, bool xBeforeZ = false) {
    // Native captures both numerical components before writing either one.
    const long double y = Field<float>(corner, 4);
    const long double z = Field<float>(corner, 8);
    const unsigned x = Field<unsigned>(corner, 0);
    Field<float>(poly, offset + 4) = Narrow(y);
    if (xBeforeZ) Field<unsigned>(poly, offset) = x;
    Field<float>(poly, offset + 8) = Narrow(z);
    if (!xBeforeZ) Field<unsigned>(poly, offset) = x;
}

using BoxInit = void(void* low, void* high, void* point);
using BoxGrow = void(void* low, void* high, void* point, float radius);
using EntryCamera = void* NFS_THISCALL(void* entry);
using Difference = float* NFS_THISCALL(void* self, void* out, void* other);
using Sum = float* NFS_THISCALL(void* self, void* out, void* other);
using Negated = float* NFS_THISCALL(void* self, void* out);
using Normalize = void(void* out, void* in);
using PointSeen = int NFS_THISCALL(void* view, void* point, int flags);
using RowFrom = void NFS_THISCALL(void* self, void* from);
using ScaleAdd = float*(void* out, void* base, void* step, float scale);
using Screen = void NFS_THISCALL(void* view, void* out, void* point);
using AxisTurn = void(void* out, void* axis, int angle);
using Scale = void NFS_THISCALL(void* self, float by);
using RenderPoly = void NFS_THISCALL(void* view, void* poly, void* texture,
                                    void* matrix, int flags, int unknown);

}  // namespace

struct LightFlareRenderer::Workspace {
    enum Slot : unsigned {
        WorkingPoint = 0x10,
        WorkingPointY = 0x14,
        WorkingPointZ = 0x18,
        DistanceScaleOrAlpha = 0x28,
        LayerAmount = 0x30,
        GroundHeight = 0x34,
        Facing = 0x38,
        DepthScale = 0x3c,
        EyeDirection = 0x40,
        EyeDirectionY = 0x44,
        EyeDirectionZ = 0x48,
        WorldPosition = 0x50,
        WorldPositionZ = 0x58,
        ProbeOrBoxMinimum = 0x60,
        ProbeY = 0x64,
        ProbeZ = 0x68,
        DistanceFade = 0x78,
        CameraUp = 0x80,
        RedOrQueryState = 0x98,
        QueryKind = 0x9c,
        CameraRight = 0xa0,
        FlareAxis = 0xb0,
        FlareAxisY = 0xb4,
        FlareAxisZ = 0xb8,
        Blue = 0xc4,
        Green = 0xcc,
        FlarePosition = 0xd0,
        FlarePositionY = 0xd4,
        FlarePositionZ = 0xd8,
        CameraForward = 0xe0,
        Origin = 0xf0,
        WorldAxis = 0x100,
        WorldAxisY = 0x104,
        WorldAxisZ = 0x108,
        TowardEye = 0x110,
        ViewPosition = 0x120,
        ViewPositionZ = 0x128,
        Quad = 0x130,
        SecondCorner = 0x1d0,
        FourthNegatedRight = 0x1e0,
        FirstCorner = 0x1f0,
        FourthCorner = 0x200,
        FirstEdge = 0x210,
        PlacementMatrix = 0x220,
        ThirdCorner = 0x260,
        ThirdEdge = 0x270,
        FourthEdge = 0x280,
        FirstNegatedRight = 0x290,
        SecondEdge = 0x2a0,
        FacingMatrix = 0x2b0,
        FacingZeroRow = 0x2e0,
        SpinMatrix = 0x2f0,
        CameraMatrix = 0x330,
    };

    // WorkingPoint is first the reflection point, then the box maximum or
    // viewer direction, the camera eye, a zero row, and the layer centre.
    // ProbeOrBoxMinimum also receives screen coordinates; RedOrQueryState
    // and GroundHeight first belong to the height query. The distance
    // cell later holds projection scale and finally alpha. Keep those aliases
    // and all callback outputs alive through both layers. This is local scratch, not a game
    // object layout. Vectors have four words; matrices have sixteen.
    alignas(16) unsigned char scratch[0x370];
    void* flare;
    void* camera;
    void* positionSource;
    int flags;
    int type;

    void* At(unsigned offset) { return scratch + offset; }
    volatile float& Float(unsigned offset) { return Field<float>(scratch, offset); }
    volatile unsigned& Word(unsigned offset) { return Field<unsigned>(scratch, offset); }
};

int LightFlareRenderer::Render(SceneView& view, void* flare,
        const void* localWorld, float intensity, int reflection, int kind,
        float height, unsigned colourOverride, float sizeScale) {
    RenderArguments arguments{&view, flare, localWorld, intensity, reflection,
                              kind, height, colourOverride, sizeScale};
    return RenderBorrowed(arguments);
}

int LightFlareRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 36);
    static_assert(__builtin_offsetof(RenderArguments, intensity) == 12);
    static_assert(__builtin_offsetof(RenderArguments, sizeScale) == 32);
    if (Global<int>(NFS_AT(data_008F2918)) == 0) return 0;
    ConfigureReflectionRadius(arguments);

    Workspace work;
    work.flare = arguments.flare;
    work.camera = arguments.view->camera;
    if (work.flare == nullptr) return 0;
    const void* const matrix = arguments.localWorld;
    if (matrix == nullptr || work.camera == nullptr) return 0;
    work.flags = Field<signed char>(work.flare, 0x2d);
    work.type = Field<signed char>(work.flare, 0x2c);

    ResolveReflectionHeight(arguments, work, matrix);
    if (!PlaceAndTestVisibility(arguments, work)) return 0;
    if (!ApplyDistanceFade(arguments, work)) return 0;
    PrepareCameraAxes(arguments, work);
    RenderGlowLayers(arguments, work);
    return 1;
}

// 0x50539c..0x5053d4: update the shared reflection radius before capture.
void LightFlareRenderer::ConfigureReflectionRadius(RenderArguments& arguments) {
    if (arguments.kind != 2) return;
    void* const scene = arguments.view->unknown68;
    const long double blend = scene != nullptr
        ? Wide(Field<float>(scene, 0x36a0))
        : Wide(Global<float>(NFS_AT(sharedFloatZero)));
    const long double upper = Global<float>(NFS_AT(data_008F23F4));
    const long double lower = Global<float>(NFS_AT(data_008F23F0));
    const long double scaled = (upper - lower) * blend;
    Global<float>(NFS_AT(data_008F23EC)) =
        Narrow(scaled + Global<float>(NFS_AT(data_008F23F0)));
}

// 0x5053fa..0x5054f4: reflection height, retaining the first matrix capture.
void LightFlareRenderer::ResolveReflectionHeight(RenderArguments& arguments,
        Workspace& work, const void* matrix) {
    const long double zero = Global<float>(NFS_AT(sharedFloatZero));
    const bool explicitHeight = Wide(arguments.height) != zero;
    if (!explicitHeight && Field<unsigned>(work.flare, 0x1c) != 0x4479c000u &&
        arguments.reflection != 1) return;

    // The source word order and the in-place transform are native.
    const unsigned y = Field<unsigned>(work.flare, 0x14);
    const unsigned x = Field<unsigned>(work.flare, 0x10);
    work.Word(Workspace::WorkingPointY) = y;
    work.Word(Workspace::WorkingPoint) = x;
    CopyWord(work.At(Workspace::WorkingPointZ), Offset(work.flare, 0x18));
    ::nfs::math::eMulVector3(work.At(Workspace::WorkingPoint), matrix, work.At(Workspace::WorkingPoint));
    if (explicitHeight) {
        const long double difference = Wide(work.Float(Workspace::WorkingPointZ)) - arguments.height;
        Field<float>(work.flare, 0x1c) = Narrow(Wide(arguments.height) - difference);
        return;
    }

    work.Float(Workspace::ProbeOrBoxMinimum) = Narrow(-Wide(work.Float(Workspace::WorkingPointY)));
    CopyWord(work.At(Workspace::ProbeZ), work.At(Workspace::WorkingPoint));
    CopyWord(work.At(Workspace::ProbeY), work.At(Workspace::WorkingPointZ));
    if (Global<int>(NFS_AT(publishedGameFlow, 0x20)) == 6) {
        work.Word(Workspace::RedOrQueryState) = 0;
        work.Word(Workspace::QueryKind) = 3;
        ::nfs::world::WCollisionMgr::HeightAtPoint(
            static_cast<const float*>(work.At(Workspace::ProbeOrBoxMinimum)),
            const_cast<float*>(&work.Float(Workspace::GroundHeight)), nullptr);
        const long double difference = Wide(work.Float(Workspace::WorkingPointZ)) - work.Float(Workspace::GroundHeight);
        Field<float>(work.flare, 0x1c) = Narrow(Wide(work.Float(Workspace::GroundHeight)) - difference);
    } else {
        CopyWord(Offset(work.flare, 0x1c), work.At(Workspace::WorkingPointZ));
    }
}

// 0x5054f7..0x505780: world placement and the kind-specific visibility test.
bool LightFlareRenderer::PlaceAndTestVisibility(RenderArguments& arguments,
        Workspace& work) {
    const unsigned x = Field<unsigned>(work.flare, 0x10);
    const unsigned y = Field<unsigned>(work.flare, 0x14);
    const unsigned z = Field<unsigned>(work.flare, 0x18);
    work.positionSource = Offset(work.flare, 0x10);
    work.Word(Workspace::FlarePosition) = x;
    work.Word(Workspace::FlarePositionY) = y;
    work.Word(Workspace::FlarePositionZ) = z;
    ::nfs::math::CopyMatrix4x4_444fe0(work.At(Workspace::PlacementMatrix), arguments.localWorld);
    const int kind = arguments.kind;
    if (kind == 2 || kind == 1) {
        if (kind == 2) {
            const unsigned mirrored = Field<unsigned>(work.flare, 0x1c);
            if (mirrored == 0x4479c000u || mirrored == 0x461c3c00u) return false;
        }
        ::nfs::math::eMulVector3(
            work.At(Workspace::WorldPosition), work.At(Workspace::PlacementMatrix), work.At(Workspace::FlarePosition));
        if (kind == 2) {
            CopyWord(work.At(Workspace::WorldPositionZ), Offset(work.flare, 0x1c));
        } else {
            CopyWord(work.At(Workspace::LayerAmount), reinterpret_cast<void*>(NFS_AT(data_008F291C)));
        }
        ::nfs::CodeAt<BoxInit>(0x0045fba0u)(
            work.At(Workspace::ProbeOrBoxMinimum), work.At(Workspace::WorkingPoint), work.At(Workspace::WorldPosition));
        const float radius = kind == 2
            ? Global<float>(NFS_AT(data_008F23EC)) : work.Float(Workspace::LayerAmount);
        ::nfs::CodeAt<BoxGrow>(0x0045fc60u)(
            work.At(Workspace::ProbeOrBoxMinimum), work.At(Workspace::WorkingPoint), work.At(Workspace::WorldPosition), radius);
        if (static_cast<::nfs::render::SceneView*>(arguments.view)->ClassifyBounds(work.At(Workspace::ProbeOrBoxMinimum), work.At(Workspace::WorkingPoint), nullptr) == 0) return false;
        if (kind == 2) {
            const long double axisZ = Field<float>(work.flare, 0x28);
            const unsigned axisX = Field<unsigned>(work.flare, 0x20);
            const unsigned axisY = Field<unsigned>(work.flare, 0x24);
            work.Float(Workspace::FlareAxisZ) = Narrow(-axisZ);
            work.Word(Workspace::FlareAxis) = axisX;
            work.Word(Workspace::FlareAxisY) = axisY;
            return true;
        }
    } else {
        if ((kind == 3 || kind == 4) && work.type != 0x11 &&
            work.type != 0x12 && work.type != 0x14 && work.type != 0x13 &&
            !ApplyViewerFacing(arguments, work)) return false;
        ::nfs::math::eMulVector3(
            work.At(Workspace::WorldPosition), work.At(Workspace::PlacementMatrix), work.At(Workspace::FlarePosition));
        if (::nfs::CodeAt<PointSeen>(0x006be8f0u)(
                arguments.view, work.At(Workspace::WorldPosition), 0) == 0) return false;
    }
    CopyWord(work.At(Workspace::FlareAxis), Offset(work.flare, 0x20));
    CopyWord(work.At(Workspace::FlareAxisY), Offset(work.flare, 0x24));
    CopyWord(work.At(Workspace::FlareAxisZ), Offset(work.flare, 0x28));
    return true;
}

bool LightFlareRenderer::ApplyViewerFacing(RenderArguments& arguments,
        Workspace& work) {
    void* const entry = ::nfs::ai::FirstListOwner_410d40(arguments.view);
    if (entry == nullptr) return true;
    void* const other = Slot<EntryCamera>(entry, 0x10)(entry);
    if (other != nullptr) {
        ::nfs::CodeAt<Difference>(0x004102f0u)(
            work.positionSource, work.At(Workspace::WorkingPoint), Offset(other, 0x20));
        ::nfs::CodeAt<Normalize>(0x0045f490u)(work.At(Workspace::WorkingPoint), work.At(Workspace::WorkingPoint));
        const long double y = Wide(work.Float(Workspace::WorkingPointY)) * Field<float>(other, 0x54);
        const long double z = Wide(work.Float(Workspace::WorkingPointZ)) * Field<float>(other, 0x58);
        const long double facing = (y + z) +
            Wide(work.Float(Workspace::WorkingPoint)) * Field<float>(other, 0x50);
        if (!(facing >= Global<float>(NFS_AT(data_008F2924)))) return false;
        const long double above = facing - Global<float>(NFS_AT(data_008F2924));
        const long double one = Global<float>(NFS_AT(sharedUnitAndBaseInterface));
        const long double edge = Global<float>(NFS_AT(data_008F2924));
        arguments.intensity = Narrow(above / (one - edge));
    }
    // Only this owner-query path reloads EBX from the physical flare cell.
    work.flare = arguments.flare;
    return true;
}

// 0x505787..0x50584d: squared distance is stored as a float before comparison.
bool LightFlareRenderer::ApplyDistanceFade(RenderArguments& arguments,
        Workspace& work) {
    CopyWord(work.At(Workspace::WorkingPoint), Offset(work.camera, 0x40));
    CopyWord(work.At(Workspace::WorkingPointY), Offset(work.camera, 0x44));
    CopyWord(work.At(Workspace::WorkingPointZ), Offset(work.camera, 0x48));
    ::nfs::CodeAt<Difference>(0x004102f0u)(
        work.At(Workspace::WorkingPoint), work.At(Workspace::EyeDirection), work.At(Workspace::WorldPosition));
    const long double z = Wide(work.Float(Workspace::EyeDirectionZ)) * work.Float(Workspace::EyeDirectionZ);
    const int kind = arguments.kind;
    const long double y = Wide(work.Float(Workspace::EyeDirectionY)) * work.Float(Workspace::EyeDirectionY);
    work.Float(Workspace::DistanceFade) = 1.0f;
    work.Float(Workspace::DistanceScaleOrAlpha) = Narrow((z + y) + Wide(work.Float(Workspace::EyeDirection)) * work.Float(Workspace::EyeDirection));
    long double nearLimit = Global<float>(NFS_AT(rdata_00899C60));
    long double farLimit = Global<float>(NFS_AT(rdata_00899C64));
    if (kind == 1) {
        nearLimit = Global<float>(NFS_AT(rdata_00899C70));
        farLimit = Global<float>(NFS_AT(rdata_00899C74));
    } else if (kind == 2) {
        nearLimit = Global<float>(NFS_AT(rdata_00899C60));
        farLimit = Global<float>(NFS_AT(rdata_00899C64));
    }
    if (Wide(work.Float(Workspace::DistanceScaleOrAlpha)) > farLimit) return false;
    if (Wide(work.Float(Workspace::DistanceScaleOrAlpha)) > nearLimit) {
        work.Float(Workspace::DistanceFade) = Narrow(Wide(Global<float>(NFS_AT(sharedUnitAndBaseInterface))) -
            (Wide(work.Float(Workspace::DistanceScaleOrAlpha)) - nearLimit) / (farLimit - nearLimit));
    }
    return true;
}

// 0x50584f..0x505a0c: camera facing, persistent axes and depth/scale ratio.
void LightFlareRenderer::PrepareCameraAxes(RenderArguments& arguments,
        Workspace& work) {
    ::nfs::CodeAt<Normalize>(0x0045f490u)(work.At(Workspace::EyeDirection), work.At(Workspace::EyeDirection));
    ::nfs::math::CopyMatrixInto(work.At(Workspace::FacingMatrix), arguments.localWorld);
    for (unsigned word = 0; word != 4; ++word) {
        work.Word(Workspace::WorkingPoint + word * sizeof(unsigned)) = 0;
    }
    ::nfs::CodeAt<RowFrom>(0x00444fa0u)(work.At(Workspace::FacingZeroRow), work.At(Workspace::WorkingPoint));
    ::nfs::math::eMulVector3(
        work.At(Workspace::WorldAxis), work.At(Workspace::FacingMatrix), work.At(Workspace::FlareAxis));
    const long double z = Wide(work.Float(Workspace::WorldAxisZ)) * work.Float(Workspace::EyeDirectionZ);
    const long double y = Wide(work.Float(Workspace::WorldAxisY)) * work.Float(Workspace::EyeDirectionY);
    work.Float(Workspace::Facing) = Narrow((z + y) + Wide(work.Float(Workspace::EyeDirection)) * work.Float(Workspace::WorldAxis));
    if ((work.flags & 1) != 0) {
        work.Float(Workspace::Facing) = Narrow(__builtin_fabsl(Wide(work.Float(Workspace::Facing))));
    } else if (Wide(work.Float(Workspace::Facing)) < Global<float>(NFS_AT(sharedFloatZero))) {
        work.Word(Workspace::Facing) = 0;
    }

    for (unsigned axis = 0; axis != 3; ++axis) {
        CopyWord(work.At(Workspace::CameraRight + axis * 4), Offset(work.camera, axis * 0x10));
    }
    for (unsigned axis = 0; axis != 3; ++axis) {
        CopyWord(work.At(Workspace::CameraUp + axis * 4), Offset(work.camera, 4 + axis * 0x10));
    }
    for (unsigned axis = 0; axis != 3; ++axis) {
        CopyWord(work.At(Workspace::CameraForward + axis * 4), Offset(work.camera, 8 + axis * 0x10));
    }
    ::nfs::math::CopyMatrixInto(work.At(Workspace::CameraMatrix), work.camera);
    work.Word(Workspace::DistanceScaleOrAlpha) = Field<unsigned>(arguments.view,
        __builtin_offsetof(SceneView, projectionScale));
    ::nfs::math::eMulVector3(
        work.At(Workspace::ViewPosition), work.At(Workspace::CameraMatrix), work.At(Workspace::WorldPosition));
    const long double ratio = Wide(work.Float(Workspace::ViewPositionZ)) / work.Float(Workspace::DistanceScaleOrAlpha);
    for (unsigned axis = 0; axis != 3; ++axis) {
        CopyWord(work.At(Workspace::Origin + axis * 4), work.At(Workspace::WorldPosition + axis * 4));
        CopyWord(work.At(Workspace::TowardEye + axis * 4), work.At(Workspace::EyeDirection + axis * 4));
    }
    work.Float(Workspace::DepthScale) = Narrow(ratio);
}

// 0x505a10..0x505e62: the pair and the axes remain held across both layers.
void LightFlareRenderer::RenderGlowLayers(RenderArguments& arguments,
        Workspace& work) {
    const auto* const layers = flare_glow::Layers(work.type);
    if (layers == nullptr) return;
    for (const auto* const glow : *layers) {
        if (glow != nullptr) DrawGlowLayer(arguments, work, *glow);
    }
}

void LightFlareRenderer::DrawGlowLayer(RenderArguments& arguments,
        Workspace& work, const volatile FlareGlowParameters& glow) {
    void* const texture = arguments.kind == 2
        ? GetTextureInfo_503400(0x3394fe62u, 0, 0)
        : Global<void*>(NFS_AT(bss_00915114) +
            static_cast<unsigned>(glow.textureIndex) * 4u);
    if (texture == nullptr) return;
    // The first store is a raw MOV; the power path reads intensity again.
    Global<unsigned>(NFS_AT(bss_0091599C)) = Field<unsigned>(&arguments, 12);
    if ((work.flags & 4) != 0) {
        const long double power = ::nfs::math::Power(
            Wide(work.Float(Workspace::Facing)), Wide(glow.facingExponent));
        const long double lit = power * arguments.intensity;
        Global<float>(NFS_AT(bss_0091599C)) = Narrow(lit);
        if (lit > Global<float>(NFS_AT(sharedUnitAndBaseInterface))) {
            Global<unsigned>(NFS_AT(bss_0091599C)) = 0x3f800000u;
        }
    }
    const long double upper = glow.maximumSize;
    const long double lower = glow.minimumSize;
    const long double scaled = (upper - lower) * Global<float>(NFS_AT(bss_0091599C));
    const long double bright = scaled + glow.minimumSize;
    work.Float(Workspace::LayerAmount) = Narrow(bright);
    if (bright <= Global<float>(NFS_AT(sharedFloatZero))) return;
    ::nfs::CodeAt<ScaleAdd>(0x0045f640u)(
        work.At(Workspace::WorkingPoint), work.At(Workspace::Origin), work.At(Workspace::TowardEye), glow.eyeOffset);
    if (Wide(work.Float(Workspace::DepthScale)) < glow.minimumDepthScale) {
        CopyWord(work.At(Workspace::DepthScale), const_cast<const float*>(&glow.minimumDepthScale));
    }
    if (Wide(work.Float(Workspace::DepthScale)) > glow.maximumDepthScale) {
        CopyWord(work.At(Workspace::DepthScale), const_cast<const float*>(&glow.maximumDepthScale));
    }
    work.Float(Workspace::LayerAmount) = Narrow(
        Wide(work.Float(Workspace::LayerAmount)) * work.Float(Workspace::DepthScale) * arguments.sizeScale);
    Reset_6c0a30(work.At(Workspace::Quad));
    work.Float(Workspace::RedOrQueryState) = Narrow(Wide(Global<float>(NFS_AT(bss_0091599C))) * glow.red);
    work.Float(Workspace::Green) = Narrow(Wide(Global<float>(NFS_AT(bss_0091599C))) * glow.green);
    work.Float(Workspace::Blue) = Narrow(Wide(Global<float>(NFS_AT(bss_0091599C))) * glow.blue);
    const long double fadedOpacity = Wide(Global<float>(NFS_AT(bss_0091599C))) *
        glow.opacity * work.Float(Workspace::DistanceFade);
    const long double opacity = fadedOpacity + fadedOpacity;
    work.Float(Workspace::DistanceScaleOrAlpha) = Narrow(opacity);
    if (opacity > Global<float>(NFS_AT(sharedUnsignedByteMaximum))) work.Float(Workspace::DistanceScaleOrAlpha) = 255.0f;
    OrientQuadAxes(arguments, work);
    const unsigned colour = PrepareQuadColour(arguments, work);
    for (unsigned vertex = 0; vertex != 4; ++vertex) {
        Field<unsigned>(work.At(Workspace::Quad), 0x80 + vertex * 4) = colour;
    }
    SubmitQuad(arguments, work, texture);
}

// 0x505b67..0x505c6d: axes deliberately accumulate across the layer pair.
void LightFlareRenderer::OrientQuadAxes(RenderArguments& arguments,
        Workspace& work) {
    if (arguments.kind == 0) {
        ::nfs::CodeAt<Normalize>(0x0045f490u)(work.At(Workspace::CameraForward), work.At(Workspace::CameraForward));
        SceneView* const view = arguments.view;
        ::nfs::CodeAt<Screen>(0x006be940u)(view, work.At(Workspace::ProbeOrBoxMinimum), work.At(Workspace::Origin));
        const int width = DeviceResources::BackbufferWidth();
        Global<float>(NFS_AT(bss_00916038)) = Narrow(
            Wide(work.Float(Workspace::ProbeOrBoxMinimum)) / static_cast<long double>(width) *
            Global<float>(NFS_AT(data_008F2920)));
        const int angle = ::nfs::anim::bDegToShort(Global<float>(NFS_AT(bss_00916038)));
        ::nfs::CodeAt<AxisTurn>(0x006bd980u)(work.At(Workspace::SpinMatrix), work.At(Workspace::CameraForward), angle);
        ::nfs::math::eMulVector3(work.At(Workspace::CameraRight), work.At(Workspace::SpinMatrix), work.At(Workspace::CameraRight));
        ::nfs::math::eMulVector3(work.At(Workspace::CameraUp), work.At(Workspace::SpinMatrix), work.At(Workspace::CameraUp));
    }
    const float amount = work.Float(Workspace::LayerAmount);
    ::nfs::CodeAt<Scale>(0x004022e0u)(work.At(Workspace::CameraRight), amount);
    ::nfs::CodeAt<Scale>(0x004022e0u)(work.At(Workspace::CameraUp), amount);
    if (arguments.kind == 2) {
        const long double distance = Wide(Field<float>(work.flare, 0x18)) -
            Field<float>(work.flare, 0x1c);
        float stretch;
        if (distance < Global<float>(NFS_AT(rdata_00899C8C))) {
            stretch = Narrow(Wide(Global<float>(NFS_AT(data_008F23EC))) *
                Global<float>(NFS_AT(sharedGeneralHalf)));
        } else {
            stretch = Global<float>(NFS_AT(data_008F23EC));
        }
        ::nfs::CodeAt<Scale>(0x004022e0u)(work.At(Workspace::CameraUp), stretch);
    }
}

unsigned LightFlareRenderer::PrepareQuadColour(RenderArguments& arguments,
        Workspace& work) {
    using ::nfs::math::IntegerConversion;
    if (arguments.colourOverride != 0) {
        const unsigned alpha = static_cast<unsigned>(IntegerConversion::ToInt32(Wide(work.Float(Workspace::DistanceScaleOrAlpha))));
        return (alpha << 24) | arguments.colourOverride;
    }
    unsigned colour = static_cast<unsigned>(IntegerConversion::ToInt32(Wide(work.Float(Workspace::DistanceScaleOrAlpha))));
    colour = (colour << 8) | static_cast<unsigned>(IntegerConversion::ToInt32(Wide(work.Float(Workspace::Blue))));
    colour = (colour << 8) | static_cast<unsigned>(IntegerConversion::ToInt32(Wide(work.Float(Workspace::Green))));
    colour = (colour << 8) | static_cast<unsigned>(IntegerConversion::ToInt32(Wide(work.Float(Workspace::RedOrQueryState))));
    return colour;
}

// 0x505cc6..0x505e49: construct the four corners, then submit the held texture.
void LightFlareRenderer::SubmitQuad(RenderArguments& arguments,
        Workspace& work, void* texture) {
    void* made = ::nfs::CodeAt<Negated>(0x00470050u)(work.At(Workspace::CameraRight), work.At(Workspace::FirstNegatedRight));
    made = ::nfs::CodeAt<Difference>(0x004102f0u)(made, work.At(Workspace::FirstEdge), work.At(Workspace::CameraUp));
    made = ::nfs::CodeAt<Sum>(0x00470020u)(work.At(Workspace::WorkingPoint), work.At(Workspace::FirstCorner), made);
    PutCorner(work.At(Workspace::Quad), made, 0);

    made = ::nfs::CodeAt<Difference>(0x004102f0u)(work.At(Workspace::CameraRight), work.At(Workspace::SecondEdge), work.At(Workspace::CameraUp));
    made = ::nfs::CodeAt<Sum>(0x00470020u)(work.At(Workspace::WorkingPoint), work.At(Workspace::SecondCorner), made);
    PutCorner(work.At(Workspace::Quad), made, 0x10, true);

    made = ::nfs::CodeAt<Sum>(0x00470020u)(work.At(Workspace::CameraRight), work.At(Workspace::ThirdEdge), work.At(Workspace::CameraUp));
    made = ::nfs::CodeAt<Sum>(0x00470020u)(work.At(Workspace::WorkingPoint), work.At(Workspace::ThirdCorner), made);
    PutCorner(work.At(Workspace::Quad), made, 0x20, true);

    made = ::nfs::CodeAt<Negated>(0x00470050u)(work.At(Workspace::CameraRight), work.At(Workspace::FourthNegatedRight));
    made = ::nfs::CodeAt<Sum>(0x00470020u)(made, work.At(Workspace::FourthEdge), work.At(Workspace::CameraUp));
    made = ::nfs::CodeAt<Sum>(0x00470020u)(work.At(Workspace::WorkingPoint), work.At(Workspace::FourthCorner), made);
    PutCorner(work.At(Workspace::Quad), made, 0x30);
    ::nfs::CodeAt<RenderPoly>(0x006be750u)(arguments.view,
        work.At(Workspace::Quad), texture, DefaultWorldTransform(), 0, 0);
}

struct LightFlareRendererEntries {
    __attribute__((used, noinline)) static int Render(void* arguments) {
        return LightFlareRenderer::RenderBorrowed(
            *static_cast<LightFlareRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) int DrawFlare_505380(
        [[maybe_unused]] void* view, [[maybe_unused]] void* flare,
        [[maybe_unused]] void* localWorld, [[maybe_unused]] float intensity,
        [[maybe_unused]] int reflection, [[maybe_unused]] int kind,
        [[maybe_unused]] float height, [[maybe_unused]] unsigned colourOverride,
        [[maybe_unused]] float sizeScale) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&LightFlareRendererEntries::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00505380, nfs::render::DrawFlare_505380);
NFS_DIAGNOSTIC_CODE(0x00505380, nfs::render::DrawFlare_505380);
