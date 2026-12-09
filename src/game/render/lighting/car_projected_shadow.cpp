#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/render/lighting/car_projected_shadow.h"
#include "game/render/geometry/immediate_strip.h"
#include "game/render/lighting/car_shadow_hull.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/x87.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstddef>

// Accepted immediate services: their bodies and registration contracts stay put.
namespace nfs::sweep41 {
void sh_Setup(const float*);
}
namespace nfs::dead { void eAddColour(unsigned); }
namespace nfs::math { void* eMulVector3(void*, const void*, const void*); }
namespace nfs::sweep12 { void exAddColour(unsigned); }

namespace nfs::render {
namespace {

struct __attribute__((may_alias)) PayloadWord { unsigned value; };
unsigned RawWord(const void* p) {
    return reinterpret_cast<const volatile PayloadWord*>(p)->value;
}

// Only fields touched by this operation are named. The embedded world-position
// record begins at +48; groundFlags is its status byte at +30.
struct __attribute__((may_alias)) ProjectedShadowRecord {
    unsigned char unk_00[0x44];
    void* volatile piece;
    unsigned char worldPosition[0x30];
    volatile unsigned char groundFlags;
    unsigned char unk_79[0x5b];
    void* volatile stripOwner;
    unsigned char unk_d8[0x1550];
    volatile int viewIndex;
};
static_assert(offsetof(ProjectedShadowRecord, groundFlags) == 0x78);
static_assert(offsetof(ProjectedShadowRecord, stripOwner) == 0xd4);
static_assert(offsetof(ProjectedShadowRecord, viewIndex) == 0x1628);
ProjectedShadowRecord& Record(void* p) {
    return *static_cast<ProjectedShadowRecord*>(p);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Each `fstp dword` of the original rounds; the type alone does not.
inline float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}

inline long double Wide(float value) { return value; }

// Existing accepted transport boundaries are retained below; no callee body
// is moved into this owner. UV parameters are raw constant words. EndStrip
// retains its historical outgoing view word, independent of the public front.
// 0x00789C90 WWorldPos::FindClosestFace: thiscall, three words, `ret 0xC`.
using ProjectedShadowFaceFn = bool NFS_THISCALL(void* self, void* piece,
    const void* point, void* third);
// 0x00768200 WWorldPos::HeightAtPoint: thiscall, one word, st(0).
using ProjectedShadowHeightFn = long double NFS_THISCALL(void* self,
    const void* point);
// 0x006BEC20 eAddVertex, 0x006BED00 exAddVertex: cdecl, three words read.
using ProjectedShadowVertexFn = void(const void* vertex);
// 0x006BEBE0 eAddUV, 0x006BECC0 exAddUV: cdecl, two float words.
using ProjectedShadowUvFn = void(unsigned u, unsigned v);
// 0x006CF970 eEndStrip, 0x006CF930 exEndStrip: cdecl, one word.
using ProjectedShadowEndFn = void(void* view);

constexpr unsigned kUvEdge = 0x3e1eb852u;  // 0.155f

// 0x00743D50..0x00743D85: the point pushed away from the centre by the
// scale at 0x00903658, height kept as a word.
void ExtrudeEdge(const float* point, const float* centre, unsigned* out) {
    out[2] = RawWord(point + 2);
    out[0] = std::bit_cast<unsigned>(Narrow(
        (Wide(point[0]) - centre[0]) * NFS_OBJ(data_00903658) +
        centre[0]));
    out[1] = std::bit_cast<unsigned>(Narrow(
        (Wide(point[1]) - centre[1]) * NFS_OBJ(data_00903658) +
        centre[1]));
}

} // namespace

struct __attribute__((may_alias)) ProjectedShadowArguments {
    void* view;
    const float* position;
    const void* matrix;
    void* unused;
    void* texture;
    int index;
};
static_assert(sizeof(ProjectedShadowArguments) == 24);
static_assert(offsetof(ProjectedShadowArguments, index) == 20);

struct ProjectedCarShadowFrame {
    explicit ProjectedCarShadowFrame(volatile ProjectedShadowArguments& args)
        : incoming(args) {}
    volatile ProjectedShadowArguments& incoming;
    const float* position;
    unsigned height;
    volatile int count = 16;
    const float* points;
    int hullSize;
    unsigned colour;
    float centre[3];
};

void CarProjectedShadow::Draw(ProjectedCarShadowFrame& frame) {
    if (frame.incoming.index >= 3) return;
    frame.position = frame.incoming.position;
    ::nfs::sweep41::sh_Setup(frame.position);
    frame.height = RawWord(frame.position + 2);
    ProjectCorners(frame);
    if (!PrepareHull(frame)) return;
    SubmitInterior(frame);
    SubmitFringe(frame);
}

__attribute__((optimize("no-tree-dominator-opts")))
void CarProjectedShadow::ProjectCorners(ProjectedCarShadowFrame& frame) {
    auto& record = Record(record_);
    const float* const position = frame.position;
    unsigned height = frame.height;
    // 0x0074395F..0x007439A1: mode 6 asks the world for the ground height.
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6) {
        unsigned point[3];
        point[0] = std::bit_cast<unsigned>(Narrow(-Wide(position[1])));
        point[1] = RawWord(position + 2);
        point[2] = RawWord(position);
        void* const where = static_cast<unsigned char*>(record_) + 0x48;
        ::nfs::CodeAt<ProjectedShadowFaceFn>(0x00789c90u)(
            where, record.piece, point, nullptr);
        if ((record.groundFlags & 1u) != 0u) {
            height = std::bit_cast<unsigned>(Narrow(
                ::nfs::CodeAt<ProjectedShadowHeightFn>(0x00768200u)(where,
                                                                 point)));
        }
    }

    // 0x007439A5..0x00743A33: the sixteen corners, projected.
    const unsigned scaleBits =
        RawWord(reinterpret_cast<const void*>(NFS_AT(bss_009AE498)));
    float* target = ::nfs::OpaqueAt<float>(NFS_AT(bss_009B0AC0));
    using CornerTable = decltype(copy::Data_00903554::field_04);
    static_assert(sizeof(CornerTable) == 16 * 0x10);
    const auto& corners = *::nfs::OpaqueAt<const CornerTable>(
        NFS_AT(data_00903554, offsetof(copy::Data_00903554, field_04)));
    for (const auto& corner : corners) {
        unsigned in[3];
        in[0] = std::bit_cast<unsigned>(
            Narrow(Wide(corner.field_00) * NFS_OBJ(rdata_008B2F0C)));
        in[2] = RawWord(reinterpret_cast<const unsigned char*>(&corner) +
            offsetof(copy::Data_00903554_04, unk_08));
        in[1] = std::bit_cast<unsigned>(
            Narrow(Wide(corner.field_04) * NFS_OBJ(rdata_008B2F10, .field_00)));
        float out[4];
        ::nfs::math::eMulVector3(out, frame.incoming.matrix, in);
        const long double lift =
            -((Wide(out[2]) - std::bit_cast<float>(height)) * std::bit_cast<float>(scaleBits));
        reinterpret_cast<volatile ::nfs::copy::Bss_009B0AC0_00*>(target)->field_00 =
            Narrow(Wide(NFS_OBJ(bss_009B27D0)) * lift + out[0]);
        reinterpret_cast<volatile ::nfs::copy::Bss_009B0AC0_00*>(target)->field_04 =
            Narrow(Wide(NFS_OBJ(bss_009B27D4)) * lift + out[1]);
        target += 4;
    }

    frame.height = height;
}

__attribute__((optimize("no-tree-dominator-opts")))
bool CarProjectedShadow::PrepareHull(ProjectedCarShadowFrame& frame) {
    auto& record = Record(record_);
    // 0x00743A35..0x00743AA0: the hull, smoothed for the car's own index.
    const int index = frame.incoming.index;
    const int flag = index != record.viewIndex ? 1 : 0;
    BuildCarShadowHull(
        record_, reinterpret_cast<void*>(NFS_AT(bss_009B0AC0)), record.piece,
        const_cast<int*>(&frame.count), frame.height, 0x3d75c28fu, flag);
    const float* points;
    int n;
    if (index == record.viewIndex) {
        n = SmoothCarShadowHull(frame.count);
        frame.count = n;
        points = CarShadowHull::SmoothedCoordinates();
    } else {
        n = frame.count;
        points = CarShadowHull::ProjectedCoordinates();
    }
    if (n < 3) {
        return false;
    }

    // 0x00743AA6..0x00743AE6: the centre, halfway to the opposite corner.
    const float* const opposite = points + (n / 2) * 4;
    float* const centre = frame.centre;
    const long double sumX = Wide(points[0]) + opposite[0];
    const long double sumY = Wide(opposite[1]) + points[1];
    const float sumZ = Narrow(Wide(opposite[2]) + points[2]);
    centre[0] = Narrow(sumX * NFS_OBJ(sharedGeneralHalf));
    centre[1] = Narrow(sumY * NFS_OBJ(sharedGeneralHalf));
    centre[2] = Narrow(Wide(sumZ) * NFS_OBJ(sharedGeneralHalf));

    // 0x00743AEA..0x00743B37: the extrusion scale and the alpha.
    NFS_OBJ(data_00903658) =
        Narrow(Wide(NFS_OBJ(groundShadowFadeStorage, .fade)) * NFS_OBJ(rdata_008B4BAC) +
               NFS_OBJ(rdata_008B2FD4, .field_00));
    int alpha = ::nfs::math::IntegerConversion::ToInt32(
        (Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - NFS_OBJ(groundShadowFadeStorage, .fade)) *
        NFS_OBJ(sharedFloat55));
    if (alpha <= 0) {
        alpha = 0;
    } else if (alpha > 0xfe) {
        alpha = 0xfe;
    }
    const unsigned colour = (static_cast<unsigned>(alpha) << 24) | 0x808080u;
    if (Global<int>(NFS_AT(data_0090365C)) == 0) {
        return false;
    }

    frame.points = points;
    frame.hullSize = n;
    frame.colour = colour;
    return true;
}

__attribute__((optimize("no-tree-dominator-opts")))
void CarProjectedShadow::SubmitInterior(ProjectedCarShadowFrame& frame) {
    const float* const points = frame.points;
    const int n = frame.hullSize;
    const float* const centre = frame.centre;
    const unsigned colour = frame.colour;
    // 0x00743B45..0x00743C1B: quads of two hull edges and the centre.
    const int last = (n & ~1) - 1;
    const unsigned char* edge = reinterpret_cast<const unsigned char*>(points);
    for (int i = 0; i < last; i += 2) {
        void* const texture = frame.incoming.texture;
        void* const stripOwner = Record(record_).stripOwner;
        if (ImmediateStrip::Begin(stripOwner, 4u, texture)) {
            ::nfs::CodeAt<ProjectedShadowVertexFn>(0x006bec20u)(edge);
            ::nfs::CodeAt<ProjectedShadowVertexFn>(0x006bec20u)(centre);
            ::nfs::CodeAt<ProjectedShadowVertexFn>(0x006bec20u)(edge + 0x10);
            ::nfs::CodeAt<ProjectedShadowVertexFn>(0x006bec20u)(
                points + ((i + 2) % n) * 4);
            ::nfs::dead::eAddColour(colour);
            ::nfs::dead::eAddColour(colour);
            ::nfs::dead::eAddColour(colour);
            ::nfs::dead::eAddColour(colour);
            ::nfs::CodeAt<ProjectedShadowUvFn>(0x006bebe0u)(kUvEdge, 0u);
            ::nfs::CodeAt<ProjectedShadowUvFn>(0x006bebe0u)(0u, 0u);
            ::nfs::CodeAt<ProjectedShadowUvFn>(0x006bebe0u)(kUvEdge, 0u);
            ::nfs::CodeAt<ProjectedShadowUvFn>(0x006bebe0u)(kUvEdge, 0u);
            ::nfs::CodeAt<ProjectedShadowEndFn>(0x006cf970u)(frame.incoming.view);
        }
        edge += 0x20;
    }

    // 0x00743C25..0x00743CA2: an odd hull closes with a triangle.
    if ((n & 1) != 0) {
        void* const texture = frame.incoming.texture;
        void* const stripOwner = Record(record_).stripOwner;
        if (ImmediateStrip::Begin(stripOwner, 3u, texture)) {
            ::nfs::CodeAt<ProjectedShadowVertexFn>(0x006bec20u)(points + n * 4 - 4);
            ::nfs::CodeAt<ProjectedShadowVertexFn>(0x006bec20u)(centre);
            ::nfs::CodeAt<ProjectedShadowVertexFn>(0x006bec20u)(points);
            ::nfs::dead::eAddColour(colour);
            ::nfs::dead::eAddColour(colour);
            ::nfs::dead::eAddColour(colour);
            ::nfs::CodeAt<ProjectedShadowUvFn>(0x006bebe0u)(kUvEdge, 0u);
            ::nfs::CodeAt<ProjectedShadowUvFn>(0x006bebe0u)(0u, 0u);
            ::nfs::CodeAt<ProjectedShadowUvFn>(0x006bebe0u)(kUvEdge, 0u);
            ::nfs::CodeAt<ProjectedShadowEndFn>(0x006cf970u)(frame.incoming.view);
        }
    }
}

__attribute__((optimize("no-tree-dominator-opts")))
void CarProjectedShadow::SubmitFringe(ProjectedCarShadowFrame& frame) {
    const float* const points = frame.points;
    const int n = frame.hullSize;
    const float* const centre = frame.centre;
    const unsigned colour = frame.colour;
    // 0x00743CA5..0x00743E8E: three runs of extruded edges, a third of the
    // hull each, the last taking the rest; each run closes on the next
    // corner (wrapping to the first).
    const int third = n / 3;
    int start = 0;
    int remaining = n;
    const float* run = points;
    for (int k = 0; k < 3; ++k) {
        const int length = ::nfs::Opaque(k + 1 < 3 ? third : remaining);
        void* const texture = frame.incoming.texture;
        void* const stripOwner = Record(record_).stripOwner;
        if (ImmediateStrip::Begin(stripOwner, length * 2 + 2, texture)) {
            int end = start;
            if (start < start + length) {
                const float* corner = run;
                for (int left = length; left != 0; --left) {
                    unsigned pushed[3];
                    ExtrudeEdge(corner, centre, pushed);
                    ::nfs::CodeAt<ProjectedShadowVertexFn>(0x006bed00u)(corner);
                    ::nfs::CodeAt<ProjectedShadowVertexFn>(0x006bed00u)(pushed);
                    ::nfs::sweep12::exAddColour(colour);
                    ::nfs::sweep12::exAddColour(colour);
                    ::nfs::CodeAt<ProjectedShadowUvFn>(0x006becc0u)(
                            kUvEdge, 0u);
                    ::nfs::CodeAt<ProjectedShadowUvFn>(0x006becc0u)(0x3f800000u, 0u);
                    corner += 4;
                }
                end = start + length;
            }
            if (end >= frame.count) {
                end = 0;
            }
            const float* const closing = points + end * 4;
            unsigned pushed[3];
            ExtrudeEdge(closing, centre, pushed);
            ::nfs::CodeAt<ProjectedShadowVertexFn>(0x006bed00u)(closing);
            ::nfs::CodeAt<ProjectedShadowVertexFn>(0x006bed00u)(pushed);
            ::nfs::sweep12::exAddColour(colour);
            ::nfs::sweep12::exAddColour(colour);
            ::nfs::CodeAt<ProjectedShadowUvFn>(0x006becc0u)(kUvEdge, 0u);
            ::nfs::CodeAt<ProjectedShadowUvFn>(0x006becc0u)(0x3f800000u, 0u);
            ::nfs::CodeAt<ProjectedShadowEndFn>(0x006cf930u)(frame.incoming.view);
        }
        remaining -= third;
        run += third * 4;
        start += third;
    }
}

namespace {
__attribute__((noipa)) void DrawIncoming(
    void* owner, volatile ProjectedShadowArguments* incoming) {
    // Hold the native EBX record independently of the caller's argument cells.
    asm volatile("" : "+r"(owner) : : "memory");
    ProjectedCarShadowFrame frame(*incoming);
    CarProjectedShadow projection(owner);
    projection.Draw(frame);
}
} // namespace

// Original S+4 is borrowed: matrix, texture and view are loaded after callbacks.
__attribute__((naked, noipa)) void NFS_THISCALL DrawCarProjectedShadow(
    void*, void*, const float*, const void*, void*, void*, int) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[draw]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $24"
        : : [draw] "i"(&DrawIncoming) : "memory");
}
} // namespace nfs::render
NFS_BIND_CODE(0x00743920, nfs::render::DrawCarProjectedShadow);
NFS_DIAGNOSTIC_CODE(0x00743920, nfs::render::DrawCarProjectedShadow);
#else
#include "game/render/lighting/car_shadow_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/geometry/legacy_geometry.h"
#include "platform/render.h"
#include <cmath>
#include <cstring>
namespace nfs::render {
namespace {
using W=math::Calculation;
void Position(CarShadowVertex& out,const float* point,unsigned colour,unsigned u) {
    std::memcpy(out.position,point,12);out.colour=colour;
    out.uv[0]=std::bit_cast<float>(u);out.uv[1]=0;
}
}
bool PlatformCarShadowStrips::Begin(void* owner,unsigned,const float* transform,bool) {
    currentOwner=owner;
    if(transform) {
        for(unsigned i=0;i<16;++i)std::memcpy(currentTransform+i,transform+i,4);
    } else for(unsigned i=0;i<16;++i)currentTransform[i]=i%5?0:1;
    return true;
}
void PlatformCarShadowStrips::Publish(void*,std::span<const CarShadowVertex> vertices,bool fringe) {
    material.Bind(currentOwner,currentTransform,fringe);
    platform::render::SetSurfaceVertexLayout(device,platform::render::SurfaceVertexLayout::PositionColourUv2);
    platform::render::SubmitVertices(device,platform::render::gpu::Primitive::TriangleStrip,
        vertices.size(),vertices.data(),sizeof(CarShadowVertex));
}
void SetupCarShadowLight(CarShadowLight& light,const float* position) {
    math::WithPrecision([&]<class F> {
        auto R=[](W value){return math::RoundCalculation<F>(value);};
        auto N=[](W value){return math::StoreCalculation32(value);};
        const float* reference=light.reference;
        if(!reference)reference=light.fallback;
        const float first=N(R(W(position[0])-reference[0]));
        const W second=R(W(position[1])-reference[1]);
        const W third=R(W(position[2])-reference[2]);
        light.direction[0]=first;light.direction[1]=N(second);light.direction[2]=N(third);
        const float planar=N(R(R(W(first)*first)+R(second*second)));
        const float lifted=N(-third);
        const int turn=math::TableAngle(N(R(std::sqrt(W(planar)))),lifted);
        if(static_cast<unsigned short>(turn)<0xfa0u) {
            float sine,cosine;math::SineAndCosineFromWord(&sine,&cosine,0xfa0);
            const W z=light.direction[2],y=light.direction[1],x=light.direction[0];
            const W length=R(std::sqrt(R(R(R(z*z)+R(y*y))+R(x*x))));
            light.direction[2]=N(-R(W(sine)*length));
            const W share=R(W(1)/R(std::abs(W(light.direction[1]))+std::abs(W(light.direction[0]))));
            light.direction[0]=N(R(R(R(W(light.direction[0])*share)*length)*cosine));
            light.direction[1]=N(R(R(R(share*light.direction[1])*length)*cosine));
        }
        if(light.direction[2]==0)light.projectionScale=0;
        else light.projectionScale=N(R(W(1)/light.direction[2]));
    });
}
void DrawCarProjectedShadow(CarShadowContext& context,CarShadowRecord& record,
                            CarShadowDrawInput& input) {
    if(input.index>=3)return;
    const float* const position=input.position;
    SetupCarShadowLight(context.light,position);
    unsigned height;std::memcpy(&height,position+2,4);
    auto& settings=context.settings;
    math::WithPrecision([&]<class F> {
        auto R=[](W value){return math::RoundCalculation<F>(value);};
        auto N=[](W value){return math::StoreCalculation32(value);};
        if(settings.flow==6) {
            float point[3]={N(-W(position[1])),position[2],position[0]};
            record.ground.Probe(record.piece,point,false);
            if(record.ground.Found())height=std::bit_cast<unsigned>(N(record.ground.Height(point)));
        }
        const float scale=settings.projectionScale;
        for(unsigned i=0;i<16;++i) {
            const auto& corner=settings.corners[i];
            float local[3]={N(R(W(corner.x)*settings.cornerScaleX)),N(R(W(corner.y)*settings.cornerScaleY)),corner.z};
            float transformed[4];math::eMulVector3(transformed,input.matrix,local);
            const W lift=-R(R(W(transformed[2])-std::bit_cast<float>(height))*scale);
            context.corners[i].x=N(R(R(W(settings.directionX)*lift)+transformed[0]));
            context.corners[i].y=N(R(R(W(settings.directionY)*lift)+transformed[1]));
        }
        volatile int count=16;
        const int index=input.index;
        CarShadowHullInput hullInput{context.corners,record.piece,count,height,index!=record.viewIndex};
        BuildCarShadowHull(context.hull,record,hullInput,settings.slab);
        const CarShadowPoint* points;
        int n;
        if(index==record.viewIndex) {
            n=SmoothCarShadowHull(context.hull,count,settings.stepScale);count=n;points=context.hull.smoothed;
        } else {n=count;points=context.hull.projected;}
        if(n<3)return;
        const auto& opposite=points[n/2];
        float centre[3];
        const W sumX=R(W(points[0].x)+opposite.x),sumY=R(W(opposite.y)+points[0].y);
        const float sumZ=N(R(W(opposite.z)+points[0].z));
        centre[0]=N(R(sumX*W(.5)));centre[1]=N(R(sumY*W(.5)));centre[2]=N(R(W(sumZ)*W(.5)));
        settings.publishedExtrusion=N(R(R(W(settings.fade)*settings.extrusionFactor)+settings.extrusionBase));
        int alpha=math::IntegerConversion::ToInt32(R(R(W(1)-settings.fade)*settings.alphaScale));
        if(alpha<=0)alpha=0;else if(alpha>254)alpha=254;
        const unsigned colour=(unsigned(alpha)<<24)|0x808080u;
        if(settings.enabled==0)return;
        constexpr unsigned edgeUv=0x3e1eb852u;
        auto Begin=[&](unsigned vertices,bool fringe) {
            return context.strips.Begin(record.stripOwner,vertices,input.stripTransform,fringe);
        };
        auto Publish=[&](const CarShadowVertex* vertices,unsigned size,bool fringe) {
            context.strips.Publish(input.view,{vertices,size},fringe);
        };
        auto Point=[&](int i){return reinterpret_cast<const float*>(points+i);};
        for(int i=0,last=(n&~1)-1;i<last;i+=2)if(Begin(4,false)) {
            CarShadowVertex out[4];
            Position(out[0],Point(i),colour,edgeUv);Position(out[1],centre,colour,0);
            Position(out[2],Point(i+1),colour,edgeUv);Position(out[3],Point((i+2)%n),colour,edgeUv);
            Publish(out,4,false);
        }
        if((n&1)&&Begin(3,false)) {
            CarShadowVertex out[3];Position(out[0],Point(n-1),colour,edgeUv);
            Position(out[1],centre,colour,0);Position(out[2],Point(0),colour,edgeUv);Publish(out,3,false);
        }
        const int third=n/3;
        int start=0,remaining=n;
        for(int k=0;k<3;++k) {
            const int length=k+1<3?third:remaining;
            if(Begin(length*2+2,true)) {
                CarShadowVertex out[100];unsigned used=0;
                auto Edge=[&](int index) {
                    const float* p=Point(index);float pushed[3];
                    std::memcpy(pushed+2,p+2,4);
                    pushed[0]=N(R(R(R(W(p[0])-centre[0])*settings.publishedExtrusion)+centre[0]));
                    pushed[1]=N(R(R(R(W(p[1])-centre[1])*settings.publishedExtrusion)+centre[1]));
                    Position(out[used++],p,colour,edgeUv);Position(out[used++],pushed,colour,0x3f800000u);
                };
                for(int i=start;i<start+length;++i)Edge(i);
                int end=start+length;if(end>=count)end=0;Edge(end);
                Publish(out,used,true);
            }
            remaining-=third;start+=third;
        }
    });
}
} // namespace nfs::render
#endif
