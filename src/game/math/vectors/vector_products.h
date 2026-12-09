#pragma once

namespace nfs::math {
void UMath_Cross(const float*, const float*, float*);
void Cross_5d3bc0(const float*, const float*, float*);
float* NormalisedCross_41ea60(const float*, const float*, float*);
float* NormalisedDifference_410070(const float*, const float*, float*);

// Operations on borrowed triples, including overlapping input/output storage.
class VectorProducts {
public:
    static void Cross(const float* first, const float* second, float* result);
    static float* UnitCross(const float* first, const float* second, float* result);
    static float* UnitDifference(const float* first, const float* second, float* result);

private:
    static float* CrossArguments(const float* const& first,
                                 const float* const& second, float* const& result);
    static float* DifferenceArguments(const float* const& first,
                                      const float* const& second, float* const& result);
    friend void UMath_Cross(const float*, const float*, float*);
    friend void Cross_5d3bc0(const float*, const float*, float*);
    friend float* NormalisedCross_41ea60(const float*, const float*, float*);
    friend float* NormalisedDifference_410070(const float*, const float*, float*);
};
}  // namespace nfs::math
