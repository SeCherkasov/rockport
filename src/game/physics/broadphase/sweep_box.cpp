#include "game/physics/broadphase/sweep.h"

#include "core/fill.h"
#if defined(__x86_64__)
#include "game/math/precision_arithmetic.h"
#endif

namespace nfs::physics {

void SweepInterval::Detach() {
    maximum.Detach();
    minimum.Detach();
}

void SweepBox::Initialize(const SweepSpace& space, void* object,
                          const float* position, float radius) {
    InitializeArguments(space, object, position, radius);
}

void SweepBox::InitializeArguments(const SweepSpace& space, void* const& object,
                                  const float*& position,
                                  const float& radius) {
#if defined(__x86_64__)
    const auto* source=static_cast<const float* const volatile&>(position);
    math::WithPrecision([&]<class Real>() {
        const Real extent=static_cast<const volatile float&>(radius);
        const float lowX=Real(source[0])-extent;
        const float highX=Real(source[0])+extent;
        x.minimum.Initialize(&x.minimum,space.xRoot,lowX);
        x.maximum.Initialize(&x.minimum,space.xRoot,highX);
        x.box=this;
        const float lowZ=Real(source[2])-extent;
        const float highZ=Real(source[2])+extent;
        z.minimum.Initialize(&z.minimum,space.zRoot,lowZ);
        z.maximum.Initialize(&z.minimum,space.zRoot,highZ);
        z.box=this;
        owner=static_cast<void* const volatile&>(object);
    });
#else
    const float* const source = static_cast<const float* const volatile&>(position);
    using AliasedFloat = float __attribute__((may_alias));
    const volatile AliasedFloat& center =
        *reinterpret_cast<const volatile AliasedFloat*>(&position);
    float centerX;
    CopyWords(&centerX, source, 1);
    // The physical constructor uses its point argument cell as a DWORD scratch.
    CopyWords(&position, &centerX, 1);
    x.minimum.Initialize(&x.minimum, space.xRoot, static_cast<float>(
        static_cast<long double>(center) - static_cast<const volatile float&>(radius)));
    x.maximum.Initialize(&x.minimum, space.xRoot, static_cast<float>(
        static_cast<long double>(center) + static_cast<const volatile float&>(radius)));
    x.box = this;
    float centerZ;
    CopyWords(&centerZ, source + 2, 1);
    CopyWords(&position, &centerZ, 1);
    z.minimum.Initialize(&z.minimum, space.zRoot, static_cast<float>(
        static_cast<long double>(center) - static_cast<const volatile float&>(radius)));
    z.maximum.Initialize(&z.minimum, space.zRoot, static_cast<float>(
        static_cast<long double>(center) + static_cast<const volatile float&>(radius)));
    void* const capturedOwner = static_cast<void* const volatile&>(object);
    z.box = this;
    owner = capturedOwner;
#endif
}

void SweepBox::Detach() {
    z.Detach();
    x.Detach();
}

}  // namespace nfs::physics
