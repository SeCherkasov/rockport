#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_description_table.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int ValidateHandle_81f7cb(int handle);
void SetSlot_822ecf(int row, int column, float value);

namespace {
template<class T>
T Read(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

unsigned char* Description(int index) {
    const unsigned table = Read<unsigned>(
        reinterpret_cast<const void*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())), 0);
    return reinterpret_cast<unsigned char*>(table + static_cast<unsigned>(index) * 0x90u);
}

float ToSingle(float value) {
    volatile float rounded = value;
    return rounded;
}

void WriteGroupSlot(unsigned char* record, int slot, int count) {
    // Keep the existing m32 rounding inside this whole member walk. This
    // stage accepts only a borrowed row and integers, with no new FP handoff.
    const float level = ToSingle(static_cast<float>(count) *
        *reinterpret_cast<const float*>(NFS_AT(earlySharedFloatOneOver127)));
    const unsigned bits = __builtin_bit_cast(unsigned, level);
    const unsigned char* member = record + 4;
    int step = 0;
    do {
        const int owner = Read<short>(member, 0);
        auto* const table = reinterpret_cast<unsigned char*>(Read<unsigned>(Description(owner), 0x64));
        nfs::StoreWord(table, static_cast<unsigned>(slot) * 4u, bits);
        VoiceDescriptionTable::PushScaledSlot(owner, slot);
        ++step;
        member += 2;
    } while (step < Read<unsigned char>(record, 0x23));
}
}  // namespace

int VoiceDescriptionTable::SetGroupSlotLevel(int handle, int slot, int count) {
    if (Read<unsigned char>(reinterpret_cast<const void*>(NFS_ADDR(AudioCallbackState().library.ready)), 0) == 0)
        return -10;
    const int group = ValidateHandle_81f7cb(handle);
    if (group < 0) return group;
    int cursor = -1;
    while (NextInGroup(group, &cursor) != 0) {
        auto* const record = Description(cursor);
        if (Read<unsigned char>(record, 0x23) != 0)
            WriteGroupSlot(record, slot, count);
    }
    return group;
}

int VoiceDescriptionTable::PushScaledSlot(int index, int slot) {
    auto* const record = Description(index);
    const auto* const array = reinterpret_cast<const float*>(Read<unsigned>(record, 0x64));
    const float value = array[slot] * *reinterpret_cast<const float*>(record + 0x48);
    SetSlot_822ecf(index, slot, value);
    return 0;
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x0081e318, nfs::audio::VoiceDescriptionTable::SetGroupSlotLevel);
NFS_DIAGNOSTIC_CODE(0x0081e318, nfs::audio::VoiceDescriptionTable::SetGroupSlotLevel);
NFS_BIND_CODE(0x0081f264, nfs::audio::VoiceDescriptionTable::PushScaledSlot);
NFS_DIAGNOSTIC_CODE(0x0081f264, nfs::audio::VoiceDescriptionTable::PushScaledSlot);
