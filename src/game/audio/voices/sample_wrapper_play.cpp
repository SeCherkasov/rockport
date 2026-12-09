#include "game/audio/banks/message_bank_runtime.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/audio/voices/sample_wrapper_detail.h"
#include "platform/runtime_cleanup.h"
namespace nfs::audio {  int RegisterUnderMutex(void*); int NFS_THISCALL ReadHeldWord(void*); }
namespace nfs::audio {
using namespace sampledetail;
namespace {
int Roll(int spread) {
    using Random = int NFS_THISCALL(void*, int);
    return CodeAt<Random>(0x004aecf0)(NFS_OBJ(bss_00911FA8, .field_00), spread);
}
// The allocation size is already pending at the debug-name publication.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* AllocateVoice() {
    void* result;
    auto* name = reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EE560));
    const unsigned value = NFS_AT(sharedZeroSentinel);
    asm volatile("push $44\n\tmov %[value],%%eax\n\tmov %%eax,(%[name])\n\t"
                 "call %P[allocate]\n\tadd $4,%%esp"
       : "=&a"(result) : [value] "m"(value), [name] "r"(name), [allocate] "i"(&::nfs::audio::MessageBankRuntime::AllocateNodeLocked)
       : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
// Keep the attenuation live in ST1 through the accepted raw _ftol entry.
// Native 4C7AD8..AE2 pops that second value only after conversion returns.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int ConvertPitch(int headroom, const volatile int& pitch) {
    int result;
    const auto& scale = Global<const volatile float>(NFS_AT(rdata_00897670));
    asm volatile("fildl %[headroom]\n\tfmuls %[scale]\n\tfildl %[pitch]\n\t"
                 "fmul %%st(1),%%st\n\tcall %P[convert]\n\tfstp %%st(0)"
       : "=a"(result)
       : [headroom] "m"(headroom), [scale] "m"(scale), [pitch] "m"(pitch),
         [convert] "i"(&::nfs::math::TruncateX87ToInt64)
       : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
using VoiceConstructor = void* NFS_THISCALL(void*, int, int, int, int, int, int, int, int, int, int);
struct Construction {
    SampleWrapper* self;
    SampleSettings* settings;
    const volatile unsigned* scaled;
    int pitch;
    int pan;
    unsigned target;
    void* block;
    void* result;
    volatile bool owns;
};
static_assert(offsetof(Construction, target) == 20);
static_assert(offsetof(Construction, block) == 24);

// Native descriptor reads are interleaved with publication of the ten-word
// packet. Keep those reads and the signed remainder within this ABI kernel.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* ConstructVoice(Construction& frame) {
    void* answer;
    Construction* held = &frame;
    asm volatile("mov 4(%%esi),%%eax\n\tmov 20(%%eax),%%ecx\n\t"
      "mov (%%esi),%%eax\n\tmov 4(%%eax),%%edx\n\t"
      "push $0\n\tpush $25000\n\tpush %%ecx\n\t"
      "movzwl 6(%%edx),%%ecx\n\tpush $32767\n\tpush %%ecx\n\t"
      "movzwl 8(%%edx),%%ecx\n\tadd 16(%%esi),%%ecx\n\tadd $65536,%%ecx\n\t"
      "and $0x8000ffff,%%ecx\n\tjns 1f\n\tdec %%ecx\n\tor $0xffff0000,%%ecx\n\tinc %%ecx\n\t1:\n\tpush %%ecx\n\t"
      "mov 8(%%esi),%%eax\n\tmov (%%eax),%%ecx\n\tpush 12(%%esi)\n\tpush %%ecx\n\t"
      "movzbl (%%edx),%%ecx\n\tmovsbl 1(%%edx),%%edx\n\tpush %%ecx\n\tpush %%edx\n\t"
      "mov 24(%%esi),%%ecx\n\tcall *20(%%esi)"
      : "=&a"(answer), "+S"(held)
      :
      : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}
void Build(void* payload) {
    auto& frame = *static_cast<Construction*>(payload);
    if (frame.block != nullptr) frame.result = ConstructVoice(frame);
    frame.owns = false;
}
void Rollback(void* payload) {
    auto& frame = *static_cast<Construction*>(payload);
    if (frame.owns) RegisterUnderMutex(frame.block);
}
}

void SampleWrapper::RollVolume() {
    SampleDescriptor* const held = descriptor;
    const unsigned spread = At<unsigned short>(held, 0xa);
    int random = 0;
    if (spread != 0) random = Roll(static_cast<int>(At<unsigned short>(held, 0xa)));
    rolledVolume = Signed(static_cast<unsigned>(At<unsigned short>(held, 2)) - static_cast<unsigned>(random));
}
void SampleWrapper::RollPitch(SampleDescriptor* held, int testedSpread) {
    int random = 0;
    if (testedSpread != 0) {
        const int fresh = At<short>(held, 0xc);
        random = Roll(fresh < 0 ? -fresh : fresh);
    }
    rolledPitch = Signed(static_cast<unsigned>(At<unsigned short>(held, 4)) - static_cast<unsigned>(random));
}
void SampleWrapper::StartVoice(unsigned kind, SampleSettings* settings,
                              const volatile unsigned& scaled, int pitch, int pan) {
    // Each kind is tested afresh after the preceding constructor/count callback.
    if (At<signed char>(descriptor, 1) != static_cast<int>(kind)) return;
    constexpr unsigned addresses[] = {0x004ad8a0, 0x004adc30, 0x004adfc0};
    Construction frame{this, settings, &scaled, pitch, pan,
                       reinterpret_cast<unsigned>(CodeAt<VoiceConstructor>(addresses[kind])),
                       AllocateVoice(), nullptr, true};
    platform::RunWithRuntimeCleanup(Build, Rollback, &frame);
    At<void*>(this, 8 + kind * 4) = frame.result;
    if (frame.result != nullptr) state = ReadHeldWord(frame.result) < 3 ? 0 : 2;
}
void SampleWrapper::Play(volatile unsigned& settingsWord) {
    if (voice0 != nullptr || voice1 != nullptr || voice2 != nullptr) return;
    using Enroll = void NFS_THISCALL(void*, int);
    CodeAt<Enroll>(0x004c6d40)(this, At<signed char>(descriptor, 1));
    RollVolume();
    SampleSettings* const settings = reinterpret_cast<SampleSettings*>(settingsWord);
    const int volume = At<int>(settings, 4);
    const int gain = rolledVolume;
    const int scaled = Scale(volume, gain);
    SampleDescriptor* const pitchDescriptor = descriptor;
    const int testedSpread = At<short>(pitchDescriptor, 0xc);
    settingsWord = static_cast<unsigned>(scaled);
    RollPitch(pitchDescriptor, testedSpread);
    const int headroom = Signed(0x1000u - Word(settings, 8));
    const int pitch = ConvertPitch(headroom, rolledPitch);
    const int pan = At<int>(settings, 0xc);
    state = 0;
    StartVoice(0, settings, settingsWord, pitch, pan);
    StartVoice(1, settings, settingsWord, pitch, pan);
    StartVoice(2, settings, settingsWord, pitch, pan);
}
}
