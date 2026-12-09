#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/voices/voice_channel_adjustments.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/sound_settings_page.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/voices/voice_group_playback.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* ClampSize_8225bd(void*);
}

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* p, unsigned n) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p) + n);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
unsigned char* Record(int index) {
    auto* base = Global<unsigned char* volatile>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
    return reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(base) +
                                              static_cast<unsigned>(index) * 0x90u);
}
struct StartFrame {
    unsigned char query[0xcc];
    unsigned last;
    unsigned groupOffset;
    int handle;
    unsigned first;
    int cursor;
    int voices;
    unsigned scratch;
    int entry;
    int row;
};
static_assert(sizeof(StartFrame) == 0xf0);
static_assert(__builtin_offsetof(StartFrame, first) == 0xd8);

// ReadPair's three words remain below Acquire's five words until both calls
// finish. Its output cells occupy the same scratch layout used by later stages.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int Acquire(StartFrame* frame) {
    int row;
    asm volatile("mov %[frame],%%esi\n\t"
                 "lea 0xcc(%%esi),%%eax\n\tpush %%eax\n\t"
                 "lea 0xd8(%%esi),%%eax\n\tpush %%eax\n\t"
                 "pushl 0xe8(%%esi)\n\tcall %P[pair]\n\t"
                 "pushl 0xcc(%%esi)\n\tpushl 0xd8(%%esi)\n\t"
                 "lea 0xd4(%%esi),%%eax\n\tpush %%eax\n\tpush $0x65\n\t"
                 "pushl 0xe0(%%esi)\n\tcall %P[acquire]\n\tadd $32,%%esp"
                 : "=a"(row)
                 : [frame] "m"(frame), [pair] "i"(&SoundSettingsPage::ReadIndexRange),
                   [acquire] "i"(&VoiceDescriptionTable::AcquireGroup)
                 : "ecx", "edx", "esi", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return row;
}
struct GroupPreparation { unsigned char* group; bool single; };
// IndexOfLargest's pending two words cover the leader's initial publication
// and the request-count test. No callback is inserted into that interval.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
GroupPreparation PrepareLeader(StartFrame* frame, void* channel, void* request) {
    unsigned group, single;
    asm volatile("mov %[frame],%%esi\n\tmov %[request],%%ebx\n\t"
                 "mov %[channel],%%edi\n\tmov 0xd4(%%esi),%%eax\n\tmov %%eax,(%%edi)\n\t"
                 "movzbl 2(%%ebx),%%ecx\n\tpush %%ecx\n\tpushl 0xec(%%esi)\n\t"
                 "call %P[largest]\n\tmov %%al,0x42(%%edi)\n\t"
                 "mov 0xec(%%esi),%%eax\n\timul $0x90,%%eax,%%eax\n\t"
                 "mov %%eax,0xd0(%%esi)\n\tmov %[table],%%edx\n\tadd %%edx,%%eax\n\t"
                 "movl $-1,0x18(%%eax)\n\tmovl $0,0x14(%%eax)\n\t"
                 "movw (%%ebx),%%cx\n\tmovw %%cx,0x20(%%eax)\n\t"
                 "movb 3(%%ebx),%%cl\n\tmovb %%cl,0x22(%%eax)\n\t"
                 "movb 2(%%ebx),%%cl\n\tmovb %%cl,0x23(%%eax)\n\t"
                 "cmpb $1,2(%%ebx)\n\tsete %%dl\n\tmovzbl %%dl,%%edx\n\tadd $8,%%esp"
                 : "=a"(group), "=d"(single)
                 : [frame] "m"(frame), [request] "m"(request), [channel] "m"(channel),
                   [table] "m"(::nfs::audio::AudioLibraryVoiceTable()),
                   [largest] "i"(&VoiceDescriptionTable::LargestMemberPosition)
                 : "ebx", "ecx", "esi", "edi", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return {reinterpret_cast<unsigned char*>(group), single != 0};
}
// RecomputePitch's word remains pending while BeginPlayback receives seven
// more. Actual format/settings/slot cells are read only after the callback.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int Begin(StartFrame* frame, unsigned char* group, void* request,
          const volatile unsigned* incoming) {
    int result;
    asm volatile("mov %[frame],%%edi\n\tmov %[group],%%eax\n\t"
                 "mov %[request],%%ebx\n\tmov %[incoming],%%esi\n\t"
                 "pushl 0xec(%%edi)\n\tmovw $0,0x8a(%%eax)\n\tcall %P[pitch]\n\t"
                 "pushl 8(%%esi)\n\tmov 12(%%esi),%%eax\n\t"
                 "movzwl 0x16(%%eax),%%ecx\n\tpush %%ebx\n\tpush %%ecx\n\t"
                 "movzwl 0x14(%%eax),%%ecx\n\tmovzwl 0xe(%%eax),%%eax\n\t"
                 "push %%ecx\n\tpush %%eax\n\tpushl 0xec(%%edi)\n\tpushl (%%esi)\n\t"
                 "call %P[begin]\n\tadd $32,%%esp"
                 : "=a"(result)
                 : [frame] "m"(frame), [group] "m"(group), [request] "m"(request),
                   [incoming] "m"(incoming), [pitch] "i"(&VoiceDescriptionTable::RecomputePitch),
                   [begin] "i"(&VoiceGroupPlayback::StartSelectedVoice)
                 : "ebx", "ecx", "edx", "esi", "edi", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
class StartOperation final {
public:
    explicit StartOperation(const volatile unsigned* input) : input_(input) { frame_.cursor = 0; }
    int Run();
private:
    void* Format() const { return reinterpret_cast<void*>(input_[2]); }
    void* Settings() const { return reinterpret_cast<void*>(input_[3]); }
    void InitializeChannel();
    void ConfigureLeader(unsigned char* group, bool single);
    void ConfigureMembers(unsigned char* group);
    void ApplyPitchBias(unsigned char* group);
    void RollBack();
    const volatile unsigned* input_;
    StartFrame frame_;
    void* request_;
    void* channel_;
};
void StartOperation::InitializeChannel() {
    frame_.voices = Field<unsigned char>(request_, 2);
    frame_.query[3] = static_cast<unsigned char>(frame_.voices);
    void* const format = Format();
    channel_ = reinterpret_cast<void*>(static_cast<const volatile unsigned&>(StreamCallbackSlots()[input_[0]]));
    Field<unsigned short>(frame_.query, 0x18) = Field<unsigned short>(format, 8);
    const unsigned description = Field<unsigned>(request_, 0);
    frame_.cursor = 0;
    Field<int>(channel_, 4) = 0;
    Field<int>(channel_, 0x48) = 0;
    Field<int>(channel_, 0x4c) = 0;
    Field<int>(channel_, 0xc) = 0;
    Field<unsigned>(channel_, 0x60) = description;
    Field<int>(channel_, 8) = 0;
    Field<unsigned short>(channel_, 0x46) = 0;
    Field<unsigned short>(channel_, 0x44) = 0;
    for (unsigned i = 0; i < Field<unsigned char>(channel_, 0x62); ++i) {
        Field<unsigned>(channel_, 0x10 + i * 4) = 0;
        Field<unsigned short>(channel_, 0x34 + i * 2) = 0;
        Field<unsigned short>(channel_, 0x28 + i * 2) = 0;
        Field<unsigned>(channel_, 0x64 + i * 4) = Field<unsigned>(format, 0x18 + i * 4);
    }
}
void StartOperation::ConfigureLeader(unsigned char* group, bool single) {
    void* settings = Settings();
    if (single) Field<unsigned short>(group, 0x1c) = Field<unsigned short>(settings, 8);
    else { VoiceDescriptionTable::ApplyMemberWordRow(group); settings = Settings(); }
    Field<unsigned short>(group, 0x4c) = 0;
    const long double unit = *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloatOneOver127));
    Field<unsigned short>(group, 0x12) = 0xffff;
    void* const format = Format();
    Field<unsigned short>(group, 0x88) = Field<unsigned short>(format, 0);
    Field<unsigned short>(group, 0x8c) = Field<unsigned short>(settings, 0xc);
    Field<unsigned char>(group, 0x68) = Field<unsigned char>(settings, 1);
    Field<unsigned char>(group, 0x60) = Field<unsigned char>(settings, 5);
    const int curveLevel = Field<signed char>(settings, 5);
    *static_cast<volatile float*>(Field<float*>(group, 0x64)) = static_cast<float>(static_cast<long double>(curveLevel) * unit);
    const short pitch = Field<signed char>(format, 6);
    Field<unsigned char>(group, 0x26) = 0;
    Field<unsigned char>(group, 0x27) = 0;
    Field<unsigned>(group, 0x78) = 0;
    Field<unsigned>(group, 0x80) = 0;
    Field<unsigned short>(group, 0x86) = static_cast<unsigned short>(static_cast<unsigned>(pitch) * 100u);
    const int level = Field<signed char>(settings, 0);
    Field<float>(group, 0x38) = static_cast<float>(static_cast<long double>(level) * unit);
}
void StartOperation::ConfigureMembers(unsigned char* group) {
    unsigned channels = Field<unsigned char>(request_, 2);
    for (unsigned i = 0; i < channels; ++i) {
        const auto* const adjustments = VoiceChannelAdjustments::Base();
        const unsigned short bias = static_cast<unsigned short>(
            Field<unsigned short>(Format(), 0xc + i * 2) -
            VoiceChannelAdjustments::Read(adjustments, channels, i));
        const int index = Field<short>(group, 4 + i * 2);
        Field<unsigned short>(group, 0x50 + i * 2) = bias;
        auto* const member = Record(index);
        Field<unsigned short>(member, 0x24) = static_cast<unsigned short>(frame_.entry);
        Field<unsigned char>(member, 0x5f) = Field<unsigned char>(Settings(), 4);
        Field<unsigned char>(member, 0x2b) = Field<unsigned char>(Format(), 3);
        const unsigned levelBits = Field<unsigned>(group, 0x38);
        Field<float>(member, 0x30) = 0.0f;
        Field<unsigned>(member, 0x38) = levelBits;
        Field<unsigned>(member, 0x74) = 0;
        Field<unsigned char>(member, 0x5e) = 0;
        Field<unsigned char>(member, 0x5d) = 0;
        Field<unsigned>(member, 0x3c) = 0;
        Field<unsigned>(member, 0x70) = 0;
        Field<unsigned>(member, 0x7c) = 0;
        Field<unsigned char>(member, 0x5c) = 1;
        Field<unsigned>(member, 0x40) = 0x7f0000;
        Field<unsigned>(member, 0x44) = 0x7fffffff;
        const long double scale = *reinterpret_cast<const volatile float*>(NFS_ADDR(AudioVoiceLaneState().levelScale));
        const long double scaled = scale * Field<float>(member, 0x38);
        Field<unsigned short>(member, 0x1e) = 0;
        Field<float>(member, 0x48) = static_cast<float>(scaled);
        Field<unsigned char>(member, 0x4e) = static_cast<unsigned char>(i == 5);
        channels = Field<unsigned char>(request_, 2);
    }
    if (Field<unsigned char>(request_, 2) == 1)
        Field<unsigned short>(group, 0x1e) = Field<unsigned short>(Settings(), 0xa);
}
void StartOperation::ApplyPitchBias(unsigned char* group) {
    frame_.entry = 0;
    for (unsigned i = 0; frame_.entry < Field<unsigned char>(request_, 2); ++i, ++frame_.entry) {
        const int index = Field<short>(group, 4 + i * 2);
        const unsigned short bias = Field<unsigned short>(group, 0x50 + i * 2);
        auto* const member = Record(index);
        Field<unsigned short>(member, 0x1c) = static_cast<unsigned short>(Field<unsigned short>(member, 0x1c) + bias);
    }
}
void StartOperation::RollBack() {
    // Count was captured before any group callbacks; the record table is fresh
    // at each release, including after a callback replaces its entire storage.
    const int voices = frame_.voices;
    if (voices > 0) {
        unsigned offset = frame_.groupOffset + 4u;
        frame_.row = voices;
        do {
            const auto address = reinterpret_cast<unsigned>(Global<unsigned char* volatile>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()))) + offset;
            VoiceDescriptionTable::SettleGroupClaim(*reinterpret_cast<volatile short*>(address));
            offset += 2;
        } while (--frame_.row != 0);
    }
    Field<int>(channel_, 0) = __builtin_bit_cast(int, frame_.scratch);
}
int StartOperation::Run() {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) return -10;
    ClampSize_8225bd(Settings());
    request_ = reinterpret_cast<void*>(input_[1]);
    InitializeChannel();
    for (;;) {
        frame_.entry = VoiceGroupPlayback::SelectNextRoute(&frame_.cursor, frame_.query);
        if (frame_.entry == 0) break;
        frame_.row = Acquire(&frame_);
        if (frame_.row < 0) { Field<int>(channel_, 0) = -9; continue; }
        const auto prepared = PrepareLeader(&frame_, channel_, request_);
        ConfigureLeader(prepared.group, prepared.single);
        ConfigureMembers(prepared.group);
        ApplyPitchBias(prepared.group);
        const int started = Begin(&frame_, prepared.group, request_, input_);
        frame_.scratch = static_cast<unsigned>(started);
        if (started >= 0) break;
        RollBack();
    }
    return Field<int>(channel_, 0);
}
} // namespace
__attribute__((noipa)) int VoiceGroupPlayback::StartIncoming(const volatile unsigned* incoming) {
    StartOperation operation(incoming);
    return operation.Run();
}
__attribute__((naked)) int VoiceGroupPlayback::Start(int, void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[target]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [target] "i"(&VoiceGroupPlayback::StartIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x0081dbad, nfs::audio::VoiceGroupPlayback::Start);
NFS_DIAGNOSTIC_CODE(0x0081dbad, nfs::audio::VoiceGroupPlayback::Start);
