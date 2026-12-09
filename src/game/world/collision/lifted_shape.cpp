#include "game/world/collision/contact_pipeline.h"
#include <cstring>
namespace nfs::world {
namespace {
template <class Real> float Narrow(Real value) {
    volatile float slot = value;
    return slot;
}
float Read(const void* record, unsigned offset) {
    float value;
    std::memcpy(&value, static_cast<const std::byte*>(record) + offset, 4);
    return value;
}
} // namespace
void ConfigureLiftedShape(const void* source, float scale, car::DynamicsCollisionGeometry& target,
                          float* cleared, unsigned short& packed) {
    // Packed publication precedes the matrix snapshot and can alias source.
    unsigned short selected;
    std::memcpy(&selected, static_cast<const std::byte*>(source) + 0x26, 2);
    std::memcpy(&packed, &selected, 2);
    float origin[3];
    std::memcpy(origin, source, 12);
    unsigned basis[16];
    std::memcpy(basis, static_cast<const std::byte*>(source) + 0x30, 64);
    for (int i = 2; i >= 0; --i) {
        unsigned zero = 0;
        std::memcpy(cleared + i, &zero, 4);
    }
    float row[3];
    std::memcpy(row, basis + 4, 12);
    float placed[3], blank[3];
    math::WithPrecision([&]<class Real>() {
        const Real lift = Read(source, 0x14);
        for (unsigned i = 0; i < 3; ++i)
            placed[i] = Narrow(Real(row[i]) * lift + origin[i]);
        const float faded = Narrow(Real(scale) * 0.0f);
        for (auto& value : blank)
            value = faded;
    });
    basis[12] = basis[13] = basis[14] = 0;
    basis[15] = 0x3f800000u;
    unsigned span[3];
    std::memcpy(span, static_cast<const std::byte*>(source) + 0x10, 12);
    car::DynamicsCollisionGeometry::ConfigureEntry(&target, reinterpret_cast<const float*>(basis), placed,
                                                   reinterpret_cast<const float*>(span), 1, blank);
}
} // namespace nfs::world
