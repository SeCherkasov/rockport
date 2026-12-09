#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/camera/controllers/camera_registry_storage.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// One accumulator over a circular list of placed objects.
//
// 0x0047C440 walks the list the owner at 0x00911050 keeps, and for each object
// asks two questions through its own table: where it stands, and which way a
// second vector of its own points. Objects nearer than 0.8 and further than 7
// are dropped, and so are those the caller is not looking at; what is left is
// added into the triple at 0x00911270 as a unit direction times a weight, and
// the address of that triple is the answer.
//
// The three distances that decide it are all held at two widths, and both
// widths are the original's. The squared distance is compared against 0.64 at
// eighty bits and against 49 at thirty-two, because the original stores it
// with `fst` at 0x0047C508 and reloads the four bytes for the second compare.
// The same shape stands twice more, at 0x0047C587 and 0x0047C606, where a
// clamp tests its lower end wide and its upper end narrow. Writing either one
// with a single name would round what the original leaves wide, or leave wide
// what it rounds.
//
// The three comparisons against a bound are read off their masks and they do
// not agree with each other about an unordered pair. Mask 0x41 with `jne` at
// 0x0047C517, 0x0047C574, 0x0047C591 and 0x0047C612 is a test for zero, and an
// unordered pair takes the refusing branch with "below": written `!(x > bound)`
// it drops a NaN, which is what the original does. Mask 0x5 with `jp` at
// 0x0047C52C, 0x0047C5AB, 0x0047C627 and 0x0047C694 sends "above", "equal" and
// "unordered" down one branch together, so it is `!(x < bound)` and never
// `x >= bound`.
//
// Every helper here lives at a replaced address and so is called BY NAME:
// PermuteMatrixAxes (0x0045E240), NormaliseThree (0x0045F490), Distance3
// (0x0045F340) and MultiplyAdd3IntoFirst (0x0045F640). The two calls the
// original makes through the object's own table stay indirect: they are a real
// vtable -- the pointer is the first word of the object -- so the object goes
// in ecx and the convention is thiscall.

namespace nfs::math {

// All four at replaced addresses; see the note above.
void PermuteMatrixAxes(float* destination, const float* source);
void NormaliseThree(float* result, const float* source);
long double Distance3(const float* a, const float* b);
float* MultiplyAdd3IntoFirst(float* result, const float* base,
                             const float* direction, float amount);

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The width the original keeps on the coprocessor stack; the same spelling as
// in geom10.cpp, and for the same reason.
inline long double Wide(float value) { return value; }

// Slot 0x4 of the object's table: writes a sixteen-float placement into the
// buffer it is handed. Slot 0x8: writes a four-float vector into the same kind
// of buffer. Both are thiscall with one stack argument.
using PlacementFn = void(NFS_THISCALL*)(void*, float*);
using VectorFn = void(NFS_THISCALL*)(void*, float*);

// The clamp the original writes three times over, spelled once. The lower end
// is decided on the unrounded value and the upper end on the rounded one --
// 0x0047C58B reads what `fdiv` left on the stack, 0x0047C5A2 reads the four
// bytes `fst` put in the frame -- and both bounds come out of the image.
inline float ClampToUnit(long double wide, float rounded) {
    if (!(wide > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    if (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) < rounded) {
        return 1.0f;  // 0x0047C5AF stores the bits, not a reloaded value
    }
    return rounded;
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Distance3Fn = decltype(::nfs::math::Distance3);

// 0x0047C440. Sum the pull of every listed object toward `point`, weighted by
// range and by how squarely it faces `direction`, and answer the triple the
// sum lives in.
//
// `ret 0x8` over two stack arguments and nothing arriving in ecx, so stdcall.
//
// The head is a one-shot flag at 0x00911280 whose only effect here is to set
// itself: 0x0047C45E is the whole of that branch. It is kept because some
// other reader of the byte can tell whether this ran at all.
float* NFS_THISCALL AccumulateNearbyPull(void* /*self*/, const float* point,
                                        const float* direction) {
    // 0x0047C44C. The byte is read through a character type, which may alias
    // the word the `or` writes back, so nothing is hidden from the compiler.
    if ((*reinterpret_cast<const unsigned char*>(NFS_AT(bss_00911280)) & 1u) == 0u) {
        NFS_OBJ(bss_00911280, .field_00) |= 1u;
    }

    // 0x0047C469..0x0047C486. Word stores into a triple every later read takes
    // as float, which is the pair `make types` is for.
    ::nfs::StoreWordAt(NFS_AT(bss_00911270, __builtin_offsetof(::nfs::copy::Bss_00911270, field_08)), 0u);
    ::nfs::StoreWordAt(NFS_AT(bss_00911270, __builtin_offsetof(::nfs::copy::Bss_00911270, field_04)), 0u);
    ::nfs::StoreWordAt(NFS_AT(bss_00911270), 0u);

    float* const total = reinterpret_cast<float*>(NFS_AT(bss_00911270));

    void* owner = Global<void*>(::nfs::camera::CameraMembershipListAddress());
    void* sentinel = At<void*>(owner, 0x4);
    void* node = At<void*>(sentinel, 0x0);

    while (node != sentinel) {
        void* const subject = At<void*>(node, 0x8);

        // 0x0047C4A3. A real table -- its pointer is the first word of the
        // object -- so the object goes in ecx.
        float placement[16];
        At<PlacementFn>(At<void*>(subject, 0x0), 0x4)(subject, placement);

        float rebased[16];
        PermuteMatrixAxes(rebased, placement);

        // 0x0047C4C4..0x0047C4E2. The translation row of the rebased
        // placement, less the caller's point. The third component is the one
        // the original keeps on the stack across its store (`fst` at
        // 0x0047C4EC), and it multiplies the reloaded copy by itself.
        // The first two are stored with `fstp` and never read wide again, so
        // both need the slot: naming a float does not round a float
        // expression at -O3.
        volatile float deltaXSlot = rebased[12] - point[0];
        const float deltaX = deltaXSlot;
        volatile float deltaYSlot = rebased[13] - point[1];
        const float deltaY = deltaYSlot;
        const long double deltaZWide = Wide(rebased[14]) - point[2];
        volatile float deltaZSlot = deltaZWide;
        const float deltaZ = deltaZSlot;

        float delta[3];
        delta[0] = deltaX;
        delta[1] = deltaY;
        delta[2] = deltaZ;

        const long double squaredWide =
            (deltaZWide * deltaZ + Wide(deltaX) * deltaX) + Wide(deltaY) * deltaY;
        volatile float squaredSlot = squaredWide;
        const float squared = squaredSlot;

        // 0x0047C50C and 0x0047C521. Nearer than 0.8, further than 7, or an
        // unordered length: the object is passed over.
        if (!(squaredWide > Constant(NFS_AT_INT(rdata_00895064))) ||
            !(squared < Constant(NFS_AT_INT(rdata_00895060)))) {
            node = At<void*>(node, 0x0);
            owner = Global<void*>(::nfs::camera::CameraMembershipListAddress());
            sentinel = At<void*>(owner, 0x4);
            continue;
        }

        NormaliseThree(delta, delta);  // 0x0047C53A, in place

        float facing[3];
        NormaliseThree(facing, direction);  // 0x0047C548

        // 0x0047C54D..0x0047C56C, in the original's order.
        const long double squareness =
            (Wide(facing[2]) * delta[2] + Wide(delta[0]) * facing[0]) +
            Wide(facing[1]) * delta[1];
        if (!(squareness > Constant(NFS_AT_INT(cameraCurveHalfRecord)))) {
            node = At<void*>(node, 0x0);
            owner = Global<void*>(::nfs::camera::CameraMembershipListAddress());
            sentinel = At<void*>(owner, 0x4);
            continue;
        }

        // 0x0047C57D. The reach falls off as one over the squared distance and
        // is clamped into the unit range; the divisor is the rounded length.
        const long double nearnessWide = Wide(Constant(NFS_AT_INT(rdata_0089505C))) / squared;
        volatile float nearnessSlot = nearnessWide;
        const float nearness = ClampToUnit(nearnessWide, nearnessSlot);

        // 0x0047C5C3. The second question to the object, and the three
        // components come back in another basis: the answer's third component
        // leads, the first follows it turned round, and the second closes.
        float aim[4];
        At<VectorFn>(At<void*>(subject, 0x0), 0x8)(subject, aim);

        float rebasedAim[3];
        rebasedAim[1] = -Wide(aim[0]);  // 0x0047C5D7, negated on the stack
        rebasedAim[0] = aim[2];         // 0x0047C5EA, a word move
        rebasedAim[2] = aim[1];         // 0x0047C5EE, a word move

        // 0x0047C5F2. Fifteen units of separation is the near end of the
        // ramp and eighty-five more is the far one.
        const long double farnessWide =
            (::nfs::Named<Distance3Fn>(&::nfs::math::Distance3)(direction, rebasedAim) - Constant(
                NFS_AT_INT(rdata_00894614))) *
            Constant(NFS_AT_INT(rdata_00895058));
        volatile float farnessSlot = farnessWide;
        const float farness = ClampToUnit(farnessWide, farnessSlot);

        // 0x0047C642..0x0047C67B. Both unit vectors are rebuilt -- the second
        // one for the second time -- and their dot product is stored narrow.
        float aimUnit[3];
        NormaliseThree(aimUnit, rebasedAim);
        NormaliseThree(facing, direction);

        volatile float alignmentSlot =
            (Wide(aimUnit[2]) * facing[2] + Wide(aimUnit[1]) * facing[1]) +
            Wide(aimUnit[0]) * facing[0];
        const float alignment = alignmentSlot;

        // 0x0047C689. Only a vector pointing back at the caller counts, and
        // an unordered one counts for nothing: mask 0x5 with `jp` keeps the
        // zero on "above", "equal" and "unordered" alike.
        const long double opposition =
            alignment < Constant(NFS_AT_INT(sharedFloatZero)) ? -Wide(alignment) : 0.0L;

        // 0x0047C69E. The amount is rounded on its way into the argument
        // slot, which is what `fstp DWORD PTR [esp]` at 0x0047C6AD does.
        const long double amount = (Wide(farness) + opposition) * nearness;
        MultiplyAdd3IntoFirst(total, total, delta, static_cast<float>(amount));

        node = At<void*>(node, 0x0);
        owner = Global<void*>(::nfs::camera::CameraMembershipListAddress());
        sentinel = At<void*>(owner, 0x4);
    }

    return total;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0047c440, nfs::math::AccumulateNearbyPull);
NFS_DIAGNOSTIC_CODE(0x0047c440, nfs::math::AccumulateNearbyPull);
