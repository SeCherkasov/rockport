#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/voices/sample_wrapper_detail.h"
namespace nfs::audio { int NFS_THISCALL Guarded_83179c(void*, void*); }
namespace nfs::audio {
using namespace sampledetail;
void SampleWrapper::PublishVoice(unsigned slot, void* voice, volatile unsigned& settingsWord,
                                 int scaled, int pitch, volatile unsigned& count,
                                 const void* initialSettings) {
    if (voice == nullptr) return;
    const unsigned ownPan = At<unsigned short>(descriptor, 8);
    const void* settings = slot == 0xc ? initialSettings : reinterpret_cast<void*>(settingsWord);
    const int pan = Signed(Word(settings, 0xc));
    At<int>(voice, 0x14) = Clamp(Pan(ownPan, pan), 0x10000);
    At<int>(reinterpret_cast<void*>(Word(this, slot)), 0xc) = Clamp(scaled, 0x7fff);
    void* const pitchVoice = reinterpret_cast<void*>(Word(this, slot));
    // The first native stage captures the incoming settings word before this
    // pitch store; later stages capture it after the store. The word may alias.
    if (slot == 0xc) settings = reinterpret_cast<void*>(settingsWord);
    At<int>(pitchVoice, 0x10) = Clamp(pitch, 0x2000);
    if (slot != 0xc) settings = reinterpret_cast<void*>(settingsWord);
    const int extra = Signed(Word(settings, 0x14));
    At<int>(reinterpret_cast<void*>(Word(this, slot)), 0x20) = Clamp(extra, 0x7fff);
    voice = reinterpret_cast<void*>(Word(this, slot));
    void* holder = reinterpret_cast<void*>(Word(voice));
    if (holder != nullptr) Guarded_83179c(holder, static_cast<unsigned char*>(voice) + 4);
    voice = reinterpret_cast<void*>(Word(this, slot));
    holder = reinterpret_cast<void*>(Word(voice));
    count = 0;
    if (holder != nullptr) {
        using Count = unsigned NFS_THISCALL(void*, volatile unsigned*);
        MessageBankNodeLists::ReadReferenceCount(holder, &count);
        if (Signed(count) > 1) return;
    }
    Destroy();
}
void SampleWrapper::Update(volatile unsigned& settingsWord) {
    void* const settings = reinterpret_cast<void*>(settingsWord);
    void* const first = voice1;
    const int pitch = rolledPitch;
    const int volume = rolledVolume;
    const int multiplier = At<int>(settings, 4);
    const int scaled = Scale(volume, multiplier);
    volatile unsigned count;
    PublishVoice(0xc, first, settingsWord, scaled, pitch, count, settings);
    PublishVoice(8, voice0, settingsWord, scaled, pitch, count, nullptr);
    // The last Count destination is the original incoming parameter itself.
    PublishVoice(0x10, voice2, settingsWord, scaled, pitch, settingsWord, nullptr);
}
}
