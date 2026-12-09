#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_group_playback.h"
#include "game/audio/banks/message_bank_layout.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int CheckSlot_823e53(int index);

namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

class PendingBankEvents final {
public:
    PendingBankEvents(void* object, int* frame) : object_(object), frame_(frame) {}
    bool Pop(int second, int third);
    void Dispatch();
private:
    void* const object_;
    int* const frame_;
};

bool PendingBankEvents::Pop(int second, int third) {
    if (At<signed char>(object_, 0x17) <= 0) {
        return false;
    }
    --At<signed char>(object_, 0x17);
    const int top = At<signed char>(object_, 0x17);
    frame_[0] = third;
    frame_[3] = second;
    frame_[1] = At<int>(object_, 0x34 + top * 4);
    frame_[2] = At<int>(object_, 0x44 + top * 4);
    return true;
}

void PendingBankEvents::Dispatch() {
    const int listeners = Global<signed char>(NFS_ADDR(AudioCallbackState().library.listenerCount));
    for (int i = 0; i < listeners; ++i) {
        reinterpret_cast<void (**)(int*)>(NFS_ADDR(AudioCallbackState().eventListeners))[i](frame_);
    }
}
}  // namespace

int VoiceGroupPlayback::PostBankEvent(int bank, int index, int argument) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }
    ::nfs::CodeAt<void(int)>(0x008225bdu)(argument);
    if (CheckSlot_823e53(bank) < 0) {
        return -8;
    }
    void* const cell =
        reinterpret_cast<void**>(Global<void*>(NFS_AT(bss_009C21F8)))[bank * 2];
    if (index < 0 || index >= static_cast<int>(At<unsigned short>(cell, 6))) {
        return -8;
    }
    void* const entry = MessageBankLayout::RelativeEntry(cell, index);
    return StartBankEntry(
        cell, static_cast<unsigned char*>(entry), reinterpret_cast<void*>(bank),
        reinterpret_cast<void*>(index), reinterpret_cast<unsigned char*>(argument));
}

void VoiceGroupPlayback::FlushPendingBankEvents(void* object, int second, int third) {
    // The same five-word scratch spans every pop and listener call. Only four
    // words are initialized, and listeners may modify them before the next call.
    int frame[5];
    PendingBankEvents events(object, frame);
    while (events.Pop(second, third)) {
        events.Dispatch();
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081f337, nfs::audio::VoiceGroupPlayback::PostBankEvent);
NFS_DIAGNOSTIC_CODE(0x0081f337, nfs::audio::VoiceGroupPlayback::PostBankEvent);
NFS_BIND_CODE(0x00822240, nfs::audio::VoiceGroupPlayback::FlushPendingBankEvents);
NFS_DIAGNOSTIC_CODE(0x00822240, nfs::audio::VoiceGroupPlayback::FlushPendingBankEvents);
