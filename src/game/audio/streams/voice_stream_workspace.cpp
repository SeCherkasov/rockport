#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/audio_resource_labels.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/voice_stream_workspace.h"
#include "game/audio/streams/voice_stream_playback.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
class WorkspaceConstruction {
public:
    WorkspaceConstruction(VoiceStreamWorkspace* owner,
                          volatile VoiceStreamWorkspace::Incoming* incoming)
        : owner_(owner), incoming_(incoming) {}

    void Initialize() const {
        owner_->table = VoiceWorkspaceDispatchAddress();
        owner_->callbackHandle = -1;
        owner_->resetPending = 0;
        owner_->unk_28 = 0;
    }
    bool PublishCountAndCheckPartition(unsigned extent) {
        const unsigned limit = incoming_->limit;
        count_ = ((limit - extent) >> 3) << 1;
        owner_->sampleCount = __builtin_bit_cast(int, count_);
        return __builtin_bit_cast(int, count_) >= 0x50;
    }
    void RegisterPartition(unsigned extent) const {
        // Native ECX holds the computed count, even if publishing +0x0C
        // aliases an incoming word. Sample the actual S4 only after that store.
        const unsigned count = count_;
        const unsigned buffer = incoming_->buffer;
        const unsigned split = buffer + count * 2u;
        const unsigned callbackStorage = buffer + count * 4u;
        owner_->bufferBegin = buffer;
        owner_->bufferSplit = split;
        owner_->callbackHandle = StreamCallbackRegistry::Register(
            reinterpret_cast<void*>(&VoiceStreamPlayback::FillFromCallback), nullptr,
            reinterpret_cast<int>(const_cast<VoiceStreamWorkspace*>(owner_)),
            reinterpret_cast<void*>(callbackStorage), __builtin_bit_cast(int, extent));
    }
private:
    volatile VoiceStreamWorkspace* owner_;
    volatile VoiceStreamWorkspace::Incoming* incoming_;
    unsigned count_ = 0;
};

class WorkspaceDestruction {
public:
    explicit WorkspaceDestruction(VoiceStreamWorkspace* owner) : owner_(owner) {}
    unsigned InstallDerivedTable() const {
        unsigned pending = owner_->resetPending;
        asm volatile("" : "+r"(pending) : : "memory");
        owner_->table = VoiceWorkspaceDispatchAddress();
        return pending;
    }
    void ResetActiveStream() const {
        ::nfs::audio::AudioLibraryMutex::Enter();
        StreamCallbackRegistry::Reset(owner_->callbackHandle);
        ::nfs::audio::AudioLibraryMutex::Leave();
        owner_->resetPending = 0;
    }
    void DropAndFinish() const {
        StreamCallbackRegistry::Drop(owner_->callbackHandle);
        owner_->table = NFS_AT(soundObjectBaseDispatch);
    }
private:
    volatile VoiceStreamWorkspace* owner_;
};
} // namespace

__attribute__((noipa, force_align_arg_pointer))
VoiceStreamWorkspace* VoiceStreamWorkspace::ConstructIncoming(
    VoiceStreamWorkspace* owner, volatile Incoming* incoming) {
    WorkspaceConstruction construction(owner, incoming);
    construction.Initialize();
    const unsigned extent = StreamCallbackRegistry::StorageBytes(8);
    if (construction.PublishCountAndCheckPartition(extent)) construction.RegisterPartition(extent);
    return owner;
}

__attribute__((naked, noipa))
VoiceStreamWorkspace* NFS_THISCALL VoiceStreamWorkspace::Construct(
    VoiceStreamWorkspace*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : "i"(&VoiceStreamWorkspace::ConstructIncoming) : "memory");
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL VoiceStreamWorkspace::Destroy(VoiceStreamWorkspace* owner) {
    const WorkspaceDestruction destruction(owner);
    const unsigned pending = destruction.InstallDerivedTable();
    if (pending != 0) destruction.ResetActiveStream();
    destruction.DropAndFinish();
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004e8be0, nfs::audio::VoiceStreamWorkspace::Construct);
NFS_DIAGNOSTIC_CODE(0x004e8be0, nfs::audio::VoiceStreamWorkspace::Construct);
NFS_BIND_CODE(0x004e8c50, nfs::audio::VoiceStreamWorkspace::Destroy);
NFS_DIAGNOSTIC_CODE(0x004e8c50, nfs::audio::VoiceStreamWorkspace::Destroy);
