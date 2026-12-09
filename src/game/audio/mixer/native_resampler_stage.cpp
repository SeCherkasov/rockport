#if defined(__x86_64__)
#include "game/audio/mixer/resampler_stage.h"
#include "game/audio/mixer/linear_sample_resampler.h"
#include "game/audio/mixer/cubic_sample_resampler.h"
#include <cstring>
namespace nfs::audio {
    namespace {
        int PullEntry(void* self, int n, const float* a, float* b, unsigned) {
            return ResamplerStage::Pull(static_cast<ResamplerState*>(self), n, a, b);
        }
        void LinearScalar(int n, const float* a, float* b, int* index, unsigned* fraction, unsigned whole, unsigned step) {
            LinearSampleResampler::Scalar(n, a, b, index, fraction, __builtin_bit_cast(int, whole), step);
        }
        void LinearVector(int n, const float* a, float* b, int* index, unsigned* fraction, unsigned whole, unsigned step) {
            LinearSampleResampler::Vector(n, a, b, index, fraction, __builtin_bit_cast(int, whole), step);
        }
        void Keep(ResamplerState* s, const float* from) {
            for (unsigned i = 0; i<4; ++i)s->history[i] = __builtin_bit_cast(unsigned, from[i]);
        }
        int Clear(ResamplerState* s, int answer) {
            if (!s->primed)s->primed = 1;
            for (unsigned& word:s->history)word = 0;
            return answer;
        }
    }
    unsigned ResamplerStage::SetRate(ResamplerState* s, unsigned rate) {
        s->rate = rate;
        return rate;
    }
    int ResamplerStage::Initialize(ResamplerState* s, unsigned flags, unsigned mode) {
        s->pullEntry = &PullEntry;
        s->releaseEntry = nullptr;
        s->position = 0;
        s->primed = 0;
        s->historyLength = mode?1:0;
        const bool vector = (flags&2)!=0;
        s->resampleEntry = mode?(vector?&CubicSampleResampler::Vector:&CubicSampleResampler::Scalar):(vector?&LinearVector:&LinearScalar);
        for (unsigned& word:s->history)word = 0;
        return 0;
    }
    int ResamplerStage::Pull(ResamplerState* s, int count, const float* first, float* second) {
        const unsigned rate = s->rate;
        if (rate==65536) {
            unsigned want = static_cast<unsigned>(count);
            const bool primed = s->primed!=0;
            const int history = s->historyLength;
            float* output = second;
            if (!primed)want = want-static_cast<unsigned>(history)+4;
            else for (int i = history; i<4; ++i)*output++=__builtin_bit_cast(float, s->history[i]);
            int answer = count;
            if (s->source)answer = PullNativeSignal(s->source, __builtin_bit_cast(int, want), first, output, s->sourceFlag);
            if (answer<=0) return Clear(s, answer);
            const float* from;
            if (!s->primed) {
                s->primed = 1;
                from = output+count-s->historyLength;
            }
            else from = output+count-4;
            Keep(s, from);
            return count;
        }
        float* input = const_cast<float*>(first);
        unsigned want = (rate*static_cast<unsigned>(count)+s->position)>>16;
        if (!s->primed) {
            const int history = s->historyLength;
            want+=4-static_cast<unsigned>(history);
            for (int i = 0; i<history; ++i)*input++=0;
        }
        else {
            for (unsigned word:s->history)*input++=__builtin_bit_cast(float, word);
        }
        if (__builtin_bit_cast(int, want)>0&&s->source) {
            const int answer = PullNativeSignal(s->source, __builtin_bit_cast(int, want), second, input, s->sourceFlag);
            if (answer<=0) return Clear(s, answer);
        }
        if (s->primed)input+=s->historyLength-4;
        else s->primed = 1;
        unsigned fraction = s->position<<16;
        int index = 0;
        const unsigned currentRate = s->rate;
        s->resampleEntry(count, input, second, &index, &fraction, currentRate>>16, currentRate<<16);
        s->position = (static_cast<unsigned>(index)<<16)|(fraction>>16);
        Keep(s, input+static_cast<int>((s->position>>16)-static_cast<unsigned>(s->historyLength)));
        s->position&=65535;
        return count;
    }
}
#endif
