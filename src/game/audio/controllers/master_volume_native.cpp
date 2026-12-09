#if defined(__x86_64__)
#include "game/audio/controllers/master_volume_native.h"
#include "game/audio/controllers/master_volume_mode_flags.h"
#include "game/audio/controllers/master_volume_levels.h"
#include "game/audio/curves/gain_curve.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
namespace nfs::audio {
namespace {
struct ModeContext {
    MasterVolumeSoundController& controller;
    MasterVolumeEnvironment& environment;
    unsigned Mode() const {return environment.owner->mode;}
    unsigned Requested() const {return environment.requestedMask;}
    bool MovieFive() const {
        const auto* movie=environment.movieMode;
        return movie&&*movie==5;
    }
    auto* Settings() const {return environment.owner->settings;}
    void Publish(unsigned slot,int value) {controller.output[slot]=value;}
    void PostBreaker(bool breaker) {
        auto* owner=environment.owner;
        if((owner->previousMode==10)!=breaker)environment.services.PostBreaker(*owner,breaker);
    }
};
}

void MasterVolumeSoundController::Update(MasterVolumeEnvironment& env) {
    math::WithPrecision([&]<class Real> {
        auto R = [](math::Calculation x) { return math::RoundCalculation<Real>(x); };
        ModeContext context{*this,env};
        PublishMasterVolumeChannels(context);
        PublishMasterVolumeModeFlags(context);
        output[9] = env.listenerMode == 3 ? 32767 : 0;
        output[10] = math::IntegerConversion::ToInt32(R(math::Calculation(env.frontendVolume) * 32767.0f));
    });
}
} // namespace nfs::audio

#endif
