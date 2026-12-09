#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/physics/collision_geometry.h"
#include "game/math/transforms/identity_transform.h"
#include "game/car/physics/body_registry.h"
#include "game/car/physics/simple_body_contact_table.h"
#include "game/car/physics/simplerigidbody.h"
#include "game/car/physics/simple_body_interfaces.h"
#include "game/car/physics/rigidbody.h"
#include "game/math/legacy/rawmath.h"
#include "game/runtime/integer_shifts.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/math/transforms/transform.h"


namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Scalar = float __attribute__((may_alias));
using Index = unsigned NFS_THISCALL(void*);
using Radius = long double NFS_THISCALL(void*);
using Vector = const float* NFS_THISCALL(void*);
using Extent = const float* NFS_THISCALL(void*, float*);
using Active = unsigned char NFS_THISCALL(void*);

struct __attribute__((may_alias)) MotionCallbacks {
    void* unknown_00[3];
    Index* index;
    void* unknown_10;
    Radius* radius;
    void* unknown_18[2];
    Vector* centre;
    Vector* velocity;
    void* unknown_28[7];
    Vector* quaternion;
    Extent* extent;
};
struct __attribute__((may_alias)) StatusCallbacks {
    void* unknown_00[7];
    Active* active;
    void* unknown_20[33];
    Vector* basis;
};
static_assert(offsetof(MotionCallbacks, index) == 0x0c);
static_assert(offsetof(MotionCallbacks, radius) == 0x14);
static_assert(offsetof(MotionCallbacks, centre) == 0x20);
static_assert(offsetof(MotionCallbacks, velocity) == 0x24);
static_assert(offsetof(MotionCallbacks, quaternion) == 0x44);
static_assert(offsetof(MotionCallbacks, extent) == 0x48);
static_assert(offsetof(StatusCallbacks, active) == 0x1c);
static_assert(offsetof(StatusCallbacks, basis) == 0xa4);

struct ContactGeometry { alignas(4) unsigned char bytes[0xb0]; };
static_assert(sizeof(ContactGeometry) == 0xb0);
struct SweepVector { float x, y, z; };

void* Interface(void* body, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(body) + offset);
}
const MotionCallbacks* MotionTable(void* motion) {
    return *reinterpret_cast<const MotionCallbacks* const volatile*>(motion);
}
const StatusCallbacks* StatusTable(void* status) {
    return *reinterpret_cast<const StatusCallbacks* const volatile*>(status);
}
RigidBody* BodyFromLink(void* link) {
    const unsigned address = reinterpret_cast<unsigned>(link);
    return reinterpret_cast<RigidBody*>(address ? address - 0x70u : 0u);
}

// 69a60f..69a634: four stores of the same wide radius, not F32 reloads.
void CaptureRadius(long double value, const volatile float& minimum,
                   float* extents, float& radius) {
    unsigned status;
    asm volatile(
        "flds %[minimum]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tjne 1f\n\tfstp %%st(0)\n\tflds %[minimum]\n"
        "1:\n\tfsts %[x]\n\tfsts %[y]\n\tfsts %[radius]\n\tfstps %[z]"
        : "=&a"(status), [x] "=m"(extents[0]), [y] "=m"(extents[1]),
          [radius] "=m"(radius), [z] "=m"(extents[2])
        : "t"(value), [minimum] "m"(minimum)
        : "st", "st(1)", "memory", "cc");
}

// The body table is observed within the FP sequence. Own geometry captures it
// after the Z publication; the candidate captures it before the last multiply.
template<bool Candidate>
const MotionCallbacks* SweepMotion(const float* velocity, const unsigned& step,
                                  void* motion, SweepVector& result) {
    unsigned y, z;
    const MotionCallbacks* table;
    const volatile Scalar& actualStep =
        *reinterpret_cast<const volatile Scalar*>(&step);
    if constexpr (Candidate) {
        asm volatile(
            "flds (%[velocity])\n\tmovl 4(%[velocity]),%%eax\n\t"
            "fmuls %[step]\n\tmovl 8(%[velocity]),%%edx\n\t"
            "movl %%eax,%[rawY]\n\tflds %[rawY]\n\tfmuls %[step]\n\t"
            "movl %%edx,%[rawZ]\n\tflds %[rawZ]\n\t"
            "movl (%[motion]),%%eax\n\tmovl %%eax,%[table]\n\t"
            "fmuls %[step]\n\tfstps %[z]\n\tfxch %%st(1)\n\t"
            "fstps %[x]\n\tfstps %[y]"
            : [rawY] "=m"(y), [rawZ] "=m"(z), [table] "=m"(table),
              [x] "=m"(result.x), [y] "=m"(result.y), [z] "=m"(result.z)
            : [velocity] "r"(velocity), [motion] "r"(motion), [step] "m"(actualStep)
            : "eax", "edx", "st", "st(1)", "st(2)", "memory");
    } else {
        asm volatile(
            "flds (%[velocity])\n\tmovl 4(%[velocity]),%%eax\n\t"
            "fmuls %[step]\n\tmovl 8(%[velocity]),%%edx\n\t"
            "movl %%eax,%[rawY]\n\tflds %[rawY]\n\tfmuls %[step]\n\t"
            "movl %%edx,%[rawZ]\n\tflds %[rawZ]\n\t"
            "fmuls %[step]\n\tfstps %[z]\n\tfxch %%st(1)\n\t"
            "movl (%[motion]),%%eax\n\tmovl %%eax,%[table]\n\t"
            "fstps %[x]\n\tfstps %[y]"
            : [rawY] "=m"(y), [rawZ] "=m"(z), [table] "=m"(table),
              [x] "=m"(result.x), [y] "=m"(result.y), [z] "=m"(result.z)
            : [velocity] "r"(velocity), [motion] "r"(motion), [step] "m"(actualStep)
            : "eax", "edx", "st", "st(1)", "st(2)", "memory");
    }
    return table;
}

void RelativeSpeedSquared(const float* ours, const float* theirs, float& result) {
    asm volatile(
        "flds (%[ours])\n\tfsubs (%[theirs])\n\t"
        "flds 4(%[ours])\n\tfsubs 4(%[theirs])\n\t"
        "flds 8(%[ours])\n\tfsubs 8(%[theirs])\n\t"
        "fld %%st(0)\n\tfmul %%st(1),%%st\n\t"
        "fld %%st(2)\n\tfmul %%st(3),%%st\n\tfaddp\n\t"
        "fld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp\n\t"
        "fstps %[result]\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)"
        : [result] "=m"(result)
        : [ours] "r"(ours), [theirs] "r"(theirs)
        : "st", "st(1)", "st(2)", "st(3)", "st(4)", "memory");
}

const MotionCallbacks* DistanceSquared(const float* ours, const float* theirs,
                                      void* otherMotion, float& result) {
    const MotionCallbacks* table;
    asm volatile(
        "flds 8(%[ours])\n\tfsubs 8(%[theirs])\n\t"
        "movl (%[motion]),%%eax\n\tmovl %%eax,%[table]\n\t"
        "flds 4(%[ours])\n\tfsubs 4(%[theirs])\n\t"
        "flds (%[ours])\n\tfsubs (%[theirs])\n\t"
        "fld %%st(0)\n\tfmul %%st(1),%%st\n\t"
        "fld %%st(2)\n\tfmul %%st(3),%%st\n\tfaddp\n\t"
        "fld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp\n\t"
        "fstps %[result]\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)"
        : [table] "=m"(table), [result] "=m"(result)
        : [ours] "r"(ours), [theirs] "r"(theirs), [motion] "r"(otherMotion)
        : "eax", "st", "st(1)", "st(2)", "st(3)", "st(4)", "memory");
    return table;
}

void ClosingDistance(long double speed, const unsigned& step, float& result) {
    asm volatile("fmuls %[step]\n\tfstps %[result]"
        : [result] "=m"(result)
        : "t"(speed), [step] "m"(*reinterpret_cast<const volatile Scalar*>(&step))
        : "st", "memory");
}

bool WithinReach(long double otherRadius, const float& radius,
                 const float& closing, const float& distanceSquared) {
    unsigned status;
    asm volatile(
        "fadds %[radius]\n\tfadds %[closing]\n\tfld %%st(0)\n\t"
        "fmul %%st(1),%%st\n\tflds %[distance]\n\tfcompp\n\t"
        "fnstsw %%ax\n\tfstp %%st(0)\n\ttestb $5,%%ah\n\tsetnp %%al"
        : "=a"(status)
        : "t"(otherRadius), [radius] "m"(radius), [closing] "m"(closing),
          [distance] "m"(distanceSquared)
        : "st", "st(1)", "st(2)", "memory", "cc");
    return static_cast<unsigned char>(status) != 0u;
}

class SimpleContactPass {
public:
    SimpleContactPass(SimpleRigidBody& body, const unsigned& step)
        : body_(body), step_(step), motion_(Interface(&body, 0x48)) {}
    void Run();
private:
    void PrepareGeometry();
    bool CandidateReaches(void* otherMotion, bool swept);
    bool GeometriesMeet(void* otherMotion, void* otherStatus,
                        const MotionCallbacks* heldTable);
    void Mark(unsigned index);
    SimpleRigidBody& body_;
    const unsigned& step_;
    void* const motion_;
    const volatile SimpleBodyState* record_;
    volatile Word* row_;
    ContactGeometry own_;
    float extents_[3];
    float radius_;
};

void SimpleContactPass::PrepareGeometry() {
    const unsigned index = MotionTable(motion_)->index(motion_);
    void* const holder = body_.arenaHolder;
    record_ = *static_cast<SimpleBodyState* const volatile*>(holder);
    row_ = reinterpret_cast<volatile Word*>(SimpleBodyContactTable::Row(index)->words);
    DynamicsCollisionGeometry::ResetEntry(&own_);
    const long double radius = MotionTable(motion_)->radius(motion_);
    CaptureRadius(radius, *reinterpret_cast<const volatile float*>(
        NFS_AT(sharedFloatQuarter)), extents_, radius_);
    const unsigned short flags = record_->flags;
    if ((flags & 0x8000u) != 0u) {
        SweepVector sweep;
        const float* const velocity = MotionTable(motion_)->velocity(motion_);
        const MotionCallbacks* const held =
            SweepMotion<false>(velocity, step_, motion_, sweep);
        const float* const centre = held->centre(motion_);
        ::nfs::car::DynamicsCollisionGeometry::ConfigureEntry(&own_,
            ::nfs::math::IdentityTransform(),
            centre, extents_, 2, &sweep.x);
    } else if ((flags & 0x40u) != 0u) {
        float matrix[16];
        const float* const quaternion = MotionTable(motion_)->quaternion(motion_);
        ::nfs::math::QuaternionToAffine(quaternion, matrix);
        SweepVector sweep;
        const float* const velocity = MotionTable(motion_)->velocity(motion_);
        const MotionCallbacks* const held =
            SweepMotion<false>(velocity, step_, motion_, sweep);
        const float* const centre = held->centre(motion_);
        ::nfs::car::DynamicsCollisionGeometry::ConfigureEntry(&own_, matrix, centre,
                                                extents_, 1, &sweep.x);
    }
}

bool SimpleContactPass::CandidateReaches(void* otherMotion, bool swept) {
    float closing;
    if (swept) {
        const float* theirs = MotionTable(otherMotion)->velocity(otherMotion);
        asm volatile("" : "+r"(theirs) : : "memory");
        const float* const ours = MotionTable(motion_)->velocity(motion_);
        float speedSquared;
        RelativeSpeedSquared(ours, theirs, speedSquared);
        ClosingDistance(math::SquareRootRaw(speedSquared), step_, closing);
    } else {
        *reinterpret_cast<Word*>(&closing) = 0u;
    }
    const float* theirs = MotionTable(otherMotion)->centre(otherMotion);
    asm volatile("" : "+r"(theirs) : : "memory");
    const float* const ours = MotionTable(motion_)->centre(motion_);
    float distanceSquared;
    const MotionCallbacks* const held =
        DistanceSquared(ours, theirs, otherMotion, distanceSquared);
    return WithinReach(held->radius(otherMotion), radius_, closing, distanceSquared);
}

bool SimpleContactPass::GeometriesMeet(void* otherMotion, void* otherStatus,
                                     const MotionCallbacks* heldTable) {
    SweepVector sweep;
    const float* const velocity = heldTable->velocity(otherMotion);
    const MotionCallbacks* const extentTable =
        SweepMotion<true>(velocity, step_, otherMotion, sweep);
    float size[3];
    const float* extent = extentTable->extent(otherMotion, size);
    asm volatile("" : "+r"(extent) : : "memory");
    const float* centre = MotionTable(otherMotion)->centre(otherMotion);
    asm volatile("" : "+r"(centre) : : "memory");
    const float* const basis = StatusTable(otherStatus)->basis(otherStatus);
    ContactGeometry other;
    DynamicsCollisionGeometry::ConstructEntry(&other, basis, centre, extent, 1, &sweep.x);
    return DynamicsCollisionGeometry::FindIntersection(&other, &own_, &own_) != 0u;
}

void SimpleContactPass::Mark(unsigned index) {
    volatile Word* const words = reinterpret_cast<volatile Word*>(
        reinterpret_cast<unsigned>(row_) + (index >> 6) * 8u);
    const unsigned long long mask = runtime::ShiftLeft64(1u, 0u, index & 0x3fu);
    const unsigned low = words[0];
    const unsigned high = words[1];
    words[0] = low | static_cast<unsigned>(mask);
    words[1] = high | static_cast<unsigned>(mask >> 32);
}

void SimpleContactPass::Run() {
    PrepareGeometry();
    auto* const sentinel = reinterpret_cast<RigidBody*>(reinterpret_cast<unsigned>(&PhysicsBodyRings::Rigid()) - 0x70u);
    auto* other = BodyFromLink(static_cast<const volatile containers::RingLinks&>(PhysicsBodyRings::Rigid()).next);
    while (other != sentinel) {
        void* const status = Interface(other, 0x50);
        if (StatusTable(status)->active(status) != 0u) {
            const bool swept = (record_->flags & 0x8040u) != 0u;
            void* const motion = Interface(other, 0x48);
            if (CandidateReaches(motion, swept)) {
                const MotionCallbacks* const held = MotionTable(motion);
                if (!swept || GeometriesMeet(motion, status, held)) {
                    const MotionCallbacks* const indexTable = swept ? MotionTable(motion) : held;
                    Mark(indexTable->index(motion));
                }
            }
        }
        other = BodyFromLink(static_cast<const volatile RigidBody*>(other)->next);
    }
}
}  // namespace

void SimpleRigidBody::MarkSweptContacts(const unsigned& stepBits) {
    SimpleContactPass(*this, stepBits).Run();
}

struct SimpleBodyContactEntries {
    __attribute__((noipa, force_align_arg_pointer))
    static void Run(SimpleRigidBody* body, const unsigned* step) {
        body->MarkSweptContacts(*step);
    }
};

// Keep the original S+4 word live through callbacks; all multiplies reload it.
__attribute__((naked)) void NFS_THISCALL SimpleRigidBody::MarkSweptContactsEntry(
    SimpleRigidBody*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&SimpleBodyContactEntries::Run) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0069a5d0, nfs::car::SimpleRigidBody::MarkSweptContactsEntry);
NFS_DIAGNOSTIC_CODE(0x0069a5d0, nfs::car::SimpleRigidBody::MarkSweptContactsEntry);
