#include "game/attrib/render/environment_numeric.h"
#include "game/render/lighting/flare_glow_parameters.h"
#include "game/math/precision_arithmetic.h"
#include <cstring>

namespace nfs::attrib {
void UpdateLightFlareParameters(unsigned profile, const FlareParameterServices& services) {
    namespace flare = render::flare_glow;
    if (flare::RefreshPending() == 0) return;
    if (!services.databaseAvailable(services.context)) return;
    flare::RefreshPending() = 0;
    constexpr unsigned keys[] = {
        0x356f692au,0xa95ab5adu,0xb60dac69u,0xd364e8acu,0x30ea58b4u,
        0x35ce359cu,0xf51bf17fu,0xdde4b816u,0x44c51b58u,0x93007a08u,
        0x0299e454u,0x47cb2ad7u,0xe9faf022u,0x4ff2b81cu,0x96147a22u,
        0x37b7c081u,0x8412720eu,0x1e7fdc6eu,0x20fc956eu,0xd06fc6bbu,
        0xbf79f943u,
    };
    math::WithPrecision([&]<class Real> {
        for (unsigned i = 0; i != flare::kRefreshedParameterCount; ++i) {
            void* const handle = services.open(services.context, keys[i]);
            const std::byte* record = services.profileRecord(services.context, handle, profile);
            auto& row = flare::Parameter(i);
            auto copy = [&](auto& destination, unsigned offset) {
                std::memcpy(&destination, record + offset, sizeof destination);
            };
            const auto colour = [&](unsigned offset) {
                float value;
                copy(value, offset);
                return math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(value) * 255));
            };
            row.red = colour(0); row.green = colour(4);
            row.blue = colour(8); row.opacity = colour(12);
            copy(row.maximumDepthScale,0x20); copy(row.minimumDepthScale,0x14);
            copy(row.maximumSize,0x24); copy(row.minimumSize,0x10);
            copy(row.facingExponent,0x18); copy(row.eyeOffset,0x28);
            copy(row.textureIndex,0x1c);
            services.release(services.context, handle);
        }
    });
}
} // namespace nfs::attrib
