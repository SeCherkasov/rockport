#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/speech_speechsampledata.h"

#include "game/audio/speech/speech_cache_owner.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {

template <class T>
const volatile T& RecordField(const void* record, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(record) + offset);
}

}  // namespace

Speech_SpeechSampleData* Speech_SpeechSampleData::Create(
    const void* record, unsigned owner, unsigned flag) {
    // Only the low flag byte controls the trailing payload allocation.
    const unsigned extra = (flag & 0xffu) != 0
        ? RecordField<unsigned>(record, 0x8) : 0u;
    auto* const block = static_cast<Speech_SpeechSampleData*>(Alloc_709f00(
        &::nfs::audio::SharedSpeechCache(),
        static_cast<int>(extra + 0x40u), owner));
    if (block == nullptr) return nullptr;
    return block->Initialize(record, static_cast<unsigned char>(flag));
}

Speech_SpeechSampleData* Speech_SpeechSampleData::Initialize(
    const void* record, unsigned char flag) {
    auto* const sample = static_cast<volatile Speech_SpeechSampleData*>(this);
    sample->field_0 = RecordField<unsigned>(record, 0x8);
    sample->field_4 = 0;
    sample->field_8 = 0;
    sample->field_c = RecordField<unsigned>(record, 0x14);
    sample->field_10 = RecordField<unsigned short>(record, 0xc);
    sample->field_14 = 0xffffffffu;
    sample->field_18 = 1;
    sample->field_19 = flag;
    sample->field_1c = *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWorldClockTicks));
    sample->field_20 = 0;
    sample->field_24 = 0;
    sample->field_28 = 0;
    return this;
}

void Speech_SpeechSampleData::PrepareForCache() {
    auto* const sample = static_cast<volatile Speech_SpeechSampleData*>(this);
    sample->field_19 = 0;
    sample->field_4 = 1;
    sample->field_1c = *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWorldClockTicks));
    sample->field_24 = 0;
    sample->field_18 = 0;
}

// Ordinary functions retain the native cdecl/thiscall address boundaries.
void* Speech_SpeechSampleData_Construct(void* record, int owner, int flag) {
    return Speech_SpeechSampleData::Create(
        record, static_cast<unsigned>(owner), static_cast<unsigned>(flag));
}

void* NFS_THISCALL Speech_SpeechSampleData_SpeechSampleData(
    void* self, const void* record, unsigned char flag) {
    return static_cast<Speech_SpeechSampleData*>(self)->Initialize(record, flag);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b1bc0, nfs::audio::Speech_SpeechSampleData_Construct);
NFS_DIAGNOSTIC_CODE(0x004b1bc0, nfs::audio::Speech_SpeechSampleData_Construct);
NFS_BIND_CODE(0x004ab000, nfs::audio::Speech_SpeechSampleData_SpeechSampleData);
NFS_DIAGNOSTIC_CODE(0x004ab000, nfs::audio::Speech_SpeechSampleData_SpeechSampleData);
