#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/voices/voice_description_table.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void OpenChannel_823505(int index, int value);

namespace {
template<class T>
T Read(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template<class T>
T ReadGlobal(unsigned address) {
    return Read<T>(reinterpret_cast<const void*>(address), 0);
}

// These are distinct borrowed tables. No shared layout or ownership is implied.
unsigned char* Description(int index) {
    return reinterpret_cast<unsigned char*>(ReadGlobal<unsigned>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) +
                                             static_cast<unsigned>(index) * 0x90u);
}
unsigned char* BackingVoice(int index) {
    return reinterpret_cast<unsigned char*>(ReadGlobal<unsigned>(NFS_AT(bss_009C2014)) +
                                             static_cast<unsigned>(index) * 0x88u);
}

float ToSingle(float value) {
    volatile float rounded = value;
    return rounded;
}

// FISTP uses the running x87 control word, rather than a C truncation.
int RoundToInt(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

int RetunedPeriod(const void* record) {
    const int period = Read<unsigned short>(record, 0x20);
    const int rate = ReadGlobal<unsigned short>(NFS_ADDR(AudioSettingsState().page.format.rate));
    const int scale = Read<unsigned short>(record, 0x8e);
    const float value =
        ToSingle(static_cast<float>(period) *
                 *reinterpret_cast<const float*>(NFS_AT(sharedFloat16)) / rate * scale);
    return RoundToInt(value);
}

// PublishSlots has a void C++ declaration. Its physical EAX is forwarded by
// the original Reload protocol; this tail boundary does not invent a return
// value in C++ or an integer meaning for that register word.
__attribute__((naked))
int PublishReloadRaw(int) {
    asm volatile("jmp %P[target]" : : [target] "i"(&VoiceDescriptionTable::PublishSlots) : "memory");
}

void SilenceBackingLevels(unsigned char* array) {
    int slot = 0;
    while (slot < ReadGlobal<unsigned char>(NFS_AT(bss_009C1FD8))) {
        nfs::StoreWord(array, static_cast<unsigned>(slot) * 4u, 0u);
        ++slot;
    }
    nfs::StoreWord(array, 5u * 4u, 0x3f800000u);
}
}  // namespace

int VoiceDescriptionTable::RetuneMembers(int index) {
    auto* const record = Description(index);
    const int rounded = RetunedPeriod(record);
    int step = 0;
    while (step < Read<unsigned char>(record, 0x23)) {
        const int member = Read<short>(record, 4u + static_cast<unsigned>(step) * 2u);
        OpenChannel_823505(member, rounded);
        ++step;
    }
    return 0;
}

int VoiceDescriptionTable::ReloadBackingLevelsRaw(int index) {
    auto* const array = BackingVoice(index);
    auto* const record = Description(index);
    if (Read<unsigned char>(record, 0x4e) != 0) {
        SilenceBackingLevels(array);
    } else {
        nfs::CodeAt<void(unsigned, void*)>(0x0081fe64u)(
            Read<unsigned short>(record, 0x1c), array);
    }
    return PublishReloadRaw(index);
}

unsigned VoiceDescriptionTable::NotifyBackingVoiceRaw(int index, unsigned argument) {
    auto* const record = BackingVoice(index);
    using Hook = unsigned(unsigned held, unsigned argument);
    Hook* const hook = Read<Hook*>(record, 0x7c);
    if (hook == nullptr) return reinterpret_cast<unsigned>(record);
    return hook(Read<unsigned>(record, 0x64), argument);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x0081efb2, nfs::audio::VoiceDescriptionTable::RetuneMembers);
NFS_DIAGNOSTIC_CODE(0x0081efb2, nfs::audio::VoiceDescriptionTable::RetuneMembers);
NFS_BIND_CODE(0x0081f207, nfs::audio::VoiceDescriptionTable::ReloadBackingLevelsRaw);
NFS_DIAGNOSTIC_CODE(0x0081f207, nfs::audio::VoiceDescriptionTable::ReloadBackingLevelsRaw);
NFS_BIND_CODE(0x0081f314, nfs::audio::VoiceDescriptionTable::NotifyBackingVoiceRaw);
NFS_DIAGNOSTIC_CODE(0x0081f314, nfs::audio::VoiceDescriptionTable::NotifyBackingVoiceRaw);
