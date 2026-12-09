#include "game/math/legacy/loaded_tyre.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/interval.h"
#include "game/math/scalar/tableangle.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::math {
namespace {
template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> const T& At(const void* object, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(object) + offset);
}

float Magnitude(float value) { return value < 0.0f ? -value : value; }

template<class Real> float SmallerSameSign(float first, float second) {
    if (!(Real(first) * second > 0.0f)) return first;
    return first > 0.0f ? (first < second ? first : second) : (first > second ? first : second);
}

// Original i686 owners are followed only when the corresponding branch
// consumes their data. Native callers supply already resolved row views.
struct SimpleTyreRows {
    void* wheel;
    const SimpleTyreContext* context;
    const void* Drive() const {
#if defined(__i386__)
        if (!context) return At<void*>(At<void*>(wheel, 0xfc), 8);
#endif
        return context->driveRows;
    }
    const void* Tyre() const {
#if defined(__i386__)
        if (!context) return At<void*>(At<void*>(wheel, 0xf8), 8);
#endif
        return context->tyreRows;
    }
    const void* Owner() const {
#if defined(__i386__)
        if (!context) return At<void*>(wheel, 0xa4);
#endif
        return context->owner;
    }
    int Index() const {
#if defined(__i386__)
        if (!context) return At<int>(wheel, 0x104);
#endif
        return *context->index;
    }
};

template<class Real> float SimpleTyreStep(void* self, const SimpleTyreRows& rows, float first, float second,
                              float third, float fourth, float fifth,
                              float sixth) {
    // 0x0069F026. The block is entered where the field is at or below nought
    // -- `test ah,0x41; jp` steps over it on "greater" and on unordered.
    if (At<float>(self, 0xd4) <= 0.0f &&
        At<unsigned char>(self, 0x10c) == 0) {
        At<float>(self, 0xd0) = second / At<float>(self, 0xc4);
    }

    // 0x0069F053. The difference is taken against the field before the field
    // is rewritten, as the original takes it.
    const float previous = At<float>(self, 0xf4);
    At<float>(self, 0xf4) = second;
    At<float>(self, 0xec) = first;
    volatile float rateCell =
        static_cast<float>((Real(second) - previous) / fifth);
    const float rate = rateCell;

    // 0x0069F079
    At<float>(self, 0xd4) = fourth > 0.0f
                                ? fourth
                                : 0.0f;
    At<float>(self, 0x108) = 1.0f;

    // 0x0069F0A6
    unsigned char locked = 0;
    if (At<float>(self, 0xcc) > 0.0f &&
        rows.Index() == 1) {
        locked = 1;
    }
    At<unsigned char>(self, 0x10c) = locked;

    // 0x0069F0D6
    bool engaged = false;
    if (Real(At<float>(self, 0xcc)) + At<float>(self, 0xc8) >
        0.0f) {
        engaged = true;
        Real contribution;
        if (Magnitude(second) < 1.0f) {
            // 0x0069F112. One quotient, held wide and read twice.
            const Real share =
                Real(-1.0f) / At<float>(self, 0xc4);
            contribution =
                share * At<float>(self, 0xcc) * second * fourth +
                share * At<float>(self, 0xc8) * second * fourth;
        } else {
            // 0x0069F149
            const void* table = rows.Drive();
            const unsigned index =
                static_cast<unsigned>(rows.Index());
            contribution =
                Real(At<float>(table, 0x08u + 4u * index)) *
                        0x1.5b15b6p0f * At<float>(self, 0xc8) *
                        10.0f +
                Real(At<float>(table, 0x10)) * 0x1.5b15b6p0f *
                    At<float>(self, 0xcc) * 10.0f;
            if (At<float>(self, 0xd0) > 0.0f) {
                contribution = -contribution;
            }
        }
        // 0x0069F19A
        At<float>(self, 0xe0) =
            static_cast<float>(contribution + At<float>(self, 0xe0));
    }

    // 0x0069F1A6
    At<float>(self, 0x100) = static_cast<float>(
        TableAngleScrubbed(first, Magnitude(second)));

    // 0x0069F1E0
    if (At<unsigned char>(self, 0x10c) != 0 ||
        At<unsigned char>(self, 0x10d) != 0) {
        At<float>(self, 0xe8) = static_cast<float>(
            Real(At<float>(self, 0xd0)) * At<float>(self, 0xc4) - second);
    } else {
        At<float>(self, 0xe8) = 0.0f;
    }

    // 0x0069F219
    float scale = 1.0f;
    bool limited = false;
    const float travel = Magnitude(At<float>(self, 0xe8));
    if (At<unsigned char>(self, 0x10d) != 0 &&
        travel > At<float>(self, 0x118)) {
        volatile float scaleCell =
            static_cast<float>(Real(At<float>(self, 0x118)) / travel);
        scale = scaleCell;
        limited = true;
        At<float>(self, 0x108) =
            static_cast<float>(Real(scale) * At<float>(self, 0x108));
    }

    // 0x0069F279
    const float reach0 = At<float>(self, 0xe8);
    volatile float squaredCell = static_cast<float>(Real(reach0) * reach0 +
                                                    Real(first) * first);
    const float squared = squaredCell;
    volatile float reachCell =
        static_cast<float>(SquareRootRaw(squared));
    const float reach = reachCell;

    // 0x0069F2A1
    const float angle = Magnitude(At<float>(self, 0x100));

    const void* table = rows.Tyre();
    const unsigned index = static_cast<unsigned>(rows.Index());

    // 0x0069F2D0. The two bounds are immediate operands, not addresses.
    const Real load =
        Real(InverseLerp_401ae0(
            angle, 0.0f, __builtin_bit_cast(float, 0x3d088889u))) *
        At<float>(table, 0x18u + 4u * index) * At<float>(self, 0x11c) *
        At<float>(self, 0xe4) * At<float>(self, 0xd4) *
        0x1.8a3d70p0f;
    // `fst` at 0x0069F2FF lays the rounded copy down and keeps the wide one;
    // the branch below hands back the wide one with its sign turned. The
    // original then drops the wide one for good (`fstp` at 0x0069F31A, or
    // the bare pop at 0x0069F322), and every later read of the cell -- the
    // multiply at 0x0069F531 and the answer at `ret` among them -- takes the
    // rounded four bytes. Without the slots GCC keeps the wide one alive on
    // the register stack and forwards it into those reads, answer included.
    volatile float loadCell = static_cast<float>(load);
    At<float>(self, 0xd8) = loadCell;
    if (At<float>(self, 0x100) > 0.0f) {
        volatile float negatedCell = static_cast<float>(-load);
        At<float>(self, 0xd8) = negatedCell;
    }

    // 0x0069F324
    const unsigned char pinned = At<unsigned char>(self, 0x10c);
    if (pinned != 0 && reach > 1.0f) {
        // 0x0069F33F. One table entry, held wide and read twice.
        const Real lever = At<float>(table, 0x20u + 4u * index);
        At<float>(self, 0xdc) = static_cast<float>(
            (lever * At<float>(self, 0xe4) * At<float>(self, 0xe8) *
             At<float>(self, 0xd4)) /
            (Real(reach) * 1.5f));
        At<float>(self, 0xd8) = static_cast<float>(
            (Real(At<float>(self, 0xe4)) / reach) * lever * first *
            At<float>(self, 0xd4) * -1.5f);
    } else {
        // 0x0069F392
        const Real spread =
            Real(At<float>(self, 0xe0)) / At<float>(self, 0xc4);
        if (!limited) {
            At<float>(self, 0xdc) = static_cast<float>(spread);
        } else {
            volatile float spreadCell = static_cast<float>(spread);
            const float held = spreadCell;
            volatile float driveCell = static_cast<float>(
                (Real(InverseLerp_401ae0(
                     third, __builtin_bit_cast(float, 0x4156930cu),
                     __builtin_bit_cast(float, 0x41b2cfdfu))) *
                     0x1.333330p-3f +
                 0x1.b33334p-1f) *
                At<float>(table, 0x20u + 4u * index) * At<float>(self, 0xe4) /
                reach * At<float>(self, 0xd4) * At<float>(self, 0xe8));
            const float drive = driveCell;
            At<float>(self, 0xdc) = static_cast<float>(
                SmallerSameSign<Real>(drive, held));
        }
    }

    // 0x0069F3FB
    if (At<unsigned char>(self, 0x10d) != 0 && !limited && pinned == 0) {
        At<float>(self, 0xdc) = static_cast<float>(
            ((Real(At<float>(self, 0x114)) * At<float>(self, 0xc4) - rate) /
             At<float>(self, 0xc4)) *
                10.0f +
            At<float>(self, 0xdc));
    }

    // 0x0069F439
    const float lateral = At<float>(self, 0xdc);
    const float longitudinal = At<float>(self, 0xd8);
    volatile float sumCell = static_cast<float>(
        Real(lateral) * lateral + Real(longitudinal) * longitudinal);
    const float squaredSum = sumCell;

    const Real ceiling =
        (Real(At<float>(self, 0xc8)) * 2.5f +
         1.0f) *
        At<float>(table, 0x38u + 4u * index) * At<float>(self, 0xe4) *
        At<float>(self, 0xd4);
    // `fst` at 0x0069F47F again: the product below has one wide factor and
    // one rounded one, and the rounded one is what the quotient uses.
    volatile float ceilingCell = static_cast<float>(ceiling);
    const float ceilingRounded = ceilingCell;
    if (ceiling * ceilingRounded < squaredSum &&
        squaredSum > 0x1.0c6f7ap-20f) {
        const Real factor =
            Real(ceilingRounded) / Real(SquareRootRaw(squaredSum));
        At<float>(self, 0x108) =
            static_cast<float>(factor * At<float>(self, 0x108));
        // Both cells are written with `fstp` by the original (0x0069F4C1 and
        // 0x0069F4CD) and read back narrow further down; the slot is what
        // makes GCC round instead of carrying the product on.
        volatile float held =
            static_cast<float>(factor * At<float>(self, 0xd8));
        At<float>(self, 0xd8) = held;
        volatile float side =
            static_cast<float>(factor * At<float>(self, 0xdc));
        At<float>(self, 0xdc) = side;
        volatile float narrowed = static_cast<float>(factor * factor * scale);
        scale = narrowed;
    }

    // 0x0069F4EC
    if (Magnitude(second) > 1.0f) {
        const void* again = rows.Tyre();
        At<float>(self, 0xdc) = static_cast<float>(
            Real(At<float>(self, 0xdc)) -
            ::nfs::Sine(Real(At<float>(self, 0x100)) *
                        0x1.921fb6p2f) /
                At<float>(again, 0x18u + 4u * index) * At<float>(self, 0xd8) *
                sixth);
    } else {
        // 0x0069F549. `test ah,0x5; jnp` keeps the magnitude only where it is
        // below one; unordered goes with the bound.
        const float steer = Magnitude(first);
        const Real narrowed = steer < 1.0f
                                         ? Real(steer)
                                         : Real(1.0f);
        // 0x0069F57B is `fstp`: the product goes into the cell rounded and
        // is read back from it, so the slot stands here too.
        volatile float scaled =
            static_cast<float>(narrowed * At<float>(self, 0xd8));
        At<float>(self, 0xd8) = scaled;
    }

    // 0x0069F581
    if (!engaged && At<unsigned>(self, 0xf0) > 1u) {
        const void* rig = rows.Owner();
        At<float>(self, 0xdc) =
            static_cast<float>(Real(At<float>(rig, 0xec)) *
                               At<float>(self, 0xdc));
        // 0x0069F5B6 is `fstp`, and 0x0069F5C6 reads the cell back: the
        // answer the original hands over is four bytes wide. Written plainly,
        // GCC keeps the product on the register stack and returns it in full
        // width -- `fsts 0xd8(%ebx)` with no pop, and nothing between it and
        // the `ret`. The slot is what makes the rounding happen; the type at
        // the assignment does not, the product being float on both sides.
        volatile float damped =
            static_cast<float>(Real(At<float>(rig, 0xf0)) *
                               At<float>(self, 0xd8));
        At<float>(self, 0xd8) = damped;
    }

    // 0x0069F5BC
    if (At<unsigned char>(self, 0x10c) != 0) {
        const float answer = At<float>(self, 0xd8);
        At<float>(self, 0x114) = 0.0f;
        At<float>(self, 0xd0) = 0.0f;
        return answer;
    }

    // 0x0069F5E1
    if (At<unsigned char>(self, 0x10d) != 0 &&
        scale < 1.0f) {
        const void* rig = rows.Owner();
        const Real settle =
            (Real(At<float>(self, 0xe0)) -
             Real(At<float>(self, 0xdc)) * At<float>(self, 0xc4) +
             At<float>(self, 0x110)) *
            0.5f;
        At<float>(self, 0x110) = static_cast<float>(settle);
        const Real pivot =
            (settle - Real(At<float>(rig, 0xe4)) * At<float>(self, 0xd0) *
                          1.5f) *
            0x1.99999ap-4f;
        const Real shift =
            pivot - (Real(scale) * At<float>(self, 0xe8)) /
                        (Real(fifth) * At<float>(self, 0xc4));
        At<float>(self, 0x114) = static_cast<float>(shift);
        const Real merged =
            shift +
            (Real(rate) / At<float>(self, 0xc4) - shift) * scale;
        At<float>(self, 0x114) = static_cast<float>(merged);
        At<float>(self, 0xd0) =
            static_cast<float>(merged * fifth + At<float>(self, 0xd0));
        return At<float>(self, 0xd8);
    }

    // 0x0069F69B
    At<float>(self, 0xd0) =
        static_cast<float>(Real(At<float>(self, 0xf4)) / At<float>(self, 0xc4));
    return At<float>(self, 0xd8);
}
}  // namespace

float UpdateSimpleTyre(void* self, const SimpleTyreContext& context, float lateral,
                       float rolling, float longitudinal, float load, float step, float scale) {
    return WithPrecision([&]<class Real>() {
        return SimpleTyreStep<Real>(self, {self, &context}, lateral, rolling, longitudinal, load, step, scale);
    });
}

#if defined(__i386__)
float NFS_THISCALL Sub_69f020(void* self, float lateral, float rolling, float longitudinal,
                             float load, float step, float scale) {
    return SimpleTyreStep<long double>(self, {self, nullptr}, lateral, rolling, longitudinal, load, step, scale);
}
#endif
}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x0069f020, nfs::math::Sub_69f020);
NFS_DIAGNOSTIC_CODE(0x0069f020, nfs::math::Sub_69f020);
#endif
