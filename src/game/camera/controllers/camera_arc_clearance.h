#pragma once
#include "core/original.h"

namespace nfs::camera {
// A query owns two attribute handles, a copied ground plane, and the sampled
// trajectory. Output pointers and span remain borrowed across callbacks.
class CameraArcClearance final {
public:
    struct Incoming;
    static float Measure(Incoming& incoming);
private:
    struct Operation;
};

__attribute__((noipa)) float MeasureCameraArcClearance(void* source, float span,
                                                      float* peak, float* reached);
} // namespace nfs::camera
