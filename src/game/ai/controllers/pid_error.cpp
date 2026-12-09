#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/ai/controllers/pid_error.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/controllers/pid_decisions.h"

namespace nfs::ai {
namespace {
void RunCleanup(void (*operation)(void*), void (*cleanup)(void*), void* payload) {
#if defined(__x86_64__)
    try { operation(payload); }
    catch (...) { cleanup(payload); throw; }
    cleanup(payload);
#else
    platform::RunWithRuntimeCleanup(operation, cleanup, payload);
#endif
}
}


void PidError::ConstructChannels(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    PidError* const error = lifetime.error;
    error->stepHistory.Initialize(lifetime.capacity);
    lifetime.stage = 0;
    error->integralHistory.Initialize(lifetime.capacity);
    // The next incoming word is read only after the second channel completes.
    const unsigned derivativeCapacity = *lifetime.derivativeCapacity;
    lifetime.stage = 1;
    error->derivativeHistory.Initialize(derivativeCapacity);
    volatile PidError* const storage = error;
    storage->scaleWord = *lifetime.scale;
    storage->currentSampleWord = 0;
    storage->previousSampleWord = 0;
    lifetime.stage = -1;
}

void PidError::ReleaseChannel(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    Channel* const channel = stage == 1 ? &lifetime.error->integralHistory
                                        : &lifetime.error->stepHistory;
    channel->Destroy();
}

void PidError::UnwindChannels(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0) {
        // Keep the first channel protected if releasing the second throws.
        RunCleanup(ReleaseChannel, UnwindChannels, payload);
    }
}

PidError* PidError::Initialize(unsigned capacity, const unsigned& derivativeCapacity,
                               const unsigned& scale) {
    Lifetime lifetime{this, capacity, &derivativeCapacity, &scale, -1};
    RunCleanup(ConstructChannels, UnwindChannels, &lifetime);
    return this;
}

void PidError::DestroyChannels(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    PidError* const error = lifetime.error;
    lifetime.stage = 1;
    error->derivativeHistory.Destroy();
    lifetime.stage = 0;
    error->integralHistory.Destroy();
    lifetime.stage = -1;
    error->stepHistory.Destroy();
}

void PidError::Destroy() {
    Lifetime lifetime{this, 0, nullptr, nullptr, 1};
    RunCleanup(DestroyChannels, UnwindChannels, &lifetime);
}

void PidError::Record(unsigned sampleWord, unsigned stepWord,
                      unsigned char disableDerivative, unsigned char disableIntegral) {
    unsigned integralWord, derivativeWord;
    RecordPidErrorSample(currentSampleWord, previousSampleWord, sampleWord, stepWord,
                         disableDerivative != 0, disableIntegral != 0, integralWord, derivativeWord);
    stepHistory.Record(stepWord);
    integralHistory.Record(integralWord);
    derivativeHistory.Record(derivativeWord);
}

math::Calculation PidError::Integral() const {
    const auto& storage = *static_cast<const volatile PidError*>(this);
    const int count = storage.integralHistory.count;
    return IntegratePidError(count, storage.integralHistory.sum, storage.scaleWord,
                             storage.stepHistory.sum);
}

}  // namespace nfs::ai
