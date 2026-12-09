#include "game/audio/voices/stitch_loop_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::audio {
void UpdateStitchLoop(StitchLoopRuntime& self, const void* settings, const volatile float& step) {
    for (unsigned index=0;index!=2;++index) {
        void* voice=self.voices[index];
        if (!voice) continue;
        self.services->Update(voice,settings);
        voice=self.voices[index];
        if (self.services->Pending(voice)!=0) continue;
        if (voice) self.services->Delete(voice);
        self.voices[index]=nullptr;
    }
    const unsigned elapsed=math::WithPrecision([&]<class Real> {
        return static_cast<unsigned>(math::IntegerConversion::ToInt32(
            math::RoundCalculation<Real>(math::Calculation(step) * -1000.f)));
    });
    *self.remaining=static_cast<unsigned short>(*self.remaining+elapsed);
    if (std::bit_cast<short>(static_cast<unsigned short>(*self.remaining))>=0) return;
    *self.remaining=*self.reload;
    int slot=-1;
    if (!self.voices[0]) slot=0;
    if (!self.voices[1]) slot=1;
    else if (slot==-1) return;
    void* const voice=self.services->Create();
    self.voices[slot]=voice;
    self.services->Play(voice);
}
}
