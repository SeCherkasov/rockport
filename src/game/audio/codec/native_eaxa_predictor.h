#pragma once
#include "game/math/precision_arithmetic.h"

namespace nfs::audio::detail {
// WordBlockTransform::DecodeWideBlock: each sample is stored before becoming
// predictor history. Keep every x87 arithmetic boundary at the selected width.
template<class Real>
float EaXaSample(float previous, float current, float first, float second, float residual) {
    const auto early = math::RoundCalculation<Real>(
        math::RoundCalculation<Real>(math::Calculation(current) * first) + residual);
    return math::StoreCalculation32(math::RoundCalculation<Real>(
        math::RoundCalculation<Real>(math::Calculation(previous) * second) + early));
}

// 0x004E1070 alternates three addition orders within each group of five pairs.
// The second sample consumes the register value of the first, before F32 store.
template<class Real>
void GinsuPair(float& lead, float& across, float first, float second,
               float high, float low, unsigned index) {
    const auto a = math::RoundCalculation<Real>(math::Calculation(first) * across);
    const auto b = math::RoundCalculation<Real>(math::Calculation(second) * lead);
    const auto nextLead = index % 5 == 1
        ? math::RoundCalculation<Real>(math::RoundCalculation<Real>(a + high) + b)
        : math::RoundCalculation<Real>(math::RoundCalculation<Real>(b + high) + a);
    const auto c = math::RoundCalculation<Real>(math::Calculation(second) * across);
    const auto d = math::RoundCalculation<Real>(nextLead * first);
    const auto nextAcross = index % 5 < 2
        ? math::RoundCalculation<Real>(math::RoundCalculation<Real>(c + low) + d)
        : math::RoundCalculation<Real>(math::RoundCalculation<Real>(d + low) + c);
    lead = math::StoreCalculation32(nextLead);
    across = math::StoreCalculation32(nextAcross);
}
}
