#include "game/audio/nis/nis_audio_cues.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "game/audio/streams/sound_stream_buffer.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::nis { void BuildTable(); }
namespace nfs::audio {
constinit NisAudioCueState detail::nisAudioCueState{};

void* Slot_6ff2d0(int index);
void* NFS_STDCALL Lookup_4aeaa0(unsigned key);
void NFS_THISCALL SetSFXBaseObject_4b8f80(
    void* owner, void* object, int kind, int subtype, int unused);

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}

// The request record and view are separate attachments. Reload the request
// pointer between publications: the record is allowed to alias the object.
class NisRequest final {
public:
    explicit NisRequest(SFXObj_NISStream* stream) : stream_(stream) {}
    void ClearActivity() const {
        Field<unsigned>(Attached(), 0x18) = 0;
        Field<unsigned>(Attached(), 0x1c) = 0;
        Field<unsigned>(stream_, 0x30) = 0;
    }
    void* ClearProgress() const {
        void* const record = Attached();
        Field<unsigned>(record, 0x14) = 0;
        return record;
    }
private:
    void* Attached() const { return Field<void*>(stream_, 0x0c); }
    SFXObj_NISStream* const stream_;
};

// These are shared publications consumed by the NIS update and completion
// callbacks. Keep their individual widths and ordering across calls.
class PlaybackHandshake final {
public:
    static void Initialize(SFXObj_NISStream* stream) {
        Field<unsigned char>(stream, 0x28) = 0;
        NisAudioCues().secondaryQueryRequested = 0;
        NisAudioCues().playbackReady = 0;
        NisAudioCues().secondaryQueryReady = 0;
        Field<unsigned char>(stream, 0x29) = 1;
    }
    static void Begin() {
        NisAudioCues().secondaryQueryReady = 0;
        NisAudioCues().playbackReady = 1;
        NFS_OBJ(data_008EFD78) = 0;
        NFS_OBJ(data_008EFD7C) = 0;
    }
    static void Finish() {
        NFS_OBJ(data_008EFD7C) = ~0u;
        NFS_OBJ(data_008EFD78) = ~0u;
    }
    static unsigned PublishDuration(unsigned duration) {
        NFS_OBJ(data_008EFD7C) = duration;
        return duration;
    }
};

SoundStreamBuffer* PlaybackBuffer() {
    void* const context = Slot_6ff2d0(0);
    void* const channel = Field<void*>(context, 0x2c);
    return reinterpret_cast<SoundStreamBuffer*>(
        reinterpret_cast<unsigned>(channel) + 4u);
}

// Raw initialization can arrive on a native stack. Its callback result is
// passed through by the short entry below, rather than invented by a void API.
__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL PrepareInitialization(SFXObj_NISStream* stream) {
    void* const view = Field<void*>(stream, 0x10);
    if (view != nullptr) {
        Field<unsigned>(view, 0x3c) = 1;
    }
    nfs::nis::BuildTable();
    PlaybackHandshake::Initialize(stream);
    return NFS_OBJ(bss_00911FA8, .field_00);
}
}  // namespace

__attribute__((naked)) unsigned NFS_THISCALL
SFXObj_NISStream::Initialize(SFXObj_NISStream*) {
    asm volatile(
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "mov %%ecx,%%esi\n\txor %%ebx,%%ebx\n\tcall %P0\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $5\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%eax,%%ecx\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P1\n\t.cfi_adjust_cfa_offset -16\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        :: "i"(&PrepareInitialization), "i"(&SetSFXBaseObject_4b8f80));
    __builtin_unreachable();
}

__attribute__((force_align_arg_pointer))
void* NFS_THISCALL SFXObj_NISStream::FinishRequest(SFXObj_NISStream* stream) {
    NisRequest(stream).ClearActivity();
    // Native fetches the audio owner before publishing the invalid progress.
    // The accepted packed-key lookup ignores its incoming ECX.
    void* const owner = NFS_OBJ(bss_00911FA8, .field_00);
    (void)owner;
    PlaybackHandshake::Finish();
    void* const request = Lookup_4aeaa0(0x40010010u);
    if (request != nullptr) {
        volatile unsigned& flags = Field<unsigned>(request, 0x114);
        flags = flags & ~0x200u;
    }
    return request;
}

void* NFS_THISCALL
SFXObj_NISStream::ClearAttachedProgress(SFXObj_NISStream* stream) {
    return NisRequest(stream).ClearProgress();
}

__attribute__((force_align_arg_pointer))
int SFXObj_NISStream::StopPlayback() {
    return PlaybackBuffer()->Stop();
}

__attribute__((force_align_arg_pointer))
unsigned SFXObj_NISStream::BeginPlayback() {
    PlaybackHandshake::Begin();
    const unsigned duration = PlaybackBuffer()->TimeRemaining();
    return PlaybackHandshake::PublishDuration(duration);
}

// Only the low argument byte is consumed. Inactive preserves upper EAX and
// ECX; active forwards the context lookup's EAX and leaves ECX zero.
__attribute__((naked)) unsigned NFS_STDCALL
SFXObj_NISStream::PrepareChannel(unsigned char) {
    asm volatile(
        "mov 4(%%esp),%%al\n\ttest %%al,%%al\n\tjz 1f\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t1: ret $4"
        :: "i"(&Slot_6ff2d0));
    __builtin_unreachable();
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e0790, nfs::audio::SFXObj_NISStream::Initialize);
NFS_DIAGNOSTIC_CODE(0x004e0790, nfs::audio::SFXObj_NISStream::Initialize);
NFS_BIND_CODE(0x004e07e0, nfs::audio::SFXObj_NISStream::StopPlayback);
NFS_DIAGNOSTIC_CODE(0x004e07e0, nfs::audio::SFXObj_NISStream::StopPlayback);
NFS_BIND_CODE(0x004e0800, nfs::audio::SFXObj_NISStream::FinishRequest);
NFS_DIAGNOSTIC_CODE(0x004e0800, nfs::audio::SFXObj_NISStream::FinishRequest);
NFS_BIND_CODE(0x004e0990, nfs::audio::SFXObj_NISStream::PrepareChannel);
NFS_DIAGNOSTIC_CODE(0x004e0990, nfs::audio::SFXObj_NISStream::PrepareChannel);
NFS_BIND_CODE(0x004e09b0, nfs::audio::SFXObj_NISStream::BeginPlayback);
NFS_DIAGNOSTIC_CODE(0x004e09b0, nfs::audio::SFXObj_NISStream::BeginPlayback);
NFS_BIND_CODE(0x004e0ad0, nfs::audio::SFXObj_NISStream::ClearAttachedProgress);
NFS_DIAGNOSTIC_CODE(0x004e0ad0, nfs::audio::SFXObj_NISStream::ClearAttachedProgress);
