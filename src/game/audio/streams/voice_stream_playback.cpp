#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/ginsu_synth_data.h"
#include "game/audio/streams/voice_stream_playback.h"
#include "game/audio/streams/voice_stream_workspace.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/streams/sound_header_decoder.h"
#include "game/audio/formats/audio_parameter_record.h"
#include "game/audio/voices/voice_group_playback.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> T& Field(void* p, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(p) + offset);
}
int Signed(unsigned n) { return __builtin_bit_cast(int, n); }
unsigned Bits(int n) { return __builtin_bit_cast(unsigned, n); }
float Float(unsigned n) { return __builtin_bit_cast(float, n); }
int Add(int a, int b) { return Signed(Bits(a) + Bits(b)); }
int Sub(int a, int b) { return Signed(Bits(a) - Bits(b)); }
short* SampleAddress(short* base, int index) {
    return reinterpret_cast<short*>(reinterpret_cast<unsigned>(base) + Bits(index) * 2u);
}
float Zero() { return *reinterpret_cast<volatile float*>(NFS_AT(sharedFloatZero)); }
float One() { return *reinterpret_cast<volatile float*>(NFS_AT(sharedUnitAndBaseInterface)); }
using PickStep = int NFS_THISCALL(void*, float);
using RampSample = int NFS_THISCALL(void*, float);
using RoundPosition = int(float);

int Round(float value) {
    int result;
    asm volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}
// FISUB uses the full signed integer; converting it to float first loses bits.
int Floor(float value) {
    int rounded;
    float remainder;
    asm volatile("flds %2\n\tfistl %0\n\tfisubl %0\n\tfstps %1"
        : "=m"(rounded), "=m"(remainder) : "m"(value) : "st");
    return Add(rounded, Signed(__builtin_bit_cast(unsigned, remainder)) >> 31);
}
int Ceiling(float value) {
    int rounded;
    float remainder;
    asm volatile("flds %2\n\tfistl %0\n\tfisubrl %0\n\tfstps %1"
        : "=m"(rounded), "=m"(remainder) : "m"(value) : "st");
    return Sub(rounded, Signed(__builtin_bit_cast(unsigned, remainder)) >> 31);
}
// All three native comparisons test x87 status mask 5 with JP. Unordered
// follows the same branch as greater/equal, without changing the control word.
bool Less(float left, float right) {
    unsigned short status;
    asm volatile("flds %2\n\tflds %1\n\tfcompp\n\tfnstsw %%ax"
        : "=a"(status) : "m"(left), "m"(right) : "st", "st(1)");
    return (status & 0x0500u) == 0x0100u;
}
bool LessInteger(int left, float right) {
    unsigned short status;
    asm volatile("flds %2\n\tfildl %1\n\tfcompp\n\tfnstsw %%ax"
        : "=a"(status) : "m"(left), "m"(right) : "st", "st(1)");
    return (status & 0x0500u) == 0x0100u;
}

class StreamStart {
public:
    StreamStart(VoiceStreamWorkspace* owner, volatile unsigned* amount, void* frame)
        : owner_(owner), amount_(amount), frame_(frame) {}
    bool Ready() const { return owner_->callbackHandle >= 0 && owner_->unk_28 != 0; }
    void ResetActive() const {
        if (owner_->resetPending != 0) {
            ::nfs::audio::AudioLibraryMutex::Enter();
            StreamCallbackRegistry::Reset(owner_->callbackHandle);
            ::nfs::audio::AudioLibraryMutex::Leave();
            owner_->resetPending = 0;
        }
    }
    void SelectPosition() const {
        const float amount = Float(*amount_);
        void* const wave = Wave();
        const int step = CodeAt<PickStep>(0x004e1350u)(wave, amount);
        const int owed = owner_->transitionSamples;
        void* const positionWave = Wave();
        owner_->readCursor = step;
        owner_->currentStep = step;
        owner_->targetStep = step;
        owner_->blocksLeft = 1;
        owner_->owedSamples = owed;
        owner_->standing = static_cast<float>(GinsuSynthData::FindCyclePosition(static_cast<GinsuSynthData*>(positionWave), step));
    }
    void PrepareDescription() const {
        Field<unsigned short>(frame_, 0) = Field<unsigned short>(Wave(), 0x18);
        Field<unsigned char>(frame_, 2) = 1;
        Field<unsigned char>(frame_, 3) = 8;
        SoundHeaderDecoder::Initialize(Bytes() + 0x40);
        Field<unsigned short>(frame_, 0x48) = 4;
        AudioParameterRecord::Reset(Bytes() + 0x28);
        Field<unsigned char>(frame_, 0x28) = 0;
    }
    void OpenAndPrime() const {
        ::nfs::audio::AudioLibraryMutex::Enter();
        const int opened = VoiceGroupPlayback::Start(owner_->callbackHandle, frame_, Bytes() + 0x40, Bytes() + 0x28);
        owner_->status = opened;
        if (opened >= 0) {
            unsigned bytes = Bits(owner_->blockSamples) * 2u;
            void* buffer = reinterpret_cast<void*>(owner_->bufferBegin);
            FillBlock(buffer, 0u, bytes);
            bytes = Bits(owner_->blockSamples) * 2u;
            buffer = reinterpret_cast<void*>(owner_->bufferSplit);
            FillBlock(buffer, 0u, bytes);
            const unsigned pending = Field<unsigned>(Wave(), 0x18);
            const unsigned oldFlags = Field<unsigned>(frame_, 8);
            const unsigned length = Bits(owner_->blockSamples);
            const unsigned flags = (oldFlags & 0x80000000u) | (length & 0x7fffffffu);
            const int handle = owner_->callbackHandle;
            owner_->resetPending = pending;
            Field<unsigned>(frame_, 8) = flags;
            Field<unsigned>(frame_, 0x10) = owner_->bufferBegin;
            StreamCallbackRegistry::Append(handle, Bytes() + 4);
            const int nextHandle = owner_->callbackHandle;
            Field<unsigned>(frame_, 0x10) = owner_->bufferSplit;
            StreamCallbackRegistry::Append(nextHandle, Bytes() + 4);
        }
        ::nfs::audio::AudioLibraryMutex::Leave();
    }
    int Status() const { return owner_->status; }
private:
    void* Wave() const { return reinterpret_cast<void*>(owner_->unk_28); }
    unsigned char* Bytes() const { return static_cast<unsigned char*>(frame_); }
    volatile VoiceStreamWorkspace* owner_;
    volatile unsigned* amount_;
    void* frame_;
};

class StreamFill {
public:
    StreamFill(VoiceStreamWorkspace* owner, volatile unsigned* output, void* frame)
        : owner_(owner), output_(output), request_(reinterpret_cast<unsigned*>(static_cast<unsigned char*>(frame) + 0x2c)),
          scratch_(reinterpret_cast<short*>(static_cast<unsigned char*>(frame) + 0x50)) {}
    void RefreshRamp() {
        void* wave = Wave();
        if (wave) {
            const int current = owner_->currentStep;
            volatile float standing = static_cast<float>(GinsuSynthData::FindCyclePosition(static_cast<GinsuSynthData*>(wave), current));
            owner_->standing = standing;
        }
        const int current = owner_->currentStep;
        const int target = owner_->targetStep;
        const int distance = Sub(target, current);
        const int blocks = owner_->blocksLeft;
        volatile float step = static_cast<float>(static_cast<long double>(distance) / blocks);
        step_ = step;
    }
    void LocateCrossing() {
        const int owed = owner_->owedSamples;
        const int length = owner_->blockSamples;
        if (owed < length && Wave() != nullptr) {
            void* wave = Wave();
            const int cursor = owner_->readCursor;
            volatile float sampled = static_cast<float>(GinsuSynthData::FindCyclePosition(static_cast<GinsuSynthData*>(wave), cursor));
            volatile float lengthSlot = static_cast<float>(owner_->blockSamples);
            const float lengthValue = lengthSlot;
            wave = Wave();
            volatile float head = static_cast<float>(lengthValue / GinsuSynthData::CyclePeriod(static_cast<GinsuSynthData*>(wave), sampled));
            wave = Wave();
            const float standing = owner_->standing;
            const long double whole = step_ / GinsuSynthData::CyclePeriod(static_cast<GinsuSynthData*>(wave), standing);
            volatile float origin = static_cast<float>(static_cast<long double>(owner_->standing) - sampled);
            volatile float span = static_cast<float>(whole - head);
            const int remaining = owner_->owedSamples;
            const int block = owner_->blockSamples;
            const long double ratio = static_cast<long double>(remaining) / block;
            volatile float ratioRounded = static_cast<float>(ratio);
            volatile float position = static_cast<float>(ratio * span + origin);
            volatile float wholeBlock = static_cast<float>(static_cast<long double>(span) + origin);
            const int positionFloor = Floor(position);
            const int blockFloor = Floor(wholeBlock);
            if (positionFloor != blockFloor) {
                boundary_ = Less(position, wholeBlock) ? Ceiling(position) : Floor(position);
                fraction_ = (static_cast<long double>(boundary_) - origin) / span;
            } else {
                volatile float magnitude = __builtin_fabsf(span);
                const int covered = Ceiling(magnitude);
                volatile float absolutePosition = __builtin_fabsf(position);
                if (LessInteger(covered, absolutePosition)) {
                    boundary_ = Less(position, Zero())
                        ? CodeAt<RoundPosition>(0x004e0ff0u)(position)
                        : CodeAt<RoundPosition>(0x004e1020u)(position);
                    fraction_ = ratioRounded;
                }
            }
        }
        if (boundary_ == 0) fraction_ = One();
    }
    void ReadHead() {
        const int length = owner_->blockSamples;
        volatile float counted = static_cast<float>(static_cast<long double>(length) * fraction_);
        count_ = Round(counted);
        void* wave = Wave();
        if (wave) {
            short* const output = Output();
            const int cursor = owner_->readCursor;
            Read(wave, cursor, count_, output);
        }
        advanced_ = Add(owner_->readCursor, count_);
        const int left = Sub(owner_->owedSamples, count_);
        owner_->readCursor = advanced_;
        owner_->owedSamples = left;
        if (left < 0) owner_->owedSamples = 0;
        produced_ = count_;
    }
    void ReadCrossing() {
        if (boundary_ == 0) return;
        short* const tail = SampleAddress(Output(), count_);
        void* wave = Wave();
        if (wave) {
            const int length = owner_->crossfadeSamples;
            Read(wave, advanced_, length, tail);
            const int cursor = owner_->readCursor;
            wave = Wave();
            const long double standing = GinsuSynthData::FindCyclePosition(static_cast<GinsuSynthData*>(wave), cursor);
            wave = Wave();
            volatile float crossing = static_cast<float>(static_cast<long double>(boundary_) + standing);
            const int moved = CodeAt<RampSample>(0x004e1410u)(wave, crossing);
            const int wanted = owner_->crossfadeSamples;
            wave = Wave();
            owner_->readCursor = moved;
            Read(wave, moved, wanted, scratch_);
        }
        Crossfade(tail);
        const int length = owner_->crossfadeSamples;
        const int block = owner_->blockSamples;
        const int transition = owner_->transitionSamples;
        produced_ = Add(length, count_);
        const int cursor = owner_->readCursor;
        const int resumed = Add(cursor, length);
        const int debt = Sub(transition, length);
        const int rest = Sub(block, produced_);
        owner_->readCursor = resumed;
        owner_->owedSamples = debt;
        if (rest > 0) {
            wave = Wave();
            if (wave) Read(wave, resumed, rest, SampleAddress(Output(), produced_));
            const int afterCursor = owner_->readCursor;
            const int afterOwed = owner_->owedSamples;
            produced_ = owner_->blockSamples;
            owner_->readCursor = Add(afterCursor, rest);
            owner_->owedSamples = Sub(afterOwed, rest);
        }
    }
    void AdvanceRamp() const {
        volatile float advance = static_cast<float>(static_cast<long double>(owner_->currentStep) + step_);
        const int rounded = Round(advance);
        const int blocks = owner_->blocksLeft;
        owner_->currentStep = rounded;
        if (blocks > 1) owner_->blocksLeft = Sub(blocks, 1);
    }
    unsigned Submit() const {
        request_[1] = (request_[1] & 0x80000000u) | (Bits(produced_) & 0x7fffffffu);
        asm volatile("" : : : "memory");
        request_[3] = *output_;
        ::nfs::audio::AudioLibraryMutex::Enter();
        StreamCallbackRegistry::Append(owner_->callbackHandle, request_);
        return static_cast<unsigned>(::nfs::audio::AudioLibraryMutex::Leave());
    }
private:
    void* Wave() const { return reinterpret_cast<void*>(owner_->unk_28); }
    short* Output() const { return reinterpret_cast<short*>(*output_); }
    static void Read(void* wave, int cursor, int count, short* output) {
        GinsuSynthData::ReadPcmSamples(static_cast<GinsuSynthData*>(wave), cursor, count, output);
    }
    void Crossfade(short* tail) const {
        int length = owner_->crossfadeSamples;
        volatile float rampStep = static_cast<float>(One() / static_cast<long double>(length));
        float ramp = 0.0f;
        if (length > 0) {
            int done = 0;
            do {
                const int from = *SampleAddress(tail, done);
                const int to = *SampleAddress(scratch_, done);
                volatile float mixed = static_cast<float>(static_cast<long double>(to - from) * ramp + from);
                const short result = static_cast<short>(Round(mixed));
                long double next = static_cast<long double>(rampStep) + ramp;
                asm volatile("" : "+t"(next) : : "memory");
                *SampleAddress(tail, done) = result;
                asm volatile("" : : : "memory");
                length = owner_->crossfadeSamples;
                done = Add(done, 1);
                volatile float nextRounded = static_cast<float>(next);
                ramp = nextRounded;
            } while (done < length);
        }
    }
    volatile VoiceStreamWorkspace* owner_;
    volatile unsigned* output_;
    unsigned* request_;
    short* scratch_;
    float step_ = 0.0f;
    int boundary_ = 0;
    long double fraction_ = 0.0L;
    int count_ = 0;
    int advanced_ = 0;
    int produced_ = 0;
};
} // namespace

__attribute__((noipa, force_align_arg_pointer))
int VoiceStreamPlayback::StartIncoming(VoiceStreamWorkspace* owner, volatile unsigned* amount) {
    unsigned frameWords[0xa8 / 4];
    void* const frame = Opaque(frameWords);
    const StreamStart start(owner, amount, frame);
    if (!start.Ready()) return -1;
    start.ResetActive();
    start.SelectPosition();
    start.PrepareDescription();
    start.OpenAndPrime();
    return start.Status();
}
__attribute__((naked, noipa))
int NFS_THISCALL VoiceStreamPlayback::Start(VoiceStreamWorkspace*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&VoiceStreamPlayback::StartIncoming) : "memory");
}
__attribute__((noipa, force_align_arg_pointer))
unsigned VoiceStreamPlayback::FillIncoming(VoiceStreamWorkspace* owner, volatile unsigned* output) {
    // The native request at +0x2c ends exactly where the 256-short scratch
    // begins (+0x50); neither image is initialized beyond the native stores.
    unsigned frameWords[0x250 / 4];
    StreamFill fill(owner, output, Opaque(frameWords));
    fill.RefreshRamp();
    fill.LocateCrossing();
    fill.ReadHead();
    fill.ReadCrossing();
    fill.AdvanceRamp();
    return fill.Submit();
}
__attribute__((naked, noipa))
unsigned NFS_THISCALL VoiceStreamPlayback::Fill(VoiceStreamWorkspace*, short*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&VoiceStreamPlayback::FillIncoming) : "memory");
}
unsigned VoiceStreamPlayback::FillFromCallback(short* buffer, VoiceStreamWorkspace* owner) {
    return Fill(owner, buffer);
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004e8ca0, nfs::audio::VoiceStreamPlayback::Start);
NFS_DIAGNOSTIC_CODE(0x004e8ca0, nfs::audio::VoiceStreamPlayback::Start);
NFS_BIND_CODE(0x004e17f0, nfs::audio::VoiceStreamPlayback::Fill);
NFS_DIAGNOSTIC_CODE(0x004e17f0, nfs::audio::VoiceStreamPlayback::Fill);
NFS_BIND_CODE(0x004e8bd0, nfs::audio::VoiceStreamPlayback::FillFromCallback);
NFS_DIAGNOSTIC_CODE(0x004e8bd0, nfs::audio::VoiceStreamPlayback::FillFromCallback);
