#pragma once

namespace nfs::math {

float InverseLerp_401ae0(float value, float low, float high);

// Position within a scalar interval, clamped after the native F32 rounding.
struct ScalarInterval {
    float lower;
    float upper;

    // Degenerate and unordered spans return zero.
    float ClampedPosition(float value) const;

private:
    static float PositionArguments(const float& value, float& low,
                                   const float& high);
    friend float InverseLerp_401ae0(float, float, float);
};

}  // namespace nfs::math
