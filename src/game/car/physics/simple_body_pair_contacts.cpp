#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/physics/simplerigidbody.h"
#include "game/car/physics/simple_body_contact_table.h"
#include "game/math/geometry/oriented_box.h"
#include "game/runtime/integer_shifts.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/math/transforms/transform.h"

namespace nfs::car { long double NFS_THISCALL GetSpeed_69a0f0(void*); }
namespace nfs::math {
void NFS_THISCALL SeedScaledRows(void*, const void*, const void*, const void*);
}

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using HalfWord = unsigned short __attribute__((may_alias));
using Scalar = float __attribute__((may_alias));
using Index = unsigned NFS_THISCALL(void*);
using Radius = long double NFS_THISCALL(void*);
using Vector = const float* NFS_THISCALL(void*);

struct __attribute__((may_alias)) PairMotionCallbacks {
    void* unknown_00[3];
    Index* index;
    Index* group;
    Radius* radius;
    void* unknown_18[2];
    Vector* centre;
    void* unknown_24[8];
    Vector* quaternion;
};
static_assert(offsetof(PairMotionCallbacks, index) == 0xc);
static_assert(offsetof(PairMotionCallbacks, group) == 0x10);
static_assert(offsetof(PairMotionCallbacks, radius) == 0x14);
static_assert(offsetof(PairMotionCallbacks, centre) == 0x20);
static_assert(offsetof(PairMotionCallbacks, quaternion) == 0x44);

struct RadiusWords { unsigned words[3]; };

template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
void* Motion(SimpleRigidBody* body) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(body) + 0x48u);
}
const PairMotionCallbacks* Callbacks(void* motion) {
    return *reinterpret_cast<const PairMotionCallbacks* const volatile*>(motion);
}
const void* Record(SimpleRigidBody* body) {
    void* const holder = Held(body->arenaHolder);
    return *reinterpret_cast<const void* const volatile*>(holder);
}
unsigned short Flags(const void* record) {
    return *reinterpret_cast<const volatile HalfWord*>(
        reinterpret_cast<unsigned>(record) + 0x1eu);
}
unsigned char BoxFlag(const void* record) {
    return *reinterpret_cast<const volatile unsigned char*>(
        reinterpret_cast<unsigned>(record) + 0x1eu);
}
SimpleBodyContactRow* Row(unsigned index) {
    return SimpleBodyContactTable::Row(index);
}
unsigned RawWord(const float* cell) {
    return *reinterpret_cast<const volatile Word*>(cell);
}

// Native keeps the returned radius wide for FCOMP, then either writes the
// literal word or rounds that same ST0 once. Unordered uses the FSTP branch.
void CaptureRadius(long double radius, float& output) {
    const volatile Scalar& minimum =
        *reinterpret_cast<const volatile Scalar*>(NFS_AT(sharedFloatQuarter));
    unsigned status;
    asm volatile("flds %[minimum]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\t"
                 "testb $0x41,%%ah\n\tjne 1f\n\tfstp %%st(0)\n\t"
                 "movl $0x3e800000,%[output]\n\tjmp 2f\n"
                 "1:\n\tfstps %[output]\n2:"
                 : "=&a"(status), [output] "=m"(output)
                 : "t"(radius), [minimum] "m"(minimum)
                 : "st", "st(1)", "memory", "cc");
}

// 69A39C..69A3DF: subtract X/Y/Z, sum Z2+Y2+X2 without F32
// temporaries, and retain the native FCOMPP mask05/parity gate.
bool CentresOverlap(const float* here, const unsigned* other,
                    const float& ownRadius, const float& otherRadius) {
    const auto* there = reinterpret_cast<const Scalar*>(other);
    unsigned char accepted;
    asm volatile("flds %[x]\n\tfsubs %[ox]\n\t"
                 "flds %[y]\n\tfsubs %[oy]\n\t"
                 "flds %[z]\n\tfsubs %[oz]\n\t"
                 "fld %%st(0)\n\tfmul %%st(1),%%st\n\t"
                 "fld %%st(2)\n\tfmul %%st(3),%%st\n\tfaddp %%st,%%st(1)\n\t"
                 "fld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp %%st,%%st(1)\n\t"
                 "fstp %%st(3)\n\tfstp %%st(0)\n\tfstp %%st(0)\n\t"
                 "flds %[own]\n\tfadds %[other]\n\t"
                 "fld %%st(0)\n\tfmul %%st(1),%%st\n\t"
                 "fxch %%st(1)\n\tfxch %%st(2)\n\tfcompp\n\t"
                 "fnstsw %%ax\n\tfstp %%st(0)\n\ttestb $5,%%ah\n\tsetnp %%al"
                 : "=&a"(accepted)
                 : [x] "m"(here[0]), [y] "m"(here[1]), [z] "m"(here[2]),
                   [ox] "m"(there[0]), [oy] "m"(there[1]), [oz] "m"(there[2]),
                   [own] "m"(ownRadius), [other] "m"(otherRadius)
                 : "st", "st(1)", "st(2)", "st(3)", "st(4)", "memory", "cc");
    return accepted != 0u;
}

void StoreSpeedExtent(long double speed, const float& radius, unsigned& output) {
    asm volatile("fmuls %[radius]\n\tfstps %[output]"
                 : [output] "=m"(output)
                 : "t"(speed), [radius] "m"(radius)
                 : "st", "memory");
}

// Native's first inline mark captures both destination words before either
// OR. Its second mark and the standalone entry OR low before reading high.
template<bool CaptureBoth> void SetContactBit(SimpleBodyContactRow* row, unsigned index) {
    const unsigned bit = index + 0x40u;
    auto* const words = Held(reinterpret_cast<volatile Word*>(
        reinterpret_cast<unsigned>(row) + (bit >> 6) * 8u));
    const unsigned long long mask = runtime::ShiftLeft64(1u, 0u, bit & 0x3fu);
    unsigned low = Held(words[0]);
    unsigned high;
    if constexpr (CaptureBoth) {
        high = Held(words[1]);
        low |= static_cast<unsigned>(mask);
    } else {
        low |= static_cast<unsigned>(mask);
        asm volatile("" : "+r"(low) : : "memory");
        high = Held(words[1]);
    }
    high |= static_cast<unsigned>(mask >> 32);
    words[0] = low;
    words[1] = high;
}
} // namespace

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL SimpleBodyContactRow::MarkIndex(SimpleBodyContactRow* row,
                                                 unsigned index) {
    SetContactBit<false>(row, index);
}

struct SimpleRigidBody::PairContacts {
    SimpleRigidBody* own;
    SimpleRigidBody* other;
    void* ownMotion;
    void* otherMotion;
    SimpleBodyContactRow* ownRow;
    SimpleBodyContactRow* otherRow;
    unsigned otherCentre[3];
    float ownRadius;
    float otherRadius;
    math::OrientedBox ownBox;
    math::OrientedBox otherBox;
    float ownMatrix[16];
    float otherMatrix[16];
    RadiusWords ownSize;
    RadiusWords otherSize;
    volatile int boxCredit;

    PairContacts(SimpleRigidBody* first, SimpleRigidBody* second)
        : own(Held(first)), other(Held(second)), ownMotion(Motion(first)),
          otherMotion(Motion(second)), boxCredit(-1) {}

    bool SameExcludedGroup() {
        // Native holds both record pointers only for this initial flags test.
        void* const otherHolder = Held(other->arenaHolder);
        void* const ownHolder = Held(own->arenaHolder);
        const void* const otherRecord = Held(
            *reinterpret_cast<const void* const volatile*>(otherHolder));
        const void* const ownRecord = Held(
            *reinterpret_cast<const void* const volatile*>(ownHolder));
        const unsigned short otherFlags = Flags(otherRecord);
        if (((otherFlags | Flags(ownRecord)) & 0x4000u) == 0u) return false;
        const unsigned otherGroup = Held(Callbacks(otherMotion)->group(otherMotion));
        return otherGroup == Callbacks(ownMotion)->group(ownMotion);
    }

    void CaptureContactRows() {
        ownRow = Held(Row(Callbacks(ownMotion)->index(ownMotion)));
        otherRow = Held(Row(Callbacks(otherMotion)->index(otherMotion)));
        const float* const centre = Held(Callbacks(otherMotion)->centre(otherMotion));
        otherCentre[0] = RawWord(centre);
        otherCentre[1] = RawWord(centre + 1);
        otherCentre[2] = RawWord(centre + 2);
    }

    bool PassRadiusGate() {
        CaptureRadius(Callbacks(otherMotion)->radius(otherMotion), otherRadius);
        CaptureRadius(Callbacks(ownMotion)->radius(ownMotion), ownRadius);
        const float* const here = Held(Callbacks(ownMotion)->centre(ownMotion));
        return CentresOverlap(here, otherCentre, ownRadius, otherRadius);
    }

    bool NeedsBoxTest() {
        // 69A3E5..69A3FF reloads both holder/record chains after callbacks.
        if ((BoxFlag(Record(own)) & 0x80u) == 0u) return false;
        return (BoxFlag(Record(other)) & 0x80u) != 0u;
    }

    void BuildBoxes() {
        boxCredit = 0;
        asm volatile("" ::: "memory");
        boxCredit = 1;
        asm volatile("" ::: "memory");
        const float* const ownQuaternion = Held(Callbacks(ownMotion)->quaternion(ownMotion));
        ::nfs::math::QuaternionToAffine(ownQuaternion, ownMatrix);
        const float* const otherQuaternion = Held(Callbacks(otherMotion)->quaternion(otherMotion));
        ::nfs::math::QuaternionToAffine(otherQuaternion, otherMatrix);
        const float* const ownCentre = Held(Callbacks(ownMotion)->centre(ownMotion));
        ownSize.words[0] = RawWord(&ownRadius);
        ownSize.words[1] = RawWord(&ownRadius);
        StoreSpeedExtent(GetSpeed_69a0f0(own), ownRadius, ownSize.words[2]);
        otherSize.words[0] = RawWord(&otherRadius);
        otherSize.words[2] = RawWord(&otherRadius);
        otherSize.words[1] = RawWord(&otherRadius);
        StoreSpeedExtent(GetSpeed_69a0f0(other),
            *reinterpret_cast<const Scalar*>(&otherSize.words[2]), otherSize.words[2]);
        math::SeedScaledRows(&ownBox, ownMatrix, ownCentre, &ownSize);
        math::SeedScaledRows(&otherBox, otherMatrix, otherCentre, &otherSize);
    }

    void MarkBoth(bool boxPath) {
        const unsigned otherIndex = Held(Callbacks(otherMotion)->index(otherMotion));
        if (boxPath) SimpleBodyContactRow::MarkIndex(ownRow, otherIndex);
        else SetContactBit<true>(ownRow, otherIndex);
        const unsigned ownIndex = Held(Callbacks(ownMotion)->index(ownMotion));
        if (boxPath) SimpleBodyContactRow::MarkIndex(otherRow, ownIndex);
        else SetContactBit<false>(otherRow, ownIndex);
    }

    void ReleaseOneBox() {
        if (boxCredit == 1) {
            boxCredit = 0;
            asm volatile("" ::: "memory");
        } else if (boxCredit == 0) {
            boxCredit = -1;
            asm volatile("" ::: "memory");
        }
    }

    void ReleaseBoxes() {
        if (boxCredit == 1) ReleaseOneBox();
        if (boxCredit == 0) ReleaseOneBox();
    }

    __attribute__((noipa, force_align_arg_pointer))
    static void Run(void* payload) {
        auto& pair = *static_cast<PairContacts*>(payload);
        if (pair.SameExcludedGroup()) return;
        pair.CaptureContactRows();
        if (!pair.PassRadiusGate()) return;
        if (pair.NeedsBoxTest()) {
            pair.BuildBoxes();
            if (math::OrientedBox::Overlaps(&pair.ownBox, &pair.otherBox)) {
                pair.MarkBoth(true);
            }
            pair.ReleaseBoxes();
        } else {
            pair.MarkBoth(false);
        }
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void ReleaseOne(void* payload) {
        static_cast<PairContacts*>(payload)->ReleaseOneBox();
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Unwind(void* payload) {
        auto& pair = *static_cast<PairContacts*>(payload);
        if (pair.boxCredit != 0 && pair.boxCredit != 1) return;
        // One native action per boundary. If releasing the other box raises,
        // the already-published state0 still releases the own box.
        platform::RunWithRuntimeCleanup(&ReleaseOne, &Unwind, payload);
    }
    __attribute__((used, noipa, force_align_arg_pointer))
    static void Enter(SimpleRigidBody* own, SimpleRigidBody* other) {
        PairContacts pair(own, other);
        platform::RunWithRuntimeCleanup(&Run, &Unwind, &pair);
    }
};

// 69A2BC holds original S4 once in EBX through all callbacks. Copy that
// pointer to the private outgoing packet; message/home freshness is not added.
__attribute__((naked)) void NFS_THISCALL SimpleRigidBody::MarkPairContactsEntry(
    SimpleRigidBody*, SimpleRigidBody*) {
    asm volatile("pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[enter]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [enter] "i"(&PairContacts::Enter) : "memory");
}
} // namespace nfs::car

NFS_BIND_CODE(0x0068a480, nfs::car::SimpleBodyContactRow::MarkIndex);
NFS_DIAGNOSTIC_CODE(0x0068a480, nfs::car::SimpleBodyContactRow::MarkIndex);
NFS_BIND_CODE(0x0069a2a0, nfs::car::SimpleRigidBody::MarkPairContactsEntry);
NFS_DIAGNOSTIC_CODE(0x0069a2a0, nfs::car::SimpleRigidBody::MarkPairContactsEntry);
