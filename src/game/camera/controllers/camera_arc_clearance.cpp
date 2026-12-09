#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/registered_interface.h"
#include "game/world/collision/wcollisionmgr.h"
#include "game/camera/controllers/camera_arc_clearance.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
using DefaultValuePtrFn = void*(unsigned);
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float Larger(float left, float right);
}  // namespace nfs::math
namespace nfs::net {
bool NFS_THISCALL WWorldPos_Update(void* self, void* point, void* normal, void* third, void* piece, int commit);
}  // namespace nfs::net
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::world {
void* NFS_THISCALL Construct_4048c0(void* self);
}  // namespace nfs::world



namespace nfs::camera {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

inline void** VtableOf(void* object) {
    return *reinterpret_cast<void***>(object);
}

// Every indirect call here is `mov eax,[obj]` followed by `mov ecx,obj`, so
// the table is the object's own and the object rides in ecx.
template <class Fn>
inline Fn* Slot(void* object, unsigned offset) {
    return reinterpret_cast<Fn*>(VtableOf(object)[offset / 4u]);
}

// The slots, by what the call site does with the answer. The three that end
// in coprocessor arithmetic at the call site are wide; the rest are not.
using HolderFn = void* NFS_THISCALL(void*);          // +0x54 of the source
using PlaneFn = const void* NFS_THISCALL(void*);     // +0x4C of the source
using RateFn = long double NFS_THISCALL(void*);      // +0x2C of the holder
using ReachFn = long double NFS_THISCALL(void*);     // +0x18 of the holder
using LaunchFn = const float* NFS_THISCALL(void*);   // +0x24 of the holder
using CountFn = unsigned NFS_THISCALL(void*);        // +0x08 of the parts
using ElementFn = const void* NFS_THISCALL(void*, unsigned);   // +0x0C
using WeightFn = long double NFS_THISCALL(void*, unsigned);    // +0x68
using AlongFn = const float* NFS_THISCALL(void*);    // +0xA0 of the mover
using AnchorFn = const float* NFS_THISCALL(void*);   // +0x80 of the mover
using PullFn = long double NFS_THISCALL(void*);      // +0x94 of the mover
using BoundFn = const attrib::CollectionHandle* NFS_THISCALL(void*); // +0x48 of the fetched

// 0x005D59F0, ours (src/game/stl/algorithms/sortedmap.cpp).
using FindValueFn = void* NFS_THISCALL(void* map, unsigned key);


// 0x00407490, the chassis binding in src/game/attrib/legacy/bind.cpp.
using BindFn = void* NFS_THISCALL(void* handle, const void* source,
                                  unsigned tail, void* head);

// 0x00454810 and 0x006269B0, both ours (src/game/attrib).
using ValuePtrFn = const void* NFS_THISCALL(void* handle, unsigned key,
                                            int index);
using DefaultValueFn = const void*(unsigned size);

// 0x0066BAE0, ours (src/game/math/scalar/scalar.cpp). The original's last
// instruction before `ret` is `fmul`, so the answer leaves the call wide and
// the `fchs` at the call site takes it that way.
using ScaleFn = long double(const void* handle, float value);

// 0x00768200, ours (src/game/math/geometry/planeheight.cpp).
using HeightFn = long double NFS_THISCALL(const void* plane,
                                          const float* point);

// 0x00789CC0, ours (src/game/net/legacy/bitwriter.cpp).
using ProbeFn = bool NFS_THISCALL(void* plane, void* point, void* normal,
                                  void* third, void* piece, int commit);

// 0x004011C0, ours (src/game/math/vectors/umathcross.cpp): out = {v0, v1, v2, w},
// and the answer is `out`.
using MakePointFn = const float*(void* out, const void* source, unsigned tail);

// 0x004048C0, ours (src/game/world/legacy/pure11.cpp): a 0x58-byte object.
using ClearHitFn = void* NFS_THISCALL(void* self);

// 0x007854B0: `ret 0xC`. The first stack word is the pair of points, the
// second the record whose byte at +0x51 says whether anything was met.
using TraceFn = void NFS_THISCALL(void* self, const float* segment,
                                  void* record, unsigned mode);

// 0x00402000, ours (src/game/math/scalar/scalar.cpp): the larger of two, and the
// call site rounds the answer into its slot.
using LargerFn = float(float left, float right);


constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);
constexpr auto kHalf = NFS_DATA_LOCATION(cameraCurveHalfRecord);


// FCOM's AH masks retain native unordered/invalid semantics. In particular,
// unordered rates pass the minimum gate and unordered normals remain ground.
unsigned Compare(long double value, const volatile float& boundary) {
    unsigned short status;
    asm volatile("fldt %[value]\n\tfcomps %[boundary]\n\tfnstsw %%ax"
        : "=a"(status) : [value] "m"(value), [boundary] "m"(boundary)
        : "st", "memory");
    return status;
}
bool Below(unsigned status) { return (status & 0x0500u) == 0x0100u; }
bool Above(unsigned status) { return (status & 0x4100u) == 0; }
} // namespace

struct __attribute__((may_alias)) CameraArcClearance::Incoming {
    void* volatile source;
    volatile float span;
    float* volatile peak;
    float* volatile reached;
};
static_assert(sizeof(CameraArcClearance::Incoming) == 16);

struct CameraArcClearance::Operation {
    explicit Operation(Incoming& incoming) : incoming(incoming), heldSource(incoming.source) {
        asm volatile("" : "+r"(heldSource) : : "memory");
    }
    bool ResolveComponents();
    void AccumulateCentre();
    void PrepareGround();
    void BindAttributes();
    void SeedTrajectory();
    bool TraceFirstSegment();
    void WalkGround();
    void Publish();
    void ReleaseAttributes();
    static void Execute(void* payload);
    static void Cleanup(void* payload);

    Incoming& incoming;
    void* heldSource;
    void* holder;
    void* mover;
    void* parts;
    void* fetched;
    int steps;
    float rated;
    float centre[3];
    float point[3];
    float anchor[4];
    alignas(4) unsigned char plane[0x3c];
    float fall[3];
    float arc[3];
    float gathered;
    float best;
    float stride;
    float walked;
    float back;
    int taken;
    attrib::CollectionHandle owned;
    attrib::CollectionHandle tuned;
    unsigned credits = 0;
    float answer = 0.0f;
};

bool CameraArcClearance::Operation::ResolveComponents() {
    holder = Slot<HolderFn>(heldSource, 0x54u)(heldSource);
    if (holder == nullptr) {
        return false;
    }

    mover = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(heldSource, 0x4u), CodeAddress(0x004039c0u));
    if (mover == nullptr) {
        return false;
    }

    const long double rate = Slot<RateFn>(holder, 0x2cu)(holder);
    rated = Narrow(rate);
    if (Below(Compare(rate, Global<const float>(NFS_AT(sharedCameraAndMathFloat10))))) {
        return false;
    }

    steps = ::nfs::math::IntegerConversion::ToInt32(Wide(rated) * incoming.span *
                                         Constant(NFS_AT(sharedFloatOneThird)));
    if (steps < 1) {
        return false;
    }

    parts = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(heldSource, 0x4u), CodeAddress(0x00404040u));
    if (parts == nullptr) {
        return false;
    }

    fetched = nullptr;
    if (static_cast<::nfs::sim::RegisteredInterface*>(heldSource)->FindAndPublishKey(
        ::nfs::CodeAddress(0x004040e0u), &fetched) == 0) {
        return false;
    }

    return true;
}
void CameraArcClearance::Operation::AccumulateCentre() {
    ::nfs::StoreWord(centre, 0x0u, ::nfs::math::vectorConstants.ZeroVectorBits(0));
    ::nfs::StoreWord(centre, 0x4u, ::nfs::math::vectorConstants.ZeroVectorBits(1));
    ::nfs::StoreWord(centre, 0x8u, ::nfs::math::vectorConstants.ZeroVectorBits(2));

    unsigned index = 0u;
    if (Slot<CountFn>(parts, 0x8u)(parts) != 0u) {
        do {
            const void* const spot =
                Slot<ElementFn>(parts, 0xcu)(parts, index);
            ::nfs::StoreWord(point, 0x0u, At<const unsigned>(spot, 0x0u));
            ::nfs::StoreWord(point, 0x4u, At<const unsigned>(spot, 0x4u));
            ::nfs::StoreWord(point, 0x8u, At<const unsigned>(spot, 0x8u));

            const float carried =
                Narrow(-Slot<WeightFn>(parts, 0x68u)(parts, index));
            const float* const along = Slot<AlongFn>(mover, 0xa0u)(mover);
            ++index;

            const long double first = Wide(carried) * along[0] + point[0];
            const long double second = Wide(carried) * along[1] + point[1];
            point[2] = Narrow(Wide(carried) * along[2] + point[2]);

            const float share = Constant(NFS_AT(sharedFloatQuarter));
            centre[0] = Narrow(first * share + centre[0]);
            centre[1] = Narrow(second * share + centre[1]);
            centre[2] = Narrow(Wide(point[2]) * share + centre[2]);
        } while (index < Slot<CountFn>(parts, 0x8u)(parts));
    }

    {
        const float* const held = Slot<AnchorFn>(mover, 0x80u)(mover);
        ::nfs::StoreWord(anchor, 0x0u, At<const unsigned>(held, 0x0u));
        ::nfs::StoreWord(anchor, 0x4u, At<const unsigned>(held, 0x4u));
        ::nfs::StoreWord(anchor, 0x8u, At<const unsigned>(held, 0x8u));
        ::nfs::StoreWord(anchor, 0xcu, At<const unsigned>(held, 0xcu));
    }

}
void CameraArcClearance::Operation::PrepareGround() {
    void* const freshSource = incoming.source;
    ::nfs::CopyWords(plane, Slot<PlaneFn>(freshSource, 0x4cu)(freshSource), 0xfu);
    ::nfs::StoreWord(plane, 0x34u, 0x40800000u);

    long double clearance =
        Wide(centre[1]) - ::nfs::CodeAt<HeightFn>(0x00768200u)(plane, centre);
    if (Below(Compare(clearance, Global<const float>(NFS_LOCATION_ADDRESS(kZero))))) {
        clearance = Constant(NFS_LOCATION_ADDRESS(kZero));
    }
    gathered = Narrow(clearance);
    best = Narrow(clearance);

    stride = Narrow(Wide(incoming.span) / steps);
    walked = Above(Compare(clearance, Global<const float>(NFS_LOCATION_ADDRESS(kZero)))) ? stride : Constant(NFS_LOCATION_ADDRESS(kZero));
    back =
        Above(Compare(clearance, Global<const float>(NFS_LOCATION_ADDRESS(kZero)))) ? -stride : Constant(NFS_LOCATION_ADDRESS(kZero));

}
void CameraArcClearance::Operation::BindAttributes() {
    attrib::CollectionHandle::CopyPhysicsVehicle(
        &owned, Slot<BoundFn>(fetched, 0x48u)(fetched));

    credits = 1;
    const void* value = ::nfs::CodeAt<ValuePtrFn>(0x00454810u)(
        &owned, 0xafa210f0u, 0);
    if (value == nullptr) {
        value = ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(0xcu);
    }

    ::nfs::CodeAt<BindFn>(0x00407490u)(&tuned, value, 0u, nullptr);

    credits = 2;
}
void CameraArcClearance::Operation::SeedTrajectory() {
    const float pull =
        Narrow(-::nfs::CodeAt<ScaleFn>(0x0066bae0u)(&tuned, rated));
    const float lift =
        Narrow(Wide(pull) / Slot<ReachFn>(holder, 0x18u)(holder));
    const float fallen =
        Narrow(Slot<PullFn>(mover, 0x94u)(mover) + lift);

    ::nfs::StoreWord(fall, 0x0u, 0u);
    ::nfs::StoreWord(fall, 0x4u, fallen);
    ::nfs::StoreWord(fall, 0x8u, 0u);

    {
        const float* const launch = Slot<LaunchFn>(holder, 0x24u)(holder);
        ::nfs::StoreWord(point, 0x0u, At<const unsigned>(launch, 0x0u));
        ::nfs::StoreWord(point, 0x4u, At<const unsigned>(launch, 0x4u));
        ::nfs::StoreWord(point, 0x8u, At<const unsigned>(launch, 0x8u));
    }

    arc[0] = Narrow(Wide(point[0]) * Constant(NFS_LOCATION_ADDRESS(kHalf)) + centre[0]);
    arc[1] = Narrow(Wide(point[1]) * Constant(NFS_LOCATION_ADDRESS(kHalf)) + centre[1]);
    arc[2] = Narrow(Wide(point[2]) * Constant(NFS_LOCATION_ADDRESS(kHalf)) + centre[2]);

}
bool CameraArcClearance::Operation::TraceFirstSegment() {
    // One scratch of four words serves both points and then the query the
    // trace rides on -- the original gives them one address and overwrites
    // only the first two words of it, so the last two carry the second point's
    // tail into the call.
    float scratch[4];
    float segment[8];
    {
        const float* const head = ::nfs::CodeAt<MakePointFn>(0x004011c0u)(
            scratch, centre, 0x3f800000u);
        ::nfs::StoreWord(segment, 0x0u, At<const unsigned>(head, 0x0u));
        ::nfs::StoreWord(segment, 0x4u, At<const unsigned>(head, 0x4u));
        ::nfs::StoreWord(segment, 0x8u, At<const unsigned>(head, 0x8u));
        ::nfs::StoreWord(segment, 0xcu, At<const unsigned>(head, 0xcu));

        const float* const tail = ::nfs::CodeAt<MakePointFn>(0x004011c0u)(
            scratch, arc, 0x3f800000u);
        ::nfs::StoreWord(segment, 0x10u, At<const unsigned>(tail, 0x0u));
        ::nfs::StoreWord(segment, 0x14u, At<const unsigned>(tail, 0x4u));
        ::nfs::StoreWord(segment, 0x18u, At<const unsigned>(tail, 0x8u));
        ::nfs::StoreWord(segment, 0x1cu, At<const unsigned>(tail, 0xcu));
    }

    unsigned char met[0x58];
    ::nfs::Named<ClearHitFn>(&::nfs::world::Construct_4048c0)(met);
    ::nfs::StoreWord(scratch, 0x0u, 0u);
    ::nfs::StoreWord(scratch, 0x4u, 3u);
    ::nfs::world::WCollisionMgr::CheckSegment(scratch, segment, met, 2u);

    return At<const unsigned char>(met, 0x51u) == 0u;
}
void CameraArcClearance::Operation::WalkGround() {
    taken = 1;
    if (steps > 1) {
        int step = 1;
        do {
            const long double raised =
                static_cast<long double>(step) * stride - back;
            walked = Narrow(raised);
            const long double halved = raised * Constant(NFS_LOCATION_ADDRESS(kHalf));

            const long double first = Wide(fall[0]) * halved + point[0];
            arc[1] = Narrow(Wide(fall[1]) * halved + point[1]);
            arc[2] = Narrow(Wide(fall[2]) * halved + point[2]);
            arc[0] = Narrow(first * walked + centre[0]);
            arc[1] = Narrow(Wide(arc[1]) * walked + centre[1]);
            arc[2] = Narrow(Wide(arc[2]) * walked + centre[2]);

            const bool stood = ::nfs::Named<ProbeFn>(&::nfs::net::WWorldPos_Update)(
                plane, arc, anchor, reinterpret_cast<void*>(1u), nullptr, 1);
            if (stood && (At<const unsigned char>(plane, 0x30u) & 1u) != 0u &&
                !Below(Compare(Wide(anchor[1]), Global<const float>(NFS_LOCATION_ADDRESS(kHalf))))) {
                const float rise = Narrow(
                    Wide(arc[1]) -
                    ::nfs::CodeAt<HeightFn>(0x00768200u)(plane, arc));
                if (!Above(Compare(Wide(rise), Global<const float>(NFS_LOCATION_ADDRESS(kZero))))) {
                    break;
                }
                gathered = Narrow(Wide(rise) + gathered);
                best = Narrow(::nfs::Named<LargerFn>(&::nfs::math::Larger)(best, rise));
            }
            ++step;
            taken = step;
        } while (step < steps);
    }

}
void CameraArcClearance::Operation::Publish() {
    // Native reloads the second output cell after publishing the first result.
    float* const peak = incoming.peak;
    if (peak != nullptr) ::nfs::StoreWord(peak, 0, __builtin_bit_cast(unsigned, best));
    float* const reached = incoming.reached;
    if (reached != nullptr) ::nfs::StoreWord(reached, 0, __builtin_bit_cast(unsigned, walked));
    answer = Narrow(Wide(gathered) / taken);
}
void CameraArcClearance::Operation::ReleaseAttributes() {
    // Native 8CC1B0: credit0 owns the first handle, credit1 owns both. Drop
    // the credit before releasing, so an exception never repeats a release.
    if (credits == 2) {
        credits = 1;
        attrib::HandleRelease(&tuned);
    }
    if (credits == 1) {
        credits = 0;
        attrib::HandleRelease(&owned);
    }
}
void CameraArcClearance::Operation::Execute(void* payload) {
    auto& query = *static_cast<Operation*>(payload);
    if (!query.ResolveComponents()) return;
    query.AccumulateCentre();
    query.PrepareGround();
    query.BindAttributes();
    query.SeedTrajectory();
    if (!query.TraceFirstSegment()) return;
    query.WalkGround();
    query.Publish();
}
void CameraArcClearance::Operation::Cleanup(void* payload) {
    static_cast<Operation*>(payload)->ReleaseAttributes();
}
float CameraArcClearance::Measure(Incoming& incoming) {
    Operation query(incoming);
    platform::RunWithRuntimeCleanup(&Operation::Execute, &Operation::Cleanup, &query);
    return query.answer;
}
namespace {
__attribute__((noinline, noipa)) float MeasureIncoming(CameraArcClearance::Incoming* incoming) {
    return CameraArcClearance::Measure(*incoming);
}
}
__attribute__((naked, noipa)) float MeasureCameraArcClearance(void*, float, float*, float*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %c[body]\n\taddl $4,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [body] "i"(&MeasureIncoming) : "memory");
    __builtin_unreachable();
}
} // namespace nfs::camera
NFS_BIND_CODE(0x00471cd0, nfs::camera::MeasureCameraArcClearance);
NFS_DIAGNOSTIC_CODE(0x00471cd0, nfs::camera::MeasureCameraArcClearance);
