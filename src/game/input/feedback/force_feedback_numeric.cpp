#include "game/input/feedback/force_feedback_channels.h"
#include "game/input/feedback/force_feedback_constants.h"
#include "game/input/diagnostics/input_diagnostics.h"

#include "core/original.h"
#include "core/x87.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/input.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::input {

namespace {

struct DeviceGainProperty {
    unsigned size;
    unsigned headerSize;
    unsigned object;
    unsigned how;
    unsigned data;
};
static_assert(sizeof(DeviceGainProperty) == 0x14);

constexpr unsigned kForceGain = 7u;

}  // namespace

long ForceEffectBank::SetDeviceGain(unsigned* holder, unsigned percent) {
    const unsigned clamped = percent > 100u ? 100u : percent;
    DeviceGainProperty property = {
        0x14u, 0x10u, 0u, 0u, clamped * 10000u / 100u,
    };
    ::nfs::input::InputDiagnostics::WriteDebugLine(
        "Setting gain to %d\n", clamped);

    void* const device = reinterpret_cast<void*>(
        *static_cast<volatile unsigned*>(holder));
    const long result = device != nullptr
        ? ::nfs::platform::input::SetDeviceProperty(
              device, reinterpret_cast<const void*>(kForceGain), &property)
        : std::bit_cast<long>(percent);
    if (result < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            "ERROR: Failed to set overall force gain\n");
    }
    // Retain the port's saved result; native's logger EAX is not a proven API.
    return result;
}

unsigned ForceEffectBank::DeviceGainPercent(unsigned* holder) {
    void* const device = reinterpret_cast<void*>(
        *static_cast<volatile unsigned*>(holder));
    // Keep the accepted zero value when the native null-device path leaves
    // the data word unwritten. It is not a native uninitialized-stack model.
    DeviceGainProperty property = {0x14u, 0x10u, 0u, 0u, 0u};
    const long result = device != nullptr
        ? ::nfs::platform::input::GetDeviceProperty(
              device, reinterpret_cast<const void*>(kForceGain), &property)
        : std::bit_cast<long>(reinterpret_cast<unsigned>(holder));
    if (result < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            "ERROR: Failed to get overall force gain\n");
        return 0xffffffffu;
    }
    return property.data * 100u / 10000u;
}

void ForceEffectBank::RestoreDeviceGain(unsigned* holder) {
    if (*static_cast<volatile unsigned*>(holder) == 0u) {
        return;
    }
    if (DeviceGainPercent(holder) != 100u) {
        SetDeviceGain(holder, 100u);
    }
}

void ForceFeedbackChannels::BuildHeadingScale() {
    for (int degree = 0; degree < 360; ++degree) {
        const long double angle = static_cast<long double>(degree) *
            *reinterpret_cast<const volatile double*>(NFS_AT(rdata_008ADFE0)) *
            ::nfs::input::DegreesToHalfTurns();
        headingScale[degree] = ::nfs::math::IntegerConversion::ToInt32(
            ::nfs::Sine(angle) *
            *reinterpret_cast<const volatile double*>(NFS_AT(rdata_00897A30)));
    }
}

void ForceFeedbackChannels::AccumulateConstantFromHeading(
    int channel, int amount, int heading) {
    const unsigned offset = static_cast<unsigned>(heading % 360) * 4u;
    const unsigned factor = *reinterpret_cast<const volatile unsigned*>(
        reinterpret_cast<unsigned>(headingScale) + offset);
    const int product = std::bit_cast<int>(
        factor * static_cast<unsigned>(amount));
    AccumulateConstant(channel, product / 1000);
}

}  // namespace nfs::input
