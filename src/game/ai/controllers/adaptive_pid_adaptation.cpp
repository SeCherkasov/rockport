#include "game/ai/controllers/adaptive_pid.h"
#include "game/ai/controllers/simple_adaptive_pid.h"

namespace nfs::ai {
math::Calculation AdaptivePidController::ResponseTerm(volatile unsigned* actual,
                                                      volatile unsigned& weight) {
    return CalculatePidResponse(DecisionView(), actual, weight);
}
unsigned AdaptivePidController::Adapt(volatile unsigned* actual, AdaptScratch& scratch) {
    return AdaptPid(DecisionView(), actual, scratch);
}
unsigned AdaptivePidController::AdaptSpan(const volatile unsigned* actual) {
    return AdaptPidSpan(DecisionView(), actual);
}
unsigned SimpleAdaptivePidController::Track(volatile unsigned* actual, volatile unsigned& errorWord) {
    return TrackPid(controller.DecisionView(), error, actual, errorWord);
}
} // namespace nfs::ai
