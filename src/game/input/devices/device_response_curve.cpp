#include "game/input/devices/response_curve.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <cstring>

#if defined(__i386__)
#include "game/input/devices/device_state.h"
#endif

namespace nfs::input {

void BuildDeviceResponseCurve(int* table, int weight) {
    math::WithPrecision([&]<class Real>() {
        const Real scale = math::IntegerFloatProduct<Real>(weight, 0.01f);
        const Real rest = Real(1) - scale;
        for (int index = 0; index < 1023; ++index) {
            const Real position = (Real(index) - Real(511)) * Real(0.0019569471f);
            table[index] = math::IntegerConversion::ToInt32(
                (position * position * position * scale + rest * position) * Real(10000));
        }
        table[1023] = table[1022];
    });
}

void PublishDeviceResponseCurve(DeviceResponseCurves& polling, DeviceResponseCurves& published,
                                int channel, int weight) {
    BuildDeviceResponseCurve(polling[channel], weight);
    std::memcpy(published, polling, sizeof(DeviceResponseCurves));
}

#if defined(__i386__)
void DevicePollingState::BuildResponseCurve(int channel, int weight) {
    BuildDeviceResponseCurve(responseCurves[channel], weight);
}
#endif

}
