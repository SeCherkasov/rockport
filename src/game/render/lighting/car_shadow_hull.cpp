#if defined(__i386__)
#include "game/render/lighting/car_shadow_hull.h"
#include "game/math/geometry/convex_hull_sweep.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/copy.h"
#include "core/original_data/dead/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include <bit>
#include <cstddef>
#include <cstdint>

// Existing immediate services; their implementations and bindings stay put.
namespace nfs::net {
bool NFS_THISCALL ProbeEither_789c90(void*, void*, void*, void*);
}
namespace nfs::math {
int PointWithinReferenceSlab(const float*);
float* MultiplyAdd3IntoFirst(float*, const float*, const float*, float);
}

namespace nfs::render {
namespace {
struct __attribute__((may_alias)) PayloadWord { volatile unsigned bits; };
unsigned ReadWord(const void* p) {
    return static_cast<const PayloadWord*>(p)->bits;
}
void WriteWord(void* p, unsigned bits) {
    static_cast<PayloadWord*>(p)->bits = bits;
}
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
long double Wide(float value) { return value; }
long double ReadCoordinateWide(const volatile float& source) {
    // 74349A/7434A1, 74350B and 743567 really FLDS even for a copy.
    // Keep their signalling-NaN quieting rather than an integer word move.
    long double value;
    asm volatile("flds %1" : "=t"(value) : "m"(source));
    return value;
}
float StepScale() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(rdata_008B2F2C));
}

struct __attribute__((may_alias)) HullPoint {
    volatile float x, y, z;
    unsigned unk_0c;
};
static_assert(sizeof(HullPoint) == 16);

struct ProjectedHullWorkspace {
    HullPoint preceding;
    HullPoint points[16];
};
static_assert(offsetof(ProjectedHullWorkspace, points) == 0x10);
static_assert(sizeof(ProjectedHullWorkspace) == 0x110);

ProjectedHullWorkspace& ProjectedHull() {
    static constinit ProjectedHullWorkspace workspace{};
    return workspace;
}
struct __attribute__((may_alias)) SmoothCorner {
    HullPoint before, through, after;
};
static_assert(offsetof(SmoothCorner, through) == 0x10);
static_assert(offsetof(SmoothCorner, after) == 0x20);
static_assert(sizeof(SmoothCorner) == 0x30);

// 743680/74378C write a 0x30-byte record for each of the 16 hull points;
// 743A7B reads the result at the first point of that storage.
using SmoothedHull = SmoothCorner[16];
static_assert(sizeof(SmoothedHull) == 0x300);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
NFS_COPY_BSS(0x009B0C90)
constinit SmoothedHull NFS_COPY_NAME(smoothedCarShadowHull){};
NFS_COPY_ALIAS(bss_009B0C90, smoothedCarShadowHull, 0x00);
#endif

SmoothedHull& SmoothedCorners() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<SmoothedHull*>(0x009b0c90u);
#else
    return smoothedCarShadowHull;
#endif
}

struct __attribute__((may_alias)) GroundProbeRecord {
    unsigned char unk_00[0x48];
    unsigned char position[0x30];
    volatile unsigned char flags;
    unsigned char unk_79[3];
    volatile unsigned clearanceBits;
};
static_assert(offsetof(GroundProbeRecord, flags) == 0x78);
static_assert(offsetof(GroundProbeRecord, clearanceBits) == 0x7c);

HullPoint* volatile* HullPointers() {
    return reinterpret_cast<HullPoint* volatile*>(NFS_AT(bss_009AE380));
}
HullPoint* ProjectedPoints() {
    return ProjectedHull().points;
}
using GroundHeight = long double NFS_THISCALL(void*, const void*);

bool RetainPoint(HullPoint* point) {
    // 743525/7435BE consume AL, not any unspecified high result bits.
    return static_cast<unsigned char>(::nfs::math::PointWithinReferenceSlab(
        reinterpret_cast<const float*>(point))) != 0;
}

struct RoundedStep { float x, y, z, unk_0c; };
static_assert(sizeof(RoundedStep) == 16);

void PrepareStep(RoundedStep& step, const HullPoint& next,
                 const HullPoint& here) {
    const long double dx = Wide(next.x) - here.x;
    const long double dy = Wide(next.y) - here.y;
    step.z = Narrow(Wide(next.z) - here.z);
    step.x = Narrow(dx);
    step.y = Narrow(dy);
    // These are separate native FST32 boundaries before and after scaling.
    step.x = Narrow(Wide(step.x) * StepScale());
    step.y = Narrow(Wide(step.y) * StepScale());
    step.z = Narrow(Wide(step.z) * StepScale());
}

void PublishCorner(SmoothCorner& out, const HullPoint& here,
                   const RoundedStep& step, const RoundedStep& previous) {
    const long double bx = Wide(here.x) - previous.x;
    const long double by = Wide(here.y) - previous.y;
    out.before.z = Narrow(Wide(here.z) - previous.z);
    out.before.x = Narrow(bx);
    out.before.y = Narrow(by);

    const long double ax = Wide(step.x) + here.x;
    const long double ay = Wide(step.y) + here.y;
    out.after.z = Narrow(Wide(step.z) + here.z);
    out.after.x = Narrow(ax);
    out.after.y = Narrow(ay);

    const long double dx = Wide(step.x) - previous.x;
    const long double dy = Wide(step.y) - previous.y;
    float change[3];
    change[2] = Narrow(Wide(step.z) - previous.z);
    change[0] = Narrow(dx);
    change[1] = Narrow(dy);
    ::nfs::math::MultiplyAdd3IntoFirst(
        reinterpret_cast<float*>(&out.through),
        reinterpret_cast<const float*>(&here), change,
        std::bit_cast<float>(0x3eaa7efau));
}
} // namespace

// Original S+4/S+8/S+C are scratch as well as incoming parameters. A ground
// callback can observe the actual cells through aliases established by callers.
struct __attribute__((may_alias)) ShadowHullArguments {
    unsigned pointsOrFlagBits;
    unsigned pieceOrLiftBits;
    unsigned countOrDroppedBits;
    unsigned heightBits;
    unsigned toleranceBits; // Passed by callers, not read by this operation.
    int wholeRun;
};
static_assert(sizeof(ShadowHullArguments) == 24);
static_assert(offsetof(ShadowHullArguments, countOrDroppedBits) == 8);
struct ShadowHullFrame {
    explicit ShadowHullFrame(volatile ShadowHullArguments& args)
        : incoming(args), count(reinterpret_cast<volatile int*>(
              args.countOrDroppedBits)), table(HullPointers()) {}
    volatile ShadowHullArguments& incoming;
    volatile int* const count;
    HullPoint* volatile* const table;
    void* piece;
};

void CarShadowHull::BuildTopology(ShadowHullFrame& frame) {
    auto* const count = frame.count;
    if (*count > 0) {
        unsigned cursor = frame.incoming.pointsOrFlagBits;
        int index = 0;
        do {
            frame.table[index] = reinterpret_cast<HullPoint*>(cursor);
            ++index;
            cursor += 16u;
        } while (index < *count);
    }
    const int total = *count;
    const int lower = math::SweepConvexHull2D(
        const_cast<HullPoint**>(frame.table), total,
        ::nfs::CodeAddress<math::HullPointComparison*>(0x00738560));
    frame.table[total] = frame.table[0];
    const int upper = math::SweepConvexHull2D(
        const_cast<HullPoint**>(frame.table + lower),
        static_cast<int>(static_cast<unsigned>(total) - lower + 1u),
        ::nfs::CodeAddress<math::HullPointComparison*>(0x007385c0));
    // 743469 captures piece before the count publication at 743476.
    frame.piece = reinterpret_cast<void*>(frame.incoming.pieceOrLiftBits);
    *count = static_cast<int>(static_cast<unsigned>(upper) + lower);
}

void CarShadowHull::BuildIncoming(volatile ShadowHullArguments& incoming) {
    ShadowHullFrame frame(incoming);
    BuildTopology(frame);
    if (frame.piece == nullptr) return;
    const int wholeRun = incoming.wholeRun;
    reinterpret_cast<GroundProbeRecord*>(car_)->clearanceBits = 0x3fa00000u;
    if (wholeRun != 0) ProjectSharedHeight(frame);
    else ProjectPointHeights(frame);
}

void CarShadowHull::ProjectSharedHeight(ShadowHullFrame& frame) {
    auto& record = *reinterpret_cast<GroundProbeRecord*>(car_);
    HullPoint* const first = frame.table[0];
    const long double y = ReadCoordinateWide(first->y);
    const long double x = ReadCoordinateWide(first->x);
    const unsigned height = frame.incoming.heightBits;
    HullPoint* cursor = ProjectedPoints();
    cursor->x = Narrow(x);
    WriteWord(const_cast<float*>(&cursor->z), height);
    cursor->y = Narrow(y);
    unsigned direction[3];
    direction[0] = std::bit_cast<unsigned>(Narrow(-y));
    frame.incoming.pieceOrLiftBits = 0;
    direction[2] = std::bit_cast<unsigned>(Narrow(x));
    direction[1] = height;
    ::nfs::net::ProbeEither_789c90(record.position, frame.piece, direction,
                                reinterpret_cast<void*>(1));
    if ((record.flags & 1u) != 0) {
        frame.incoming.pieceOrLiftBits = std::bit_cast<unsigned>(Narrow(
            ::nfs::CodeAt<GroundHeight>(0x00768200u)(record.position, direction)));
    }
    int dropped = 0;
    int index = 0;
    if (*frame.count > 0) {
        do {
            HullPoint* const p = frame.table[index];
            const long double y = ReadCoordinateWide(p->y);
            const unsigned x = ReadWord(const_cast<const float*>(&p->x));
            const unsigned lift = frame.incoming.pieceOrLiftBits;
            cursor->y = Narrow(y);
            WriteWord(const_cast<float*>(&cursor->x), x);
            WriteWord(const_cast<float*>(&cursor->z), lift);
            if (RetainPoint(cursor)) ++cursor;
            else ++dropped;
            ++index;
        } while (index < *frame.count);
    }
    *frame.count = static_cast<int>(static_cast<unsigned>(*frame.count) - dropped);
}

void CarShadowHull::ProjectPointHeights(ShadowHullFrame& frame) {
    auto& record = *reinterpret_cast<GroundProbeRecord*>(car_);
    auto& args = frame.incoming;
    auto* const flag = reinterpret_cast<volatile unsigned char*>(
        &args.pointsOrFlagBits);
    *flag = 1;
    args.countOrDroppedBits = 0;
    HullPoint* cursor = ProjectedPoints();
    int index = 0;
    if (*frame.count > 0) {
        do {
            HullPoint* const p = frame.table[index];
            const long double y = ReadCoordinateWide(p->y);
            const unsigned x = ReadWord(const_cast<const float*>(&p->x));
            const unsigned height = args.heightBits;
            cursor->y = Narrow(y);
            WriteWord(const_cast<float*>(&cursor->z), height);
            unsigned direction[3];
            direction[0] = std::bit_cast<unsigned>(Narrow(-y));
            const unsigned probeFlag = args.pointsOrFlagBits;
            direction[1] = height;
            WriteWord(const_cast<float*>(&cursor->x), x);
            direction[2] = x;
            // The piece and height are fresh actual cells for each point.
            void* const piece = reinterpret_cast<void*>(args.pieceOrLiftBits);
            ::nfs::net::ProbeEither_789c90(record.position, piece, direction,
                reinterpret_cast<void*>(probeFlag));
            if ((record.flags & 1u) != 0) {
                cursor->z = Narrow(::nfs::CodeAt<GroundHeight>(0x00768200u)(
                    record.position, direction));
            }
            if (RetainPoint(cursor)) {
                *flag = 1;
                ++cursor;
            } else {
                const unsigned dropped = args.countOrDroppedBits + 1u;
                *flag = 0;
                args.countOrDroppedBits = dropped;
            }
            ++index;
        } while (index < *frame.count);
    }
    const unsigned dropped = args.countOrDroppedBits;
    *frame.count = static_cast<int>(static_cast<unsigned>(*frame.count) - dropped);
}

const float* CarShadowHull::ProjectedCoordinates() {
    return reinterpret_cast<const float*>(ProjectedPoints());
}

const float* CarShadowHull::SmoothedCoordinates() {
    return reinterpret_cast<const float*>(SmoothedCorners());
}

int CarShadowHull::SmoothIncoming(const volatile int& actualCount) {
    HullPoint* const points = ProjectedPoints();
    const int initialCount = actualCount;
    const auto wrapAddress = reinterpret_cast<std::uintptr_t>(&ProjectedHull().preceding) +
        static_cast<unsigned>(initialCount) * 16u;
    const auto& wrap = *reinterpret_cast<const HullPoint*>(wrapAddress);
    const long double dx = Wide(points[0].x) - wrap.x;
    const long double dy = Wide(points[0].y) - wrap.y;
    const float dz = Narrow(Wide(points[0].z) - wrap.z);
    RoundedStep pool[2];
    pool[1].x = Narrow(dx * StepScale());
    pool[1].y = Narrow(dy * StepScale());
    pool[1].z = Narrow(Wide(dz) * StepScale());
    if (initialCount <= 0) return 0;
    const int result = static_cast<int>(static_cast<unsigned>(initialCount) * 3u);
    auto* output = SmoothedCorners();
    HullPoint* here = points;
    int index = 0;
    do {
        auto& step = pool[index & 1];
        const auto& previous = pool[(index & 1) ^ 1];
        int following = index + 1;
        if (following == actualCount) following = 0;
        PrepareStep(step, points[following], *here);
        PublishCorner(*output, *here, step, previous);
        ++index;
        ++here;
        ++output;
    } while (index < actualCount);
    return result;
}

namespace {
__attribute__((noipa)) void BuildIncoming(void* car,
                                         volatile ShadowHullArguments* args) {
    asm volatile("" : "+r"(car) : : "memory");
    CarShadowHull(car).BuildIncoming(*args);
}
__attribute__((noipa)) int SmoothIncoming(const volatile int* count) {
    return CarShadowHull::SmoothIncoming(*count);
}
} // namespace

__attribute__((naked, noipa)) void NFS_THISCALL BuildCarShadowHull(
    void*, void*, void*, int*, unsigned, unsigned, int) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[build]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $24"
        : : [build] "i"(&BuildIncoming) : "memory");
}
__attribute__((naked, noipa)) int SmoothCarShadowHull(int) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax;"
        "call %P[smooth]; addl $4,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret"
        : : [smooth] "i"(&SmoothIncoming) : "memory");
}

// Fixed startup table callback. Keep the original packed cell and value.
void InitializeShadowHullPrecedingPointX() {
    ProjectedHull().preceding.x = std::bit_cast<float>(0x42a3d1ecu);
}

} // namespace nfs::render
NFS_BIND_CODE(0x00743400, nfs::render::BuildCarShadowHull);
NFS_DIAGNOSTIC_CODE(0x00743400, nfs::render::BuildCarShadowHull);
NFS_BIND_CODE(0x00743600, nfs::render::SmoothCarShadowHull);
NFS_DIAGNOSTIC_CODE(0x00743600, nfs::render::SmoothCarShadowHull);

NFS_BIND_CODE(0x0088b420, nfs::render::InitializeShadowHullPrecedingPointX);
NFS_DIAGNOSTIC_CODE(0x0088b420, nfs::render::InitializeShadowHullPrecedingPointX);
#else
#include "game/render/lighting/car_shadow_numeric.h"
#include "game/math/geometry/convex_hull_sweep.h"
#include "game/math/precision_arithmetic.h"
#include <cstring>
namespace nfs::math { float* MultiplyAdd3IntoFirst(float*,const float*,const float*,float); }
namespace nfs::render {
namespace {
using W = math::Calculation;
unsigned Word(const void* p) { unsigned result; std::memcpy(&result,p,4); return result; }
void Copy(void* p,unsigned value) { std::memcpy(p,&value,4); }
float Load(float value) { volatile W wide=value; return math::StoreCalculation32(wide); }
int Compare(const void* a,const void* b) {
    auto* left=*static_cast<CarShadowPoint*const*>(a);
    auto* right=*static_cast<CarShadowPoint*const*>(b);
    return math::WithPrecision([&]<class F> {
        const auto x=math::RoundCalculation<F>(W(left->x)-right->x);
        if(x>0)return 1;
        if(x<0)return -1;
        const auto y=math::RoundCalculation<F>(W(right->y)-left->y);
        return y>0?1:y<0?-1:0;
    });
}
int Reverse(const void* a,const void* b) { return Compare(b,a); }
static bool Retain(const CarShadowPoint& p,const CarShadowSlab& slab) {
    return math::WithPrecision([&]<class F> {
        auto R=[](W v){return math::RoundCalculation<F>(v);};
        const W dx=R(W(p.x)-slab.origin[0]);
        const W dy=R(W(p.y)-slab.origin[1]);
        const W dz=R(W(p.z)-slab.origin[2]);
        W distance=R(R(R(dx*slab.normal[0])+R(dz*slab.normal[2]))+R(dy*slab.normal[1]));
        if(distance<0)distance=-distance;
        return distance<slab.halfThickness;
    });
}
}
void WorldCarShadowGround::Probe(const CarShadowPiece* piece,const float* point,bool keep) {
    if(piece)world::RefreshWorldSpan(position,piece->triangleGroups,point,keep);
    else world::FindWorldFaceAtPoint(position,scene.instances,point,keep);
}
bool WorldCarShadowGround::Found() { return (position.field_30_bits&1u)!=0; }
math::Calculation WorldCarShadowGround::Height(const float* p) { return world::WorldPositionHeight(position,p); }
void BuildCarShadowHull(CarShadowHullState& hull,CarShadowRecord& record,
                       CarShadowHullInput& input,const CarShadowSlab& slab) {
    for(int i=0;i<input.count;++i)hull.pointers[i]=input.points+i;
    const int total=input.count;
    const int lower=math::SweepConvexHull2D(hull.pointers,total,Compare);
    hull.pointers[total]=hull.pointers[0];
    const int upper=math::SweepConvexHull2D(hull.pointers+lower,total-lower+1,Reverse);
    const CarShadowPiece* const piece=input.piece;
    input.count=upper+lower;
    if(!piece)return;
    const bool wholeRun=input.wholeRun!=0;
    record.clearanceBits=0x3fa00000u;
    unsigned lift=0;
    if(wholeRun) {
        const float y=Load(hull.pointers[0]->y),x=Load(hull.pointers[0]->x);
        hull.projected[0].x=x;Copy(&hull.projected[0].z,input.heightBits);hull.projected[0].y=y;
        float direction[3]={-y,std::bit_cast<float>(input.heightBits),x};
        record.ground.Probe(piece,direction,true);
        if(record.ground.Found())lift=std::bit_cast<unsigned>(math::StoreCalculation32(record.ground.Height(direction)));
    }
    int dropped=0,cursor=0;
    for(int i=0;i<input.count;++i) {
        auto& target=hull.projected[cursor];
        const auto& p=*hull.pointers[i];
        target.y=Load(p.y);Copy(&target.x,Word(&p.x));
        if(wholeRun)Copy(&target.z,lift);
        else {
            Copy(&target.z,input.heightBits);
            float direction[3]={-target.y,std::bit_cast<float>(input.heightBits),std::bit_cast<float>(Word(&p.x))};
            record.ground.Probe(input.piece,direction,true);
            if(record.ground.Found())target.z=math::StoreCalculation32(record.ground.Height(direction));
        }
        if(Retain(target,slab))++cursor;else ++dropped;
    }
    input.count-=dropped;
}
int SmoothCarShadowHull(CarShadowHullState& hull,const volatile int& count,
                        const volatile float& scale) {
    return math::WithPrecision([&]<class F> {
        auto R=[](W v){return math::RoundCalculation<F>(v);};
        auto N=[](W v){return math::StoreCalculation32(v);};
        const int initial=count;
        const auto& wrap=initial? hull.projected[initial-1]:hull.preceding;
        const auto& first=hull.projected[0];
        const W dx=R(W(first.x)-wrap.x),dy=R(W(first.y)-wrap.y);
        const float dz=N(R(W(first.z)-wrap.z));
        float pool[2][3];
        pool[1][0]=N(R(dx*scale));pool[1][1]=N(R(dy*scale));pool[1][2]=N(R(W(dz)*scale));
        if(initial<=0)return 0;
        const int result=initial*3;
        for(int i=0;i<count;++i) {
            const int following=i+1==count?0:i+1;
            const auto& here=hull.projected[i];const auto& next=hull.projected[following];
            auto* step=pool[i&1];const auto* previous=pool[(i&1)^1];
            step[2]=N(R(W(next.z)-here.z));step[0]=N(R(W(next.x)-here.x));step[1]=N(R(W(next.y)-here.y));
            for(unsigned a=0;a<3;++a)step[a]=N(R(W(step[a])*scale));
            auto* before=reinterpret_cast<float*>(&hull.smoothed[i*3]);
            auto* through=reinterpret_cast<float*>(&hull.smoothed[i*3+1]);
            auto* after=reinterpret_cast<float*>(&hull.smoothed[i*3+2]);
            const auto* source=reinterpret_cast<const float*>(&here);
            for(unsigned a=0;a<3;++a)before[a]=N(R(W(source[a])-previous[a]));
            for(unsigned a=0;a<3;++a)after[a]=N(R(W(step[a])+source[a]));
            float change[3];for(unsigned a=0;a<3;++a)change[a]=N(R(W(step[a])-previous[a]));
            math::MultiplyAdd3IntoFirst(through,source,change,std::bit_cast<float>(0x3eaa7efau));
        }
        return result;
    });
}
} // namespace nfs::render
#endif
