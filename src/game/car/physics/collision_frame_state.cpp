#include "game/car/physics/collision_frame.h"
#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::car {
namespace {
using RawWord = unsigned __attribute__((may_alias));

unsigned CopyVectorWords(float* destination, const void* source) {
    auto* const output = reinterpret_cast<volatile RawWord*>(destination);
    const auto* const input = static_cast<const volatile RawWord*>(source);
    output[0] = input[0];
    output[1] = input[1];
    const unsigned last = input[2];
    output[2] = last;
    return last;
}
}  // namespace

unsigned CollisionFrame::SetInertiaScale(const void* values) {
    return CopyVectorWords(inertiaScale, values);
}

unsigned CollisionFrame::SetLocalCenter(const void* values) {
    return CopyVectorWords(localCenter, values);
}

unsigned CollisionFrame::SetWorldOrigin(const void* values) {
    return CopyVectorWords(worldOrigin, values);
}

unsigned CollisionFrame::SetInertiaDiagonal(const void* values) {
    return CopyVectorWords(inertiaDiagonal, values);
}

unsigned CollisionFrame::SetMass(float value) {
    return SetMassArgument(value);
}

unsigned CollisionFrame::SetMassArgument(const float& value) {
#if defined(__i386__)
    const auto& one = *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
    unsigned raw;
    // The reciprocal reads the actual argument again before either field is stored.
    // EAX retains its first raw read; D0 is the mass despite its legacy field name.
    asm volatile(
        "flds %[one]\n\t"
        "movl %[value], %%eax\n\t"
        "fdivs %[value]\n\t"
        "movl %%eax, %[mass]\n\t"
        "fstps %[inverse]\n\t"
        : "=&a"(raw), [mass] "=m"(velocityScale.word),
          [inverse] "=m"(inverseMass)
        : [one] "m"(one), [value] "m"(value)
        : "st", "memory");
    return raw;
#else
    return math::WithPrecision([&]<class Real>() -> unsigned {
        const auto& source = reinterpret_cast<const volatile RawWord&>(value);
        const unsigned raw = source;
        const Real reciprocal = Real(1) / static_cast<const volatile float&>(value);
        velocityScale.word = raw;
        inverseMass = static_cast<float>(reciprocal);
        return raw;
    });
#endif
}
}  // namespace nfs::car
