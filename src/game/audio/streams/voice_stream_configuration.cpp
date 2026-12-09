#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/ginsu_synth_data.h"
#include "game/audio/streams/voice_stream_configuration.h"
#include "game/audio/streams/voice_stream_workspace.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
unsigned Bits(int value) { return __builtin_bit_cast(unsigned, value); }
float Float(unsigned value) { return __builtin_bit_cast(float, value); }
int Add(int left, int right) { return Signed(Bits(left) + Bits(right)); }
float CountScale() { return *reinterpret_cast<volatile float*>(NFS_AT(rdata_00897F2C)); }
float FadeScale() { return *reinterpret_cast<volatile float*>(NFS_AT(rdata_00897F34)); }
float SpanScale() { return *reinterpret_cast<volatile float*>(NFS_AT(rdata_00898B98)); }
float Half() { return *reinterpret_cast<volatile float*>(NFS_AT(sharedGeneralHalf)); }
float Zero() { return *reinterpret_cast<volatile float*>(NFS_AT(sharedFloatZero)); }
using PickStep = int NFS_THISCALL(void*, float);
int Round(float value) {
    int result;
    asm volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

class DescriptionCounts {
public:
    DescriptionCounts(VoiceStreamWorkspace* owner, volatile unsigned* incoming)
        : owner_(owner), incoming_(incoming),
          description_(reinterpret_cast<void*>(incoming[0])) {}
    bool AcceptRate() {
        const int rate = *reinterpret_cast<volatile int*>(static_cast<unsigned char*>(description_) + 0x18);
        // Even the zero-rate rejection overwrites the caller's original S4.
        incoming_[0] = Bits(rate);
        if (rate == 0) return false;
        const int known = Signed(owner_->resetPending);
        return known <= 0 || rate == known;
    }
    bool FitWorkspace() {
        // FILD rereads original S4. FST overwrites that same cell with F32
        // while retaining the wide integer value for the first multiply.
        const long double rate = static_cast<long double>(Signed(incoming_[0]));
        asm volatile("fsts %0" : "=m"(incoming_[0]) : "t"(rate) : "memory");
        const long double scaled = rate * CountScale();
        volatile float secondCopy = static_cast<float>(scaled);
        volatile float firstCopy = static_cast<float>(scaled);
        first_ = Round(firstCopy);
        second_ = Round(secondCopy);
        const float narrowRate = Float(incoming_[0]);
        const float fadeScale = FadeScale();
        const long double fade = static_cast<long double>(narrowRate) * fadeScale;
        asm volatile("fstps %0" : "=m"(incoming_[0]) : "t"(fade) : "st", "memory");
        third_ = Round(Float(incoming_[0]));
        return Add(third_, second_) <= owner_->sampleCount;
    }
    void Publish() const {
        ::nfs::audio::AudioLibraryMutex::Enter();
        owner_->transitionSamples = first_;
        owner_->blockSamples = second_;
        owner_->crossfadeSamples = third_;
        owner_->unk_28 = reinterpret_cast<unsigned>(description_);
        ::nfs::audio::AudioLibraryMutex::Leave();
    }
private:
    volatile VoiceStreamWorkspace* owner_;
    volatile unsigned* incoming_;
    void* const description_;
    int first_ = 0;
    int second_ = 0;
    int third_ = 0;
};

class FrequencyUpdate {
public:
    FrequencyUpdate(VoiceStreamWorkspace* owner, volatile unsigned* incoming)
        : owner_(owner), incoming_(incoming) {}
    void SamplePosition() {
        void* const wave = reinterpret_cast<void*>(owner_->unk_28);
        if (wave != nullptr) {
            const float position = Float(incoming_[0]);
            sampled_ = CodeAt<PickStep>(0x004e1350u)(wave, position);
        }
    }
    void Publish() const {
        ::nfs::audio::AudioLibraryMutex::Enter();
        const float amount = Float(incoming_[1]);
        long double scaled = static_cast<long double>(amount) * SpanScale();
        asm volatile("" : "+t"(scaled) : : "memory");
        owner_->targetStep = sampled_;
        // Native FSTP overwrites actual S8, then FIST overwrites actual S4.
        // Both operands must remain the caller's words, even when they alias
        // targetStep/blocksLeft or something reached by a callback.
        asm volatile("fstps %0" : "=m"(incoming_[1]) : "t"(scaled) : "st", "memory");
        float remainder;
        asm volatile("flds %2\n\tfistl %0\n\tfisubl %0\n\tfstps %1"
            : "=m"(incoming_[0]), "=m"(remainder)
            : "m"(incoming_[1]) : "st", "memory");
        const int sign = Signed(__builtin_bit_cast(unsigned, remainder)) >> 31;
        const int rounded = Signed(incoming_[0]);
        owner_->blocksLeft = Add(Add(sign, rounded), 1);
        ::nfs::audio::AudioLibraryMutex::Leave();
    }
private:
    volatile VoiceStreamWorkspace* owner_;
    volatile unsigned* incoming_;
    int sampled_ = 0;
};
} // namespace

__attribute__((noipa, force_align_arg_pointer))
char VoiceStreamConfiguration::ConfigureIncoming(VoiceStreamWorkspace* owner, volatile unsigned* incoming) {
    DescriptionCounts counts(owner, incoming);
    if (!counts.AcceptRate() || !counts.FitWorkspace()) return 0;
    counts.Publish();
    return 1;
}
__attribute__((naked, noipa))
char NFS_THISCALL VoiceStreamConfiguration::Configure(VoiceStreamWorkspace*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&VoiceStreamConfiguration::ConfigureIncoming) : "memory");
}
__attribute__((noipa, force_align_arg_pointer))
char VoiceStreamConfiguration::UpdateIncoming(VoiceStreamWorkspace* owner, volatile unsigned* incoming) {
    FrequencyUpdate frequency(owner, incoming);
    frequency.SamplePosition();
    frequency.Publish();
    return 1;
}
__attribute__((naked, noipa))
char NFS_THISCALL VoiceStreamConfiguration::UpdateFrequency(VoiceStreamWorkspace*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : "i"(&VoiceStreamConfiguration::UpdateIncoming) : "memory");
}
__attribute__((noipa, force_align_arg_pointer))
long double NFS_THISCALL VoiceStreamConfiguration::Rate(VoiceStreamWorkspace* owner) {
    volatile VoiceStreamWorkspace* const state = owner;
    const int count = Signed(state->resetPending);
    if (count == 0) return Zero();
    void* const wave = reinterpret_cast<void*>(state->unk_28);
    if (wave == nullptr) return Zero();
    volatile float numerator = static_cast<float>(count);
    volatile float position = static_cast<float>(static_cast<long double>(state->standing) + Half());
    const long double slope = GinsuSynthData::CyclePeriod(static_cast<GinsuSynthData*>(wave), position);
    return static_cast<long double>(numerator) / slope;
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004e1c10, nfs::audio::VoiceStreamConfiguration::Configure);
NFS_DIAGNOSTIC_CODE(0x004e1c10, nfs::audio::VoiceStreamConfiguration::Configure);
NFS_BIND_CODE(0x004e1cd0, nfs::audio::VoiceStreamConfiguration::UpdateFrequency);
NFS_DIAGNOSTIC_CODE(0x004e1cd0, nfs::audio::VoiceStreamConfiguration::UpdateFrequency);
NFS_BIND_CODE(0x004e1d30, nfs::audio::VoiceStreamConfiguration::Rate);
NFS_DIAGNOSTIC_CODE(0x004e1d30, nfs::audio::VoiceStreamConfiguration::Rate);
