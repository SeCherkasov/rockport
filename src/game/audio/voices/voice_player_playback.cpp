#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/voices/voice_player_playback.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/mixer/audio_channel_levels.h"
#include "game/audio/voices/voice_description_table.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int ResetSlots_823739(const void*);
void SetSlot_822ecf(int, int, float);
namespace {
template<class T> volatile T& Field(void* p, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(p) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
unsigned PlayerBase() { return Global<volatile unsigned>(NFS_AT(bss_009C2014)); }
unsigned VoiceBase() { return Global<volatile unsigned>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())); }
using Handler = void(void*, unsigned);
using Layout = void(void*, void*);

// The layout callback receives this entire native 0x6c-byte scratch span.
// The member runs share its header, tail and saved record offset; unwritten
// bytes remain unwritten, and indexed copies use the original raw offsets.
struct PlaybackLayout {
    unsigned short bank;
    unsigned short voice;
    unsigned char channels;
    unsigned char flag;
    unsigned char extra;
    unsigned char unk07;
    unsigned first;
    unsigned second;
    unsigned source;
    unsigned levels[6];
    unsigned places[6];
    unsigned rates[6];
    unsigned unk5c[3];
    unsigned recordOffset;
};
static_assert(sizeof(PlaybackLayout) == 0x6c);
static_assert(__builtin_offsetof(PlaybackLayout, places) == 0x2c);
static_assert(__builtin_offsetof(PlaybackLayout, recordOffset) == 0x68);

// Layout's pending two words survive Retune's third word and the publication
// into the actual first-value cell. Both calls use their accepted cdecl ABI.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void LayoutAndRetune(PlaybackLayout* layout, void* body, volatile unsigned* input,
                     Layout* apply) {
    asm volatile("mov %[input],%%esi\n\tmov %[layout],%%eax\n\t"
                 "push %%eax\n\tpushl %[body]\n\tcall *%[apply]\n\t"
                 "pushl (%%esi)\n\tcall %P[retune]\n\t"
                 "movl $0,4(%%esi)\n\tadd $12,%%esp"
                 : : [input] "m"(input), [layout] "m"(layout), [body] "m"(body),
                     [apply] "m"(apply), [retune] "i"(&VoiceDescriptionTable::RetuneMembers)
                 : "eax", "ecx", "edx", "esi", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
// Capture the fresh count before incrementing either actual incoming cell.
// Reload's pending word remains in place through both publications and test.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool ReloadNext(volatile unsigned* input, void* voice) {
    unsigned again;
    asm volatile("mov %[input],%%esi\n\tmov %[voice],%%edi\n\t"
                 "mov 44(%%esi),%%eax\n\tmovswl (%%eax),%%eax\n\tpush %%eax\n\t"
                 "call %P[reload]\n\tmovzbl 0x23(%%edi),%%edx\n\t"
                 "incl 4(%%esi)\n\taddl $2,44(%%esi)\n\t"
                 "cmp %%edx,4(%%esi)\n\tsetl %%al\n\tmovzbl %%al,%%eax\n\tadd $4,%%esp"
                 : "=a"(again)
                 : [input] "m"(input), [voice] "m"(voice), [reload] "i"(&VoiceDescriptionTable::ReloadBackingLevelsRaw)
                 : "ecx", "edx", "esi", "edi", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return again != 0;
}
// A handler is captured before its value. Its context is then read after the
// value's PUSH, including when the source aliases that pending stack word.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void Dispatch(void* player, Handler* handler, const volatile unsigned* value,
              unsigned contextOffset) {
    asm volatile("mov %[player],%%ebx\n\tmov %[handler],%%edi\n\t"
                 "mov %[value],%%esi\n\tmov %[offset],%%ecx\n\t"
                 "pushl (%%esi)\n\tpushl (%%ebx,%%ecx)\n\tcall *%%edi\n\tadd $8,%%esp"
                 : : [player] "m"(player), [handler] "m"(handler), [value] "m"(value),
                     [offset] "m"(contextOffset)
                 : "eax", "ebx", "ecx", "edx", "esi", "edi", "cc", "memory", "st",
                   "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
// The wide curve product is rounded directly into SetSlot's pending float.
// The voice argument is fetched from the original incoming cell afterwards.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void MixChannel(void* voice, unsigned channel, volatile unsigned* input) {
    asm volatile("mov %[voice],%%ebx\n\tmov %[channel],%%edi\n\tmov %[input],%%esi\n\t"
                 "mov 0x64(%%ebx),%%eax\n\tflds (%%eax,%%edi,4)\n\tpush %%eax\n\t"
                 "fmuls 0x48(%%ebx)\n\tfstps (%%esp)\n\tpush %%edi\n\tpushl (%%esi)\n\t"
                 "call %P[mix]\n\tadd $12,%%esp"
                 : : [voice] "m"(voice), [channel] "m"(channel), [input] "m"(input),
                     [mix] "i"(&SetSlot_822ecf)
                 : "eax", "ebx", "ecx", "edx", "esi", "edi", "cc", "memory", "st",
                   "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
class StartOperation final {
public:
    explicit StartOperation(volatile unsigned* input) : input_(input) {}
    int Run();
private:
    void PreparePlayer();
    void CopyChannels();
    void ReloadMembers();
    void ConfigureHandlers();
    volatile unsigned* input_;
    PlaybackLayout layout_;
    void* player_;
    void* voice_;
    void* body_;
};
void StartOperation::PreparePlayer() {
    const unsigned index = input_[0];
    // Native captures the voice-table base before the player-table read.
    const unsigned voices = VoiceBase();
    player_ = reinterpret_cast<void*>(PlayerBase() + index * 0x88u);
    body_ = reinterpret_cast<void*>(reinterpret_cast<unsigned>(player_) + 0x18u);
    Field<void*>(player_, 0x50) = body_;
    Field<void*>(player_, 0x54) = body_;
    Field<void*>(player_, 0x58) = body_;
    Field<void*>(player_, 0x5c) = body_;
    Field<void*>(player_, 0x60) = body_;
    Field<void*>(player_, 0x64) = body_;
    Field<void*>(player_, 0x68) = body_;
    Field<unsigned>(&layout_, 0x68) = index * 0x90u;
    voice_ = reinterpret_cast<void*>(voices + index * 0x90u);
    Field<unsigned>(player_, 0x84) = 0;
    Field<unsigned short>(&layout_, 2) = static_cast<unsigned short>(index);
    Field<unsigned char>(&layout_, 5) = Field<unsigned char>(voice_, 0x22);
    Field<unsigned char>(&layout_, 4) = Field<unsigned char>(voice_, 0x23);
    Field<unsigned char>(&layout_, 6) = static_cast<unsigned char>(input_[11]);
    Field<unsigned short>(&layout_, 0) = Field<unsigned short>(voice_, 0x20);
    Field<unsigned>(&layout_, 8) = input_[1];
    Field<unsigned>(&layout_, 0xc) = input_[2];
    Field<unsigned>(&layout_, 0x10) = Field<unsigned>(voice_, 0x14);
    Field<unsigned>(player_, 0x78) = reinterpret_cast<unsigned>(&AudioChannelLevels::SetGroup);
    Field<unsigned>(player_, 0x7c) = CodeAddress(0x00823654u);
    Field<unsigned>(player_, 0x70) = CodeAddress(0x008235d9u);
    Field<unsigned>(player_, 0x80) = CodeAddress(0x00823681u);
    Field<unsigned>(player_, 0x6c) = reinterpret_cast<unsigned>(&MixerLifecycle::FlushRecords);
    Field<unsigned>(player_, 0x74) = CodeAddress(0x00823587u);
}
void StartOperation::CopyChannels() {
    if (Field<unsigned char>(voice_, 0x23) == 0) return;
    const unsigned places = reinterpret_cast<unsigned>(&layout_) + 0x2cu;
    input_[11] = input_[8] - places;
    input_[1] = input_[7] - places;
    input_[2] = input_[9] - places;
    for (unsigned i = 0;;) {
        const unsigned delta = i * 4u;
        Field<unsigned>(&layout_, 0x2c + delta) =
            *reinterpret_cast<volatile unsigned*>(places + input_[11] + delta);
        Field<unsigned>(&layout_, 0x14 + delta) =
            *reinterpret_cast<volatile unsigned*>(places + input_[1] + delta);
        Field<unsigned>(&layout_, 0x44 + delta) =
            *reinterpret_cast<volatile unsigned*>(places + input_[2] + delta);
        const unsigned count = Field<unsigned char>(voice_, 0x23);
        if (++i >= count) break;
    }
}
void StartOperation::ReloadMembers() {
    if (Field<unsigned char>(voice_, 0x23) != 0) {
        input_[11] = reinterpret_cast<unsigned>(voice_) + 4u;
        while (ReloadNext(input_, voice_)) {}
    }
}
void StartOperation::ConfigureHandlers() {
    Handler* handler = Field<Handler*>(player_, 0x78);
    if (handler != nullptr) Dispatch(player_, handler, input_ + 5, 0x60);
    handler = Field<Handler*>(player_, 0x7c);
    if (handler != nullptr) Dispatch(player_, handler, input_ + 6, 0x60);
    handler = Field<Handler*>(player_, 0x70);
    if (handler != nullptr) {
        const unsigned base = VoiceBase();
        const unsigned offset = Field<unsigned>(&layout_, 0x68);
        const unsigned value = *reinterpret_cast<volatile unsigned short*>(base + offset + 0x6eu);
        Dispatch(player_, handler, &value, 0x5c);
    }
}
int StartOperation::Run() {
    PreparePlayer();
    CopyChannels();
    LayoutAndRetune(&layout_, body_, input_, ::nfs::CodeAt<Layout>(0x00823691u));
    ReloadMembers();
    ConfigureHandlers();
    const int opened = ResetSlots_823739(body_);
    if (opened < 0) return opened;
    for (int i = 0; i < Global<volatile int>(NFS_ADDR(AudioVoiceLaneState().channelCount)); ++i)
        MixChannel(voice_, static_cast<unsigned>(i), input_);
    return 0;
}
} // namespace
__attribute__((noipa)) int VoicePlayerPlayback::StartIncoming(volatile unsigned* incoming) {
    StartOperation operation(incoming);
    return operation.Run();
}
__attribute__((noipa)) int VoicePlayerPlayback::NotifyIncoming(const volatile unsigned* incoming) {
    const unsigned index = incoming[0];
    void* const player = reinterpret_cast<void*>(PlayerBase() + index * 0x88u);
    Handler* const handler = Field<Handler*>(player, 0x70);
    if (handler != nullptr) Dispatch(player, handler, incoming + 1, 0x5c);
    return 0;
}
__attribute__((naked)) int VoicePlayerPlayback::Start(int, unsigned, unsigned, unsigned,
        unsigned, unsigned, unsigned, const void*, const void*, const void*, unsigned, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[target]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [target] "i"(&VoicePlayerPlayback::StartIncoming) : "memory");
}
__attribute__((naked)) int VoicePlayerPlayback::Notify(int, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[target]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [target] "i"(&VoicePlayerPlayback::NotifyIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x0081f026, nfs::audio::VoicePlayerPlayback::Start);
NFS_DIAGNOSTIC_CODE(0x0081f026, nfs::audio::VoicePlayerPlayback::Start);
NFS_BIND_CODE(0x0081f1e2, nfs::audio::VoicePlayerPlayback::Notify);
NFS_DIAGNOSTIC_CODE(0x0081f1e2, nfs::audio::VoicePlayerPlayback::Notify);
