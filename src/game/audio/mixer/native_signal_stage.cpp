#if defined(__x86_64__)
#include "game/audio/mixer/native_signal_stage.h"
#include "game/audio/mixer/gain_signal_stage.h"
#include "game/audio/mixer/summing_signal_stage.h"
#include "game/audio/mixer/one_pole_filter_stage.h"
#include "game/audio/mixer/ratio_filter_stage.h"
#include "game/audio/mixer/single_cutoff_filter_stage.h"
#include "game/audio/mixer/dual_cutoff_filter_stage.h"
#include "game/audio/mixer/resonator_stage.h"
#include "game/audio/mixer/feedback_delay_line.h"
#include "game/audio/mixer/prime_delay_length.h"
#include "game/math/calculation.h"
#include "game/math/geometry/legacy_geometry.h"
#include <cstdlib>
#include <cstring>
#include <cstdint>
namespace nfs::math {
    float* BuildFilterTaps(void*, int);
}
namespace nfs::audio {
    namespace {
        NativeSignalServices services {
        };
        void* Allocate(unsigned bytes) {
            if (!services.allocate) std::abort();
            return services.allocate(bytes);
        }
        void* Release(void* block) {
            if (!services.release) std::abort();
            return services.release(block);
        }
        template<class State, class Stage> int PullEntry(void* s, int n, const float* a, float* b, unsigned) {
            return Stage::Pull(static_cast<State*>(s), n, a, b);
        }
        template<class State, class Stage> void* ReleaseEntry(void* s) {
            return Stage::Release(static_cast<State*>(s));
        }
        int DelayEntry(void* s, int n, const float* a, float* b, unsigned) {
            return FeedbackDelayLine::Feed(static_cast<FeedbackDelayState*>(s), n, a, b);
        }
        template<class State> void ResetHeader(State* s) {
            s->source = nullptr;
            s->unk_0c = s->unk_10 = s->unk_14 = 0;
            s->active = 0;
            s->releaseEntry = nullptr;
        }
        template<class Memory> void Filter(Memory* state, int count, const float* input, float* output) {
            nfs::math::WithPrecision([&]<class Real>() {
                auto& s = *static_cast<volatile Memory*>(state);
                for (int i = 0; i<count; ++i) {
                    Real value = (Real(s.history[7])+Real(input[i]))*Real(s.taps[0]);
                    value = value+(Real(s.history[2])+Real(s.history[4]))*Real(s.taps[3]);
                    value = value+(Real(s.history[5])+Real(s.history[1]))*Real(s.taps[2]);
                    value = value+(Real(s.history[0])+Real(s.history[6]))*Real(s.taps[1]);
                    value = value+Real(s.history[3])*Real(s.taps[4]);
                    output[i] = static_cast<float>(value);
                    for (int j = 7; j>0; --j)s.history[j] = s.history[j-1];
                    s.history[0] = input[i];
                }
            });
        }
        template<class State, class Stage> int InitFilter(State* s) {
            ResetHeader(s);
            s->pullEntry = &PullEntry<State, Stage>;
            for (float& f:s->filter.history)f = 0;
            return 0;
        }
        template<class State> int PullFilter(State* s, int n, const float* a, float* b, bool useReply) {
            int used = n;
            if (s->source) {
                const int reply = PullNativeSignal(s->source, n, b, const_cast<float*>(a), s->sourceFlag);
                if (reply<=0) return reply;
                if (useReply)used = reply;
            }
            Filter(&s->filter, used, a, b);
            return used;
        }
    }
    void SetNativeSignalServices(NativeSignalServices value) {
        services = value;
    }
    int PullNativeSignal(void* source, int count, const float* first, float* second, unsigned flag) {
        // Read the real callback prefix without giving the source a false type.
        NativeSignalPull entry;
        std::memcpy(&entry, source, sizeof(entry));
        return entry(source, count, first, second, flag);
    }
    int GainSignalStage::Initialize(GainSignalState* s) {
        ResetHeader(s);
        s->pullEntry = &PullEntry<GainSignalState, GainSignalStage>;
        s->gain = 0;
        return 0;
    }
    void GainSignalStage::Configure(GainSignalState* s, const int* parameter) {
        nfs::math::WithPrecision([&]<class Real>() {
            s->gain = static_cast<float>(Real(*parameter)*Real(0x1p-8f));
        });
    }
    int GainSignalStage::Pull(GainSignalState* s, int n, const float* a, float* b) {
        if (s->source) {
            const int reply = PullNativeSignal(s->source, n, b, const_cast<float*>(a), s->sourceFlag);
            if (reply<=0) return reply;
        }
        nfs::math::WithPrecision([&]<class Real>() {
            for (int i = 0; i<n; ++i)b[i] = static_cast<float>(Real(a[i])*Real(s->gain));
        });
        return n;
    }
    int SummingSignalStage::Initialize(SummingSignalState* s) {
        s->firstSource = s->secondSource = nullptr;
        s->unk_10 = s->unk_14 = 0;
        s->active = 0;
        s->pullEntry = &PullEntry<SummingSignalState, SummingSignalStage>;
        s->releaseEntry = &ReleaseEntry<SummingSignalState, SummingSignalStage>;
        s->scratch = nullptr;
        s->capacity = 0;
        return 0;
    }
    void* SummingSignalStage::Release(SummingSignalState* s) {
        return s->scratch?::nfs::audio::Release(s->scratch):nullptr;
    }
    int SummingSignalStage::Pull(SummingSignalState* s, int n, const float* a, float* b) {
        if (n>s->capacity) {
            if (s->scratch)::nfs::audio::Release(s->scratch);
            s->capacity = n;
            s->scratch = static_cast<float*>(Allocate(unsigned(n)*4));
        }
        int reply = PullNativeSignal(s->firstSource, n, a, b, 1);
        if (reply<=0) return reply;
        reply = PullNativeSignal(s->secondSource, n, a, s->scratch, 2);
        if (reply<=0) return reply;
        nfs::math::WithPrecision([&]<class Real>() {
            for (int i = 0; i<n; ++i)b[i] = static_cast<float>(Real(s->scratch[i])+Real(b[i]));
        });
        return n;
    }
    int OnePoleFilterStage::Initialize(OnePoleFilterState* s) {
        ResetHeader(s);
        s->pullEntry = &PullEntry<OnePoleFilterState, OnePoleFilterStage>;
        s->filter.previous = 0;
        return 0;
    }
    void OnePoleFilterStage::Process(OnePoleFilterMemory* state, int n, const float* a, float* b) {
        nfs::math::WithPrecision([&]<class Real>() {
            auto& s = *static_cast<volatile OnePoleFilterMemory*>(state);
            Real previous = s.previous;
            int i = 0;
            do {
                const Real feedback = s.feedbackGain;
                const Real gain = s.inputGain;
                previous = previous*feedback+gain*Real(a[i]);
                b[i] = static_cast<float>(previous);
                ++i;
            }
            while (i<n);
            s.previous = static_cast<float>(previous);
        });
    }
    int OnePoleFilterStage::Pull(OnePoleFilterState* s, int n, const float* a, float* b) {
        if (s->source) {
            const int reply = PullNativeSignal(s->source, n, b, const_cast<float*>(a), s->sourceFlag);
            if (reply<=0) return reply;
        }
        Process(&s->filter, n, a, b);
        return n;
    }
    int RatioFilterStage::Initialize(RatioFilterState* s) {
        return InitFilter<RatioFilterState, RatioFilterStage>(s);
    }
    int SingleCutoffFilterStage::Initialize(SingleCutoffFilterState* s) {
        return InitFilter<SingleCutoffFilterState, SingleCutoffFilterStage>(s);
    }
    int DualCutoffFilterStage::Initialize(DualCutoffFilterState* s) {
        return InitFilter<DualCutoffFilterState, DualCutoffFilterStage>(s);
    }
    void RatioFilterStage::Configure(RatioFilterState* s, const int* p) {
        nfs::math::WithPrecision([&]<class Real>() {
            s->filter.ratio = static_cast<float>(Real(p[0]>>7)/Real(p[1]>>8));
        });
        nfs::math::BuildFilterTaps(&s->filter, 3);
    }
    void SingleCutoffFilterStage::Configure(SingleCutoffFilterState* s, const int* p) {
        nfs::math::WithPrecision([&]<class Real>() {
            const Real numerator = p[0]>>8;
            s->filter.cutoff = static_cast<float>((numerator+numerator)/Real(p[1]>>8));
        });
        nfs::math::BuildFilterTaps(&s->filter, 2);
    }
    void DualCutoffFilterStage::Configure(DualCutoffFilterState* s, const int* p) {
        nfs::math::WithPrecision([&]<class Real>() {
            const Real divisor = p[2]>>8;
            s->filter.firstCutoff = static_cast<float>(Real(p[0]>>7)/divisor);
            s->filter.secondCutoff = static_cast<float>(Real(p[1]>>7)/divisor);
        });
        nfs::math::BuildFilterTaps(&s->filter, 4);
    }
    int RatioFilterStage::Pull(RatioFilterState* s, int n, const float* a, float* b) {
        return PullFilter(s, n, a, b, true);
    }
    int SingleCutoffFilterStage::Pull(SingleCutoffFilterState* s, int n, const float* a, float* b) {
        return PullFilter(s, n, a, b, false);
    }
    int DualCutoffFilterStage::Pull(DualCutoffFilterState* s, int n, const float* a, float* b) {
        return PullFilter(s, n, a, b, true);
    }
}
namespace nfs::audio {
    int ResonatorStage::Initialize(ResonatorState* s) {
        ResetHeader(s);
        s->pullEntry = &PullEntry<ResonatorState, ResonatorStage>;
        s->unk_34 = 0;
        s->previousWord = s->olderWord = 0;
        return 0;
    }
    void ResonatorStage::Configure(ResonatorState* s, const int* p) {
        nfs::math::WithPrecision([&]<class Real>() {
            const float gain = static_cast<float>(Real(p[3])*Real(0x1p-8f));
            const int centre = p[0]>>8, width = p[2]>>8, rate = p[1]>>8;
            s->centre = static_cast<float>(centre);
            s->width = static_cast<float>(width);
            s->sampleRate = rate;
            const Real pole = Real(1)-(Real(width)*Real(__builtin_bit_cast(float, 0x40490fdbu)))/Real(rate);
            s->pole = static_cast<float>(pole);
            const float squared = static_cast<float>(pole*pole);
            const float angle = static_cast<float>((Real(centre)*Real(__builtin_bit_cast(float, 0x40c90fdbu)))/Real(rate));
            const Real cosine = static_cast<Real>(nfs::math::CosineOfAngle(angle));
            const Real doubled = Real(s->pole)+Real(s->pole);
            const Real tap = cosine*(doubled/(Real(squared)+Real(1)));
            s->tap = static_cast<float>(tap);
            const float rootArgument = static_cast<float>(-(tap*tap));
            const Real root = static_cast<Real>(nfs::math::RootOfOnePlus(rootArgument));
            s->level = static_cast<float>((root*(Real(1)-Real(squared)))*Real(gain));
        });
    }
    void ResonatorStage::Process(ResonatorState* state, int n, const float* a, float* b) {
        nfs::math::WithPrecision([&]<class Real>() {
            auto& s = *static_cast<volatile ResonatorState*>(state);
            const bool band = Real(s.sampleRate)*Real(__builtin_bit_cast(float, 0x3f22f983u))>Real(s.width)&&s.centre>0&&Real(s.sampleRate>>1)>Real(s.centre);
            for (int i = 0; i<n; ++i) {
                if (!band) {
                    // The original load/store quiets signaling NaNs on bypass.
                    volatile double loaded = static_cast<double>(a[i]);
                    b[i] = static_cast<float>(loaded);
                    continue;
                }
                const Real driven = (Real(a[i])+Real(1e-20f))*Real(s.level);
                const Real paired = Real(s.pole)*Real(s.tap);
                const Real resonant = driven+(paired+paired)*Real(__builtin_bit_cast(float, s.previousWord));
                const Real squared = Real(s.pole)*Real(s.pole);
                const Real damped = resonant-squared*Real(__builtin_bit_cast(float, s.olderWord));
                b[i] = static_cast<float>(damped);
                s.olderWord = s.previousWord;
                s.previousWord = __builtin_bit_cast(unsigned, b[i]);
            }
        });
    }
    int ResonatorStage::Pull(ResonatorState* s, int n, const float* a, float* b) {
        int used = n;
        if (s->source) {
            used = PullNativeSignal(s->source, n, b, const_cast<float*>(a), s->sourceFlag);
            if (used<=0) return used;
        }
        Process(s, used, a, b);
        return used;
    }
    unsigned FeedbackDelayLine::Construct(FeedbackDelayState* s) {
        ResetHeader(s);
        s->feedEntry = &DelayEntry;
        s->releaseEntry = &ReleaseEntry<FeedbackDelayState, FeedbackDelayLine>;
        s->samples = nullptr;
        s->allocation = nullptr;
        return 0;
    }
    void* FeedbackDelayLine::Release(FeedbackDelayState* s) {
        if (!s->allocation) return nullptr;
        void* answer = ::nfs::audio::Release(s->allocation);
        s->allocation = nullptr;
        s->samples = nullptr;
        return answer;
    }
    int PrimeDelayLength::SquareRoot(int value) {
        unsigned trial = 0;
        for (; ; ) {
            const int square = __builtin_bit_cast(int, trial*trial);
            ++trial;
            if (square==value) return int(trial-1);
            if (square>value) return int(trial-2);
        }
    }
    int PrimeDelayLength::Select(int first, int second) {
        const int scaled = __builtin_bit_cast(int, unsigned(first)*unsigned(second))/1000;
        unsigned candidate = scaled<3?3u:unsigned(scaled);
        for (; ; ) {
            const int limit = SquareRoot(__builtin_bit_cast(int, candidate))+1;
            bool composite = false;
            for (int d = 2; d<=limit; ++d) {
                if (__builtin_bit_cast(int, candidate)%d==0) {
                    ++candidate;
                    composite = true;
                    break;
                }
                if (d==limit) return __builtin_bit_cast(int, candidate);
            }
            if (!composite)continue;
        }
    }
    int PrimeDelayLength::Aligned(int first, int second) {
        return __builtin_bit_cast(int, unsigned(Select(first, second/16))<<4);
    }
    void FeedbackDelayLine::Configure(FeedbackDelayState* s, const unsigned* p) {
        const int half = __builtin_bit_cast(int, p[0])>>1;
        const int first = __builtin_bit_cast(int, p[1]);
        const int second = __builtin_bit_cast(int, p[2]);
        Release(s);
        nfs::math::WithPrecision([&]<class Real>() {
            const Real gain = Real(half)*Real(__builtin_bit_cast(float, 0x3c010204u));
            s->feedbackGain = static_cast<float>(gain);
            s->outputGain = static_cast<float>(-gain);
        });
        s->length = PrimeDelayLength::Aligned(first>>8, second>>8);
        const unsigned bytes = unsigned(s->length)*4;
        s->allocation = Allocate(bytes+16);
        s->samples = reinterpret_cast<float*>((reinterpret_cast<std::uintptr_t>(s->allocation)+15)&~std::uintptr_t(15));
        std::memset(s->samples, 0, bytes);
        s->position = 0;
    }
    void FeedbackDelayLine::Mix(FeedbackDelayState* state, int count, const float* input, float* output) {
        nfs::math::WithPrecision([&]<class Real>() {
            auto& s = *static_cast<volatile FeedbackDelayState*>(state);
            float* samples = s.samples+s.position;
            for (int i = 0; i<count; i+=4) {
                const Real first = (Real(s.feedbackGain)*Real(samples[0])+Real(input[0]))+Real(1e-20f);
                const Real second = (Real(s.feedbackGain)*Real(samples[1])+Real(input[1]))+Real(1e-20f);
                volatile float third = static_cast<float>((Real(s.feedbackGain)*Real(samples[2])+Real(input[2]))+Real(1e-20f));
                volatile float fourth = static_cast<float>((Real(samples[3])*Real(s.feedbackGain)+Real(input[3]))+Real(1e-20f));
                output[0] = static_cast<float>(first*Real(s.outputGain)+Real(samples[0]));
                output[1] = static_cast<float>(second*Real(s.outputGain)+Real(samples[1]));
                output[2] = static_cast<float>(Real(third)*Real(s.outputGain)+Real(samples[2]));
                output[3] = static_cast<float>(Real(fourth)*Real(s.outputGain)+Real(samples[3]));
                samples[2] = third;
                samples[0] = static_cast<float>(first);
                samples[3] = fourth;
                input+=4;
                output+=4;
                samples+=4;
                samples[-3] = static_cast<float>(second);
            }
        });
    }
    int FeedbackDelayLine::Feed(FeedbackDelayState* s, int n, const float* a, float* b) {
        if (s->source) {
            const int answer = PullNativeSignal(s->source, n, b, const_cast<float*>(a), s->sourceFlag);
            if (answer<=0) return answer;
        }
        int remaining = n;
        while (remaining>0) {
            if (s->position>=s->length)s->position = 0;
            int run = s->length-s->position;
            if (run>remaining)run = remaining;
            Mix(s, run, a, b);
            s->position+=run;
            a+=run;
            b+=run;
            remaining-=run;
        }
        return n;
    }
}
#endif
