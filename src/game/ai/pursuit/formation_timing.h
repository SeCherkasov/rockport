#pragma once

#include "game/math/calculation.h"
#include "game/ai/pursuit/formation_computation.h"

namespace nfs::ai::formation {
struct FormationProgress {
    int holding;
    unsigned nearby;
    volatile float sum;
};
struct FormationTimingState {
    float volatile& elapsed;
    float volatile& tightening;
    unsigned char volatile& circleAssigned;
    unsigned char volatile& primaryGate;
    unsigned char volatile& secondaryGate;
    unsigned char volatile& groundSupport;
    unsigned char volatile& thresholdOverride;
    int volatile& supportState;
    void* volatile& heavySupport;
};
struct FormationTimingServices {
    void* context;
    void* (*level)(void*);
    const float* (*circleLimit)(void*, void* level);
    math::Calculation (*duration)(void*);
    math::Calculation (*speed)(void*);
    const float* (*outer)(void*, void* level);
    const int* (*inner)(void*, void* level);
    const int* (*count)(void*, void* level);
    unsigned char (*circle)(void*, float inner, unsigned outer, int count);
    void (*dismissSupport)(void*);
    void (*resetChase)(void*);
    bool (*tighteningEnabled)(void*);
    math::Calculation (*pace)(void*);
    math::Calculation (*tighteningLimit)(void*);
    unsigned (*requiredCount)(void*);
    void (*finishFormation)(void*);
};
void AdvanceFormationTiming(FormationTimingState state, FormationProgress& progress,
                            const volatile unsigned& elapsedWord, const FormationTimingServices& services);
void RelativeFormationPosition(const float* position, const float* target, float* output);
bool AccumulateNearbyFormation(const float* position, const float* mark, volatile float& sum);
void UnformedFormationSpot(unsigned index, float* output);

struct FormationTimingOwner {
    float volatile elapsed = 0, tightening = 0;
    unsigned char volatile circleAssigned = 0, primaryGate = 0, secondaryGate = 0;
    unsigned char volatile groundSupport = 0, thresholdOverride = 0;
    int volatile supportState = 0;
    void* volatile heavySupport = nullptr;

    void Advance(FormationProgress& progress, const volatile unsigned& elapsedWord,
                 const FormationTimingServices& services);
};

struct FormationObservation {
    void* context;
    void (*updateUnformed)(void*);
    bool (*inFormation)(void*, void* cop);
    const float* (*position)(void*, void* cop);
    void (*nearSpot)(void*, void* cop, bool near);
};

// Native computational owner. Vehicle discovery, runtime interfaces and their
// lifetimes enter through borrowed views and the publication/service callbacks.
class PursuitFormationConsumer {
  public:
    FormationTimingOwner timing;

    void Update(std::span<const FormationCandidate* const> candidates, AssignmentInput& input, unsigned limit,
                const AssignmentPublication& publication, const FormationObservation& observation,
                const volatile unsigned& elapsedWord, const FormationTimingServices& services);
    void AssignUnformed(AssignmentInput& input, unsigned goal, const AssignmentPublication& publication);
    const FormationProgress& Progress() const { return progress_; }
    FormationPlan& Plan() { return plan_; }

  private:
    FormationPlan plan_;
    std::vector<Spot> unformed_;
    FormationProgress progress_{};
};
} // namespace nfs::ai::formation
