#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/device/sound_effect_box.h"
#include "game/audio/memory/audio_record_arena.h"

namespace nfs::audio {
void ZeroFill_822050(void*, int);
int Unlink_822454(void*);
int Emit_81f294(void*, int);
namespace {
volatile SoundEffectBoxState& State(void* self) {
    return *static_cast<volatile SoundEffectBoxState*>(self);
}
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
using Word = unsigned __attribute__((may_alias));
}

__attribute__((noipa)) int SoundEffectBox::CreateIncoming(volatile unsigned* input) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    void* const object = AudioRecordArena::Allocate(0x2cu);
    ::nfs::audio::AudioLibraryMutex::Leave();
    ZeroFill_822050(object, 0x2c);
    if (object == nullptr) return -2;
    volatile SoundEffectBoxState& state = State(object);
    state.owner = Signed(input[1]);
    state.magic = 0x46584253u;
    for (unsigned index = 0; index != 6; ++index) state.gainBits[index] = 0x3f800000u;
    state.tag = Signed(input[0]);
    const unsigned answer = input[2];
    state.detached = 1;
    *reinterpret_cast<volatile Word*>(answer) = reinterpret_cast<unsigned>(object);
    return 0;
}

int NFS_THISCALL SoundEffectBox::Detach(void* self) {
    volatile SoundEffectBoxState& state = State(self);
    if (state.magic != 0x46584253u) return 0;
    if (state.detached == 0) state.handle = Unlink_822454(self);
    state.detached = 1;
    return 0;
}

__attribute__((noipa)) int SoundEffectBox::SetGainIncoming(void* self, volatile unsigned* input) {
    const unsigned initial = input[0];
    if (__builtin_bit_cast(float, initial) > 1.0f) input[0] = 0x3f800000u;
    const unsigned bounded = input[0];
    if (__builtin_bit_cast(float, bounded) < 0.0f) input[0] = 0;
    const unsigned bits = input[0];
    volatile SoundEffectBoxState& state = State(self);
    for (unsigned index = 0; index != 6; ++index) state.gainBits[index] = bits;
    Emit_81f294(self, -1);
    return 0;
}

void NFS_THISCALL SoundEffectBox::Destroy(void* self) {
    if (self == nullptr) return;
    if (State(self).magic != 0x46584253u) return;
    if (State(self).detached == 0) Detach(self);
    ZeroFill_822050(self, 0x2c);
    ::nfs::audio::AudioLibraryMutex::Enter();
    AudioRecordArena::Release(reinterpret_cast<unsigned>(self));
    ::nfs::audio::AudioLibraryMutex::Leave();
}

__attribute__((noipa)) int SoundEffectBox::SubmitIncoming(void* self, volatile unsigned* input) {
    if (State(self).detached == 0) Detach(self);
    void* const request = Pointer(input[0]);
    if (CodeAt<int(void*, void*)>(0x00822424u)(self, request) != 0) return -9;
    State(self).detached = 0;
    return 0;
}

__attribute__((noipa)) int SoundEffectBox::StartIncoming(void* self, volatile unsigned* input) {
    if (State(self).detached == 0) Detach(self);
    void* const request = Pointer(input[0]);
    const int reply = CodeAt<int(void*, void*)>(0x00822428u)(self, request);
    State(self).detached = 0;
    State(self).handle = reply;
    return 0;
}

int NFS_THISCALL SoundEffectBox::Release(void* self) {
    Destroy(self);
    return 0;
}
}  // namespace nfs::audio
