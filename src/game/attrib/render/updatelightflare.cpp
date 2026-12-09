#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/attrib/database/current_database.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/instances/attrib.h"
#include "game/render/lighting/flare_glow_parameters.h"
#include "game/render/lighting/xbox360_environment.h"
#include <cstring>

namespace nfs::attrib {
namespace {

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

void CopyFloatWord(float& destination, const unsigned char* source) {
    std::memcpy(&destination, source, sizeof(destination));
}

}  // namespace

// 0x00502640 refreshes the first 21 flare rows once Attrib is available.
// The last row keeps its defaults even though the original also encodes its key.
void UpdateLightFlareParametersForProfile(GraphicsProfile profile) {
    namespace flare = ::nfs::render::flare_glow;
    if (flare::RefreshPending() == 0) { return; }
    if (::nfs::attrib::CurrentDatabase() == nullptr) { return; }
    flare::RefreshPending() = 0;

    const unsigned keys[flare::kParameterCount] = {
        0x356f692au, 0xa95ab5adu, 0xb60dac69u, 0xd364e8acu, 0x30ea58b4u,
        0x35ce359cu, 0xf51bf17fu, 0xdde4b816u, 0x44c51b58u, 0x93007a08u,
        0x0299e454u, 0x47cb2ad7u, 0xe9faf022u, 0x4ff2b81cu, 0x96147a22u,
        0x37b7c081u, 0x8412720eu, 0x1e7fdc6eu, 0x20fc956eu, 0xd06fc6bbu,
        0xbf79f943u, 0x55eaa808u,
    };

    const float scale = Global<float>(NFS_AT(sharedUnsignedByteMaximum));
    for (unsigned index = 0; index < flare::kRefreshedParameterCount; ++index) {
        // The instance is 0x14 bytes: 0x00452380 writes up to +0x12.
        unsigned handle[5];
        ::nfs::CodeAt<void NFS_THISCALL(void*, unsigned, int, int)>(
            0x005025c0u)(handle, keys[index], 0, 0);

        const unsigned char* const record =
            ::nfs::render::xbox360_environment::ReadProfileAttributeBase(
                *reinterpret_cast<const CollectionHandle*>(handle),profile);
        auto& row = flare::Parameter(index);

        row.red = static_cast<float>(
            static_cast<long double>(At<float>(record, 0x0)) * scale);
        row.green = static_cast<float>(
            static_cast<long double>(At<float>(record, 0x4)) * scale);
        row.blue = static_cast<float>(
            static_cast<long double>(At<float>(record, 0x8)) * scale);
        row.opacity = static_cast<float>(
            static_cast<long double>(At<float>(record, 0xc)) * scale);

        CopyFloatWord(row.maximumDepthScale, record + 0x20);
        CopyFloatWord(row.minimumDepthScale, record + 0x14);
        CopyFloatWord(row.maximumSize, record + 0x24);
        CopyFloatWord(row.minimumSize, record + 0x10);
        CopyFloatWord(row.facingExponent, record + 0x18);
        CopyFloatWord(row.eyeOffset, record + 0x28);
        row.textureIndex = At<std::int32_t>(record, 0x1c);

        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(handle));
    }
}

void UpdateLightFlareParameters() {
    UpdateLightFlareParametersForProfile(
        ::nfs::render::xbox360_environment::ActiveGraphicsProfile());
}

}  // namespace nfs::attrib

namespace nfs::render::xbox360_environment {
void RefreshProfileLightFlareParameters(GraphicsProfile profile) {
    flare_glow::RefreshPending()=1;
    attrib::UpdateLightFlareParametersForProfile(profile);
}
}  // namespace nfs::render::xbox360_environment

NFS_BIND_CODE(0x00502640, nfs::attrib::UpdateLightFlareParameters);
NFS_DIAGNOSTIC_CODE(0x00502640, nfs::attrib::UpdateLightFlareParameters);
