#include "game/render/lighting/flare_numeric.h"
#include "game/render/scene/point_projection.h"
#include "game/render/scene/scene_view.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/vectors/vector_small.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/power.h"
#include "game/math/precision_arithmetic.h"
#include "game/world/collision/world_queries.h"
#include <bit>
#include <cmath>
#include <cstring>
#include <type_traits>
namespace nfs::math {float* MultiplyAdd3IntoFirst(float*,const float*,const float*,float);}
namespace nfs::render {
namespace {
template<class T> volatile T& Field(void* base,unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base)+offset);
}
template<class T> const volatile T& Field(const void* base,unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<const volatile Aliased*>(static_cast<const unsigned char*>(base)+offset);
}
void* Offset(void* base,unsigned offset){return static_cast<unsigned char*>(base)+offset;}
const void* Offset(const void* base,unsigned offset){return static_cast<const unsigned char*>(base)+offset;}
void CopyWord(void* out,const void* in){Field<unsigned>(out,0)=Field<unsigned>(in,0);}
void CopyMatrix(void* out,const void* in){std::memcpy(out,in,64);}
void CopyRow(void* out,const void* in){std::memcpy(out,in,16);}
void Normalize(void* out,const void* in){math::NormaliseThreeBody(static_cast<float*>(out),static_cast<const float*>(in));}
void* ScaleAdd(void* out,const void* base,const void* direction,float scale) {
    return math::MultiplyAdd3IntoFirst(static_cast<float*>(out),static_cast<const float*>(base),static_cast<const float*>(direction),scale);
}
void* Negated(const void* source,void* out){return math::Negate3IntoFromSelf(static_cast<const float*>(source),static_cast<float*>(out));}
void* Sum(const void* source,void* out,const void* other){return math::Add3IntoFirstFromSelf(static_cast<const float*>(source),static_cast<float*>(out),static_cast<const float*>(other));}
void Scale(void* value,float scale){math::Scale3InPlaceOwn(static_cast<float*>(value),scale);}
void BoxInitialize(void* low,void* high,const void* point){math::Copy3Twice(static_cast<float*>(low),static_cast<float*>(high),static_cast<const float*>(point));}
void BoxExpand(void* low,void* high,const void* point,float radius){math::GrowBoxBySphere(static_cast<float*>(low),static_cast<float*>(high),static_cast<const float*>(point),radius);}
void ResetPolygon(void* polygon) {
    for(unsigned offset: {0u,4u,8u,0x14u,0x18u,0x28u,0x30u,0x38u,0x40u,0x44u,0x4cu,0x58u,0x90u}) Field<unsigned>(polygon,offset)=0;
    for(unsigned offset: {0x10u,0x20u,0x24u,0x34u}) Field<unsigned>(polygon,offset)=0x42800000u;
    for(unsigned offset: {0x80u,0x84u,0x88u,0x8cu}) Field<unsigned>(polygon,offset)=0x80808080u;
    for(unsigned offset: {0x48u,0x50u,0x54u,0x5cu}) Field<unsigned>(polygon,offset)=0x3f800000u;
}
// Each overloaded operation models one x87 arithmetic instruction. PC24 keeps
// the extended exponent range; only Narrow publishes a binary32 scratch cell.
template<class Real> struct FlareScalar {
    math::Calculation value;
    FlareScalar()=default;
    template<class T> requires std::is_arithmetic_v<T>
    FlareScalar(T incoming):value(incoming){}
    operator math::Calculation()const{return value;}
    static FlareScalar Rounded(math::Calculation value){return math::RoundCalculation<Real>(value);}
    friend FlareScalar operator+(FlareScalar a,FlareScalar b){return Rounded(a.value+b.value);}
    friend FlareScalar operator-(FlareScalar a,FlareScalar b){return Rounded(a.value-b.value);}
    friend FlareScalar operator*(FlareScalar a,FlareScalar b){return Rounded(a.value*b.value);}
    friend FlareScalar operator/(FlareScalar a,FlareScalar b){return Rounded(a.value/b.value);}
    FlareScalar operator-()const{return -value;}
#define NFS_FLARE_BINARY(op) \
    template<class T> requires std::is_arithmetic_v<T> friend FlareScalar operator op(FlareScalar a,T b){return a op FlareScalar(b);} \
    template<class T> requires std::is_arithmetic_v<T> friend FlareScalar operator op(T a,FlareScalar b){return FlareScalar(a) op b;}
    NFS_FLARE_BINARY(+) NFS_FLARE_BINARY(-) NFS_FLARE_BINARY(*) NFS_FLARE_BINARY(/)
#undef NFS_FLARE_BINARY
};
struct FlareWorkspace;
template<class Real> class NativeFlare {
    using Scalar=FlareScalar<Real>;
    static Scalar Wide(float value){return value;}
    static float Narrow(Scalar value){return math::StoreCalculation32(value.value);}
    static void* Difference(const void* source,void* out,const void* other) {
        const auto* a=static_cast<const float*>(source);const auto* b=static_cast<const float*>(other);
        const Scalar x=Wide(a[0])-b[0],y=Wide(a[1])-b[1],z=Wide(a[2])-b[2];
        auto* result=static_cast<float*>(out);result[0]=Narrow(x);result[1]=Narrow(y);result[2]=Narrow(z);return out;
    }
    static int DegreesToPacked(float value){return math::IntegerConversion::ToInt32(Narrow(Wide(value)*65536.0f))/360;}
    static void PutCorner(void* polygon,void* corner,unsigned offset,bool xBeforeZ=false) {
        const Scalar y=Field<float>(corner,4),z=Field<float>(corner,8);const unsigned x=Field<unsigned>(corner,0);
        Field<float>(polygon,offset+4)=Narrow(y);if(xBeforeZ)Field<unsigned>(polygon,offset)=x;
        Field<float>(polygon,offset+8)=Narrow(z);if(!xBeforeZ)Field<unsigned>(polygon,offset)=x;
    }
    FlareEnvironment& environment;
    void ConfigureReflectionRadius(FlareArguments&);
    void ResolveReflectionHeight(FlareArguments&,FlareWorkspace&,const void*);
    bool PlaceAndTestVisibility(FlareArguments&,FlareWorkspace&);
    bool ApplyViewerFacing(FlareArguments&,FlareWorkspace&);
    bool ApplyDistanceFade(FlareArguments&,FlareWorkspace&);
    void PrepareCameraAxes(FlareArguments&,FlareWorkspace&);
    void RenderGlowLayers(FlareArguments&,FlareWorkspace&);
    void DrawGlowLayer(FlareArguments&,FlareWorkspace&,const volatile FlareGlowParameters&);
    void OrientQuadAxes(FlareArguments&,FlareWorkspace&);
    unsigned PrepareQuadColour(FlareArguments&,FlareWorkspace&);
    void SubmitQuad(FlareArguments&,FlareWorkspace&,void*);
public:
    explicit NativeFlare(FlareEnvironment& environment):environment(environment){}
    int RenderBorrowed(FlareArguments&);
};
struct FlareWorkspace {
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

template<class Real> int NativeFlare<Real>::RenderBorrowed(FlareArguments& arguments) {



    if (environment.enabled == 0) return 0;
    ConfigureReflectionRadius(arguments);

    FlareWorkspace work;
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
template<class Real> void NativeFlare<Real>::ConfigureReflectionRadius(FlareArguments& arguments) {
    if (arguments.kind != 2) return;
    const volatile float* const scene = environment.reflectionBlend;
    const Scalar blend = scene != nullptr
        ? Wide(*scene)
        : Wide(0.0f);
    const Scalar upper = environment.reflectionUpper;
    const Scalar lower = environment.reflectionLower;
    const Scalar scaled = (upper - lower) * blend;
    environment.reflectionRadius =
        Narrow(scaled + environment.reflectionLower);
}

// 0x5053fa..0x5054f4: reflection height, retaining the first matrix capture.
template<class Real> void NativeFlare<Real>::ResolveReflectionHeight(FlareArguments& arguments,
        FlareWorkspace& work, const void* matrix) {
    const Scalar zero = 0.0f;
    const bool explicitHeight = Wide(arguments.height) != zero;
    if (!explicitHeight && Field<unsigned>(work.flare, 0x1c) != 0x4479c000u &&
        arguments.reflection != 1) return;

    // The source word order and the in-place transform are native.
    const unsigned y = Field<unsigned>(work.flare, 0x14);
    const unsigned x = Field<unsigned>(work.flare, 0x10);
    work.Word(FlareWorkspace::WorkingPointY) = y;
    work.Word(FlareWorkspace::WorkingPoint) = x;
    CopyWord(work.At(FlareWorkspace::WorkingPointZ), Offset(work.flare, 0x18));
    ::nfs::math::eMulVector3(work.At(FlareWorkspace::WorkingPoint), matrix, work.At(FlareWorkspace::WorkingPoint));
    if (explicitHeight) {
        const Scalar difference = Wide(work.Float(FlareWorkspace::WorkingPointZ)) - arguments.height;
        Field<float>(work.flare, 0x1c) = Narrow(Wide(arguments.height) - difference);
        return;
    }

    work.Float(FlareWorkspace::ProbeOrBoxMinimum) = Narrow(-Wide(work.Float(FlareWorkspace::WorkingPointY)));
    CopyWord(work.At(FlareWorkspace::ProbeZ), work.At(FlareWorkspace::WorkingPoint));
    CopyWord(work.At(FlareWorkspace::ProbeY), work.At(FlareWorkspace::WorkingPointZ));
    if (environment.flowState == 6) {
        work.Word(FlareWorkspace::RedOrQueryState) = 0;
        work.Word(FlareWorkspace::QueryKind) = 3;
        ::nfs::world::WorldHeightAtPoint(environment.world,
            static_cast<const float*>(work.At(FlareWorkspace::ProbeOrBoxMinimum)),
            const_cast<float*>(&work.Float(FlareWorkspace::GroundHeight)), nullptr);
        const Scalar difference = Wide(work.Float(FlareWorkspace::WorkingPointZ)) - work.Float(FlareWorkspace::GroundHeight);
        Field<float>(work.flare, 0x1c) = Narrow(Wide(work.Float(FlareWorkspace::GroundHeight)) - difference);
    } else {
        CopyWord(Offset(work.flare, 0x1c), work.At(FlareWorkspace::WorkingPointZ));
    }
}

// 0x5054f7..0x505780: world placement and the kind-specific visibility test.
template<class Real> bool NativeFlare<Real>::PlaceAndTestVisibility(FlareArguments& arguments,
        FlareWorkspace& work) {
    const unsigned x = Field<unsigned>(work.flare, 0x10);
    const unsigned y = Field<unsigned>(work.flare, 0x14);
    const unsigned z = Field<unsigned>(work.flare, 0x18);
    work.positionSource = Offset(work.flare, 0x10);
    work.Word(FlareWorkspace::FlarePosition) = x;
    work.Word(FlareWorkspace::FlarePositionY) = y;
    work.Word(FlareWorkspace::FlarePositionZ) = z;
    CopyMatrix(work.At(FlareWorkspace::PlacementMatrix), arguments.localWorld);
    const int kind = arguments.kind;
    if (kind == 2 || kind == 1) {
        if (kind == 2) {
            const unsigned mirrored = Field<unsigned>(work.flare, 0x1c);
            if (mirrored == 0x4479c000u || mirrored == 0x461c3c00u) return false;
        }
        ::nfs::math::eMulVector3(
            work.At(FlareWorkspace::WorldPosition), work.At(FlareWorkspace::PlacementMatrix), work.At(FlareWorkspace::FlarePosition));
        if (kind == 2) {
            CopyWord(work.At(FlareWorkspace::WorldPositionZ), Offset(work.flare, 0x1c));
        } else {
            work.Float(FlareWorkspace::LayerAmount)=environment.ordinaryRadius;
        }
        BoxInitialize(
            work.At(FlareWorkspace::ProbeOrBoxMinimum), work.At(FlareWorkspace::WorkingPoint), work.At(FlareWorkspace::WorldPosition));
        const float radius = kind == 2
            ? environment.reflectionRadius : work.Float(FlareWorkspace::LayerAmount);
        BoxExpand(
            work.At(FlareWorkspace::ProbeOrBoxMinimum), work.At(FlareWorkspace::WorkingPoint), work.At(FlareWorkspace::WorldPosition), radius);
        if (static_cast<::nfs::render::SceneView*>(arguments.view)->ClassifyBounds(work.At(FlareWorkspace::ProbeOrBoxMinimum), work.At(FlareWorkspace::WorkingPoint), nullptr) == 0) return false;
        if (kind == 2) {
            const Scalar axisZ = Field<float>(work.flare, 0x28);
            const unsigned axisX = Field<unsigned>(work.flare, 0x20);
            const unsigned axisY = Field<unsigned>(work.flare, 0x24);
            work.Float(FlareWorkspace::FlareAxisZ) = Narrow(-axisZ);
            work.Word(FlareWorkspace::FlareAxis) = axisX;
            work.Word(FlareWorkspace::FlareAxisY) = axisY;
            return true;
        }
    } else {
        if ((kind == 3 || kind == 4) && work.type != 0x11 &&
            work.type != 0x12 && work.type != 0x14 && work.type != 0x13 &&
            !ApplyViewerFacing(arguments, work)) return false;
        ::nfs::math::eMulVector3(
            work.At(FlareWorkspace::WorldPosition), work.At(FlareWorkspace::PlacementMatrix), work.At(FlareWorkspace::FlarePosition));
        if (ScenePointVisible(*arguments.view, static_cast<float*>(work.At(FlareWorkspace::WorldPosition))) == 0) return false;
    }
    CopyWord(work.At(FlareWorkspace::FlareAxis), Offset(work.flare, 0x20));
    CopyWord(work.At(FlareWorkspace::FlareAxisY), Offset(work.flare, 0x24));
    CopyWord(work.At(FlareWorkspace::FlareAxisZ), Offset(work.flare, 0x28));
    return true;
}

template<class Real> bool NativeFlare<Real>::ApplyViewerFacing(FlareArguments& arguments,
        FlareWorkspace& work) {
    FlareViewer* const entry = environment.services.FirstViewer(*arguments.view);
    if (entry == nullptr) return true;
    const void* const other = entry->Camera();
    if (other != nullptr) {
        Difference(
            work.positionSource, work.At(FlareWorkspace::WorkingPoint), Offset(other, 0x20));
        Normalize(work.At(FlareWorkspace::WorkingPoint), work.At(FlareWorkspace::WorkingPoint));
        const Scalar y = Wide(work.Float(FlareWorkspace::WorkingPointY)) * Field<float>(other, 0x54);
        const Scalar z = Wide(work.Float(FlareWorkspace::WorkingPointZ)) * Field<float>(other, 0x58);
        const Scalar facing = (y + z) +
            Wide(work.Float(FlareWorkspace::WorkingPoint)) * Field<float>(other, 0x50);
        if (!(facing >= environment.viewerFacingThreshold)) return false;
        const Scalar above = facing - environment.viewerFacingThreshold;
        const Scalar one = 1.0f;
        const Scalar edge = environment.viewerFacingThreshold;
        arguments.intensity = Narrow(above / (one - edge));
    }
    // Only this owner-query path reloads EBX from the physical flare cell.
    work.flare = arguments.flare;
    return true;
}

// 0x505787..0x50584d: squared distance is stored as a float before comparison.
template<class Real> bool NativeFlare<Real>::ApplyDistanceFade(FlareArguments& arguments,
        FlareWorkspace& work) {
    CopyWord(work.At(FlareWorkspace::WorkingPoint), Offset(work.camera, 0x40));
    CopyWord(work.At(FlareWorkspace::WorkingPointY), Offset(work.camera, 0x44));
    CopyWord(work.At(FlareWorkspace::WorkingPointZ), Offset(work.camera, 0x48));
    Difference(
        work.At(FlareWorkspace::WorkingPoint), work.At(FlareWorkspace::EyeDirection), work.At(FlareWorkspace::WorldPosition));
    const Scalar z = Wide(work.Float(FlareWorkspace::EyeDirectionZ)) * work.Float(FlareWorkspace::EyeDirectionZ);
    const int kind = arguments.kind;
    const Scalar y = Wide(work.Float(FlareWorkspace::EyeDirectionY)) * work.Float(FlareWorkspace::EyeDirectionY);
    work.Float(FlareWorkspace::DistanceFade) = 1.0f;
    work.Float(FlareWorkspace::DistanceScaleOrAlpha) = Narrow((z + y) + Wide(work.Float(FlareWorkspace::EyeDirection)) * work.Float(FlareWorkspace::EyeDirection));
    Scalar nearLimit = environment.nearSquared;
    Scalar farLimit = environment.farSquared;
    if (kind == 1) {
        nearLimit = environment.nearOrdinarySquared;
        farLimit = environment.farOrdinarySquared;
    } else if (kind == 2) {
        nearLimit = environment.nearSquared;
        farLimit = environment.farSquared;
    }
    if (Wide(work.Float(FlareWorkspace::DistanceScaleOrAlpha)) > farLimit) return false;
    if (Wide(work.Float(FlareWorkspace::DistanceScaleOrAlpha)) > nearLimit) {
        work.Float(FlareWorkspace::DistanceFade) = Narrow(Wide(1.0f) -
            (Wide(work.Float(FlareWorkspace::DistanceScaleOrAlpha)) - nearLimit) / (farLimit - nearLimit));
    }
    return true;
}

// 0x50584f..0x505a0c: camera facing, persistent axes and depth/scale ratio.
template<class Real> void NativeFlare<Real>::PrepareCameraAxes(FlareArguments& arguments,
        FlareWorkspace& work) {
    Normalize(work.At(FlareWorkspace::EyeDirection), work.At(FlareWorkspace::EyeDirection));
    CopyMatrix(work.At(FlareWorkspace::FacingMatrix), arguments.localWorld);
    for (unsigned word = 0; word != 4; ++word) {
        work.Word(FlareWorkspace::WorkingPoint + word * sizeof(unsigned)) = 0;
    }
    CopyRow(work.At(FlareWorkspace::FacingZeroRow), work.At(FlareWorkspace::WorkingPoint));
    ::nfs::math::eMulVector3(
        work.At(FlareWorkspace::WorldAxis), work.At(FlareWorkspace::FacingMatrix), work.At(FlareWorkspace::FlareAxis));
    const Scalar z = Wide(work.Float(FlareWorkspace::WorldAxisZ)) * work.Float(FlareWorkspace::EyeDirectionZ);
    const Scalar y = Wide(work.Float(FlareWorkspace::WorldAxisY)) * work.Float(FlareWorkspace::EyeDirectionY);
    work.Float(FlareWorkspace::Facing) = Narrow((z + y) + Wide(work.Float(FlareWorkspace::EyeDirection)) * work.Float(FlareWorkspace::WorldAxis));
    if ((work.flags & 1) != 0) {
        work.Float(FlareWorkspace::Facing) = Narrow(__builtin_fabsl(Wide(work.Float(FlareWorkspace::Facing))));
    } else if (Wide(work.Float(FlareWorkspace::Facing)) < 0.0f) {
        work.Word(FlareWorkspace::Facing) = 0;
    }

    for (unsigned axis = 0; axis != 3; ++axis) {
        CopyWord(work.At(FlareWorkspace::CameraRight + axis * 4), Offset(work.camera, axis * 0x10));
    }
    for (unsigned axis = 0; axis != 3; ++axis) {
        CopyWord(work.At(FlareWorkspace::CameraUp + axis * 4), Offset(work.camera, 4 + axis * 0x10));
    }
    for (unsigned axis = 0; axis != 3; ++axis) {
        CopyWord(work.At(FlareWorkspace::CameraForward + axis * 4), Offset(work.camera, 8 + axis * 0x10));
    }
    CopyMatrix(work.At(FlareWorkspace::CameraMatrix), work.camera);
    work.Word(FlareWorkspace::DistanceScaleOrAlpha) = Field<unsigned>(arguments.view,
        __builtin_offsetof(SceneView, projectionScale));
    ::nfs::math::eMulVector3(
        work.At(FlareWorkspace::ViewPosition), work.At(FlareWorkspace::CameraMatrix), work.At(FlareWorkspace::WorldPosition));
    const Scalar ratio = Wide(work.Float(FlareWorkspace::ViewPositionZ)) / work.Float(FlareWorkspace::DistanceScaleOrAlpha);
    for (unsigned axis = 0; axis != 3; ++axis) {
        CopyWord(work.At(FlareWorkspace::Origin + axis * 4), work.At(FlareWorkspace::WorldPosition + axis * 4));
        CopyWord(work.At(FlareWorkspace::TowardEye + axis * 4), work.At(FlareWorkspace::EyeDirection + axis * 4));
    }
    work.Float(FlareWorkspace::DepthScale) = Narrow(ratio);
}

// 0x505a10..0x505e62: the pair and the axes remain held across both layers.
template<class Real> void NativeFlare<Real>::RenderGlowLayers(FlareArguments& arguments,
        FlareWorkspace& work) {
    const auto* const layers = static_cast<unsigned>(work.type)<environment.layerCount ? environment.layers+work.type : nullptr;
    if (layers == nullptr) return;
    for (const auto* const glow : *layers) {
        if (glow != nullptr) DrawGlowLayer(arguments, work, *glow);
    }
}

template<class Real> void NativeFlare<Real>::DrawGlowLayer(FlareArguments& arguments,
        FlareWorkspace& work, const volatile FlareGlowParameters& glow) {
    void* const texture = arguments.kind == 2
        ? environment.services.ReflectionTexture()
        : environment.services.Texture(glow.textureIndex);
    if (texture == nullptr) return;
    // The first store is a raw MOV; the power path reads intensity again.
    CopyWord(const_cast<float*>(&environment.currentIntensity),const_cast<const float*>(&arguments.intensity));
    if ((work.flags & 4) != 0) {
        const Scalar power = ::nfs::math::Power(
            Wide(work.Float(FlareWorkspace::Facing)), Wide(glow.facingExponent));
        const Scalar lit = power * arguments.intensity;
        environment.currentIntensity = Narrow(lit);
        if (lit > 1.0f) {
            environment.currentIntensity=1.0f;
        }
    }
    const Scalar upper = glow.maximumSize;
    const Scalar lower = glow.minimumSize;
    const Scalar scaled = (upper - lower) * environment.currentIntensity;
    const Scalar bright = scaled + glow.minimumSize;
    work.Float(FlareWorkspace::LayerAmount) = Narrow(bright);
    if (bright <= 0.0f) return;
    ScaleAdd(
        work.At(FlareWorkspace::WorkingPoint), work.At(FlareWorkspace::Origin), work.At(FlareWorkspace::TowardEye), glow.eyeOffset);
    if (Wide(work.Float(FlareWorkspace::DepthScale)) < glow.minimumDepthScale) {
        CopyWord(work.At(FlareWorkspace::DepthScale), const_cast<const float*>(&glow.minimumDepthScale));
    }
    if (Wide(work.Float(FlareWorkspace::DepthScale)) > glow.maximumDepthScale) {
        CopyWord(work.At(FlareWorkspace::DepthScale), const_cast<const float*>(&glow.maximumDepthScale));
    }
    work.Float(FlareWorkspace::LayerAmount) = Narrow(
        Wide(work.Float(FlareWorkspace::LayerAmount)) * work.Float(FlareWorkspace::DepthScale) * arguments.sizeScale);
    ResetPolygon(work.At(FlareWorkspace::Quad));
    work.Float(FlareWorkspace::RedOrQueryState) = Narrow(Wide(environment.currentIntensity) * glow.red);
    work.Float(FlareWorkspace::Green) = Narrow(Wide(environment.currentIntensity) * glow.green);
    work.Float(FlareWorkspace::Blue) = Narrow(Wide(environment.currentIntensity) * glow.blue);
    const Scalar fadedOpacity = Wide(environment.currentIntensity) *
        glow.opacity * work.Float(FlareWorkspace::DistanceFade);
    const Scalar opacity = fadedOpacity + fadedOpacity;
    work.Float(FlareWorkspace::DistanceScaleOrAlpha) = Narrow(opacity);
    if (opacity > 255.0f) work.Float(FlareWorkspace::DistanceScaleOrAlpha) = 255.0f;
    OrientQuadAxes(arguments, work);
    const unsigned colour = PrepareQuadColour(arguments, work);
    for (unsigned vertex = 0; vertex != 4; ++vertex) {
        Field<unsigned>(work.At(FlareWorkspace::Quad), 0x80 + vertex * 4) = colour;
    }
    SubmitQuad(arguments, work, texture);
}

// 0x505b67..0x505c6d: axes deliberately accumulate across the layer pair.
template<class Real> void NativeFlare<Real>::OrientQuadAxes(FlareArguments& arguments,
        FlareWorkspace& work) {
    if (arguments.kind == 0) {
        Normalize(work.At(FlareWorkspace::CameraForward), work.At(FlareWorkspace::CameraForward));
        SceneView* const view = arguments.view;
        ProjectScenePoint(*view,static_cast<float*>(work.At(FlareWorkspace::ProbeOrBoxMinimum)),static_cast<float*>(work.At(FlareWorkspace::Origin)),environment.backbufferWidth,environment.backbufferHeight);
        const int width = environment.backbufferWidth;
        environment.currentRotation = Narrow(
            Wide(work.Float(FlareWorkspace::ProbeOrBoxMinimum)) / static_cast<Scalar>(width) *
            environment.rotationScale);
        const int angle = DegreesToPacked(environment.currentRotation);
        ::nfs::math::AxisAngleToAffine_6bd980(work.At(FlareWorkspace::SpinMatrix), work.At(FlareWorkspace::CameraForward), angle);
        ::nfs::math::eMulVector3(work.At(FlareWorkspace::CameraRight), work.At(FlareWorkspace::SpinMatrix), work.At(FlareWorkspace::CameraRight));
        ::nfs::math::eMulVector3(work.At(FlareWorkspace::CameraUp), work.At(FlareWorkspace::SpinMatrix), work.At(FlareWorkspace::CameraUp));
    }
    const float amount = work.Float(FlareWorkspace::LayerAmount);
    Scale(work.At(FlareWorkspace::CameraRight), amount);
    Scale(work.At(FlareWorkspace::CameraUp), amount);
    if (arguments.kind == 2) {
        const Scalar distance = Wide(Field<float>(work.flare, 0x18)) -
            Field<float>(work.flare, 0x1c);
        float stretch;
        if (distance < environment.reflectionStretchThreshold) {
            stretch = Narrow(Wide(environment.reflectionRadius) *
                0.5f);
        } else {
            stretch = environment.reflectionRadius;
        }
        Scale(work.At(FlareWorkspace::CameraUp), stretch);
    }
}

template<class Real> unsigned NativeFlare<Real>::PrepareQuadColour(FlareArguments& arguments,
        FlareWorkspace& work) {
    using ::nfs::math::IntegerConversion;
    if (arguments.colourOverride != 0) {
        const unsigned alpha = static_cast<unsigned>(IntegerConversion::ToInt32(Wide(work.Float(FlareWorkspace::DistanceScaleOrAlpha))));
        return (alpha << 24) | arguments.colourOverride;
    }
    unsigned colour = static_cast<unsigned>(IntegerConversion::ToInt32(Wide(work.Float(FlareWorkspace::DistanceScaleOrAlpha))));
    colour = (colour << 8) | static_cast<unsigned>(IntegerConversion::ToInt32(Wide(work.Float(FlareWorkspace::Blue))));
    colour = (colour << 8) | static_cast<unsigned>(IntegerConversion::ToInt32(Wide(work.Float(FlareWorkspace::Green))));
    colour = (colour << 8) | static_cast<unsigned>(IntegerConversion::ToInt32(Wide(work.Float(FlareWorkspace::RedOrQueryState))));
    return colour;
}

// 0x505cc6..0x505e49: construct the four corners, then submit the held texture.
template<class Real> void NativeFlare<Real>::SubmitQuad(FlareArguments& arguments,
        FlareWorkspace& work, void* texture) {
    void* made = Negated(work.At(FlareWorkspace::CameraRight), work.At(FlareWorkspace::FirstNegatedRight));
    made = Difference(made, work.At(FlareWorkspace::FirstEdge), work.At(FlareWorkspace::CameraUp));
    made = Sum(work.At(FlareWorkspace::WorkingPoint), work.At(FlareWorkspace::FirstCorner), made);
    PutCorner(work.At(FlareWorkspace::Quad), made, 0);

    made = Difference(work.At(FlareWorkspace::CameraRight), work.At(FlareWorkspace::SecondEdge), work.At(FlareWorkspace::CameraUp));
    made = Sum(work.At(FlareWorkspace::WorkingPoint), work.At(FlareWorkspace::SecondCorner), made);
    PutCorner(work.At(FlareWorkspace::Quad), made, 0x10, true);

    made = Sum(work.At(FlareWorkspace::CameraRight), work.At(FlareWorkspace::ThirdEdge), work.At(FlareWorkspace::CameraUp));
    made = Sum(work.At(FlareWorkspace::WorkingPoint), work.At(FlareWorkspace::ThirdCorner), made);
    PutCorner(work.At(FlareWorkspace::Quad), made, 0x20, true);

    made = Negated(work.At(FlareWorkspace::CameraRight), work.At(FlareWorkspace::FourthNegatedRight));
    made = Sum(made, work.At(FlareWorkspace::FourthEdge), work.At(FlareWorkspace::CameraUp));
    made = Sum(work.At(FlareWorkspace::WorkingPoint), work.At(FlareWorkspace::FourthCorner), made);
    PutCorner(work.At(FlareWorkspace::Quad), made, 0x30);
    environment.services.Quad(*arguments.view,work.At(FlareWorkspace::Quad),texture);
}

} // namespace
int RenderFlare(FlareEnvironment& environment,FlareArguments& arguments) {
    return math::WithPrecision([&]<class Real>(){return NativeFlare<Real>(environment).RenderBorrowed(arguments);});
}
} // namespace nfs::render

#include "game/render/passes/record_quad_publication.h"
namespace nfs::render {
FlareViewer* FlareGpuServices::FirstViewer(SceneView& view){return resources.FirstViewer(view);}
void* FlareGpuServices::Texture(int index){return resources.Texture(index);}
void* FlareGpuServices::ReflectionTexture(){return resources.ReflectionTexture();}
void FlareGpuServices::Quad(SceneView&,const void* polygon,void* texture) {
    PublishRecordQuad(pipeline,polygon,texture,nullptr);
}
}
