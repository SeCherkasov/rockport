#pragma once

namespace nfs::input {
using DeviceResponseCurves = int[2][1024];

void BuildDeviceResponseCurve(int* table, int weight);
void PublishDeviceResponseCurve(DeviceResponseCurves& polling, DeviceResponseCurves& published,
                                int channel, int weight);
}
