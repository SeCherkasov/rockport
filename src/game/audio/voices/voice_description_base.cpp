#include "game/audio/voices/voice_description.h"
#include "game/audio/streams/streaming_voice.h"
#include "game/audio/voices/voice_bank.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {

// 0x0082CFE0. The shared initializer precedes the derived table/header work.
// Preserve the original table literal and the original field store sequence.
VoiceDescription* NFS_THISCALL VoiceDescription::InitializeBase(void* receiver) {
    auto* const voice = static_cast<VoiceDescription*>(receiver);
    voice->position = 0x7fu;
    voice->level = 0x7fu;
    voice->table = NFS_AT(rdata_008C60B0);
    voice->handle = 0;
    voice->unk08 = 0;
    voice->configuration = 0;
    voice->enabled = 1;
    voice->unk1c = 0;
    voice->channels = nullptr;
    voice->descriptionHeader = nullptr;
    voice->unk68 = 0;
    voice->unk64 = 0;
    voice->changed = 1;
    voice->unk5c = 0xffffffffu;
    return voice;
}

void VoiceDescription::RestoreBaseDispatch(volatile unsigned& dispatch) {
    dispatch = NFS_AT(rdata_008C60B0);
}

// 0x82D530 tests the deletion flag before writing the base table.
__attribute__((naked, noipa))
VoiceDescription* NFS_THISCALL VoiceDescription::DeleteBase(VoiceDescription*, unsigned) {
    NFS_DELETE_AFTER_FRAMED_BASE_DISPATCH_KEEP_ECX(
        NFS_AT(rdata_008C60B0), &memory::runtime::ReleaseUnspecified);
}

// 0x0082D030. The native shared query borrows only the established +60 prefix;
// the channels block itself remains opaque apart from its unsigned WORD +4.
unsigned NFS_THISCALL VoiceDescription::ChannelCount(const void* receiver) {
    const void* block;
    __builtin_memcpy(&block, static_cast<const unsigned char*>(receiver) +
                              offsetof(VoiceDescription, channels), sizeof block);
    if (block == nullptr) {
        return 0;
    }
    unsigned short count;
    __builtin_memcpy(&count, static_cast<const unsigned char*>(block) + 0x04,
                     sizeof count);
    return count;
}

namespace {
// VoiceBank and StreamingVoice run the VoiceDescription constructor before
// replacing the table. The shared slots read this prefix, including fields
// whose derived owners assign a different meaning to the same four bytes.
template <class Word, std::size_t Offset>
Word ReadVoicePrefixWord(const VoiceDescription* voice) {
    static_assert(sizeof(Word) == 4);
    Word value;
    __builtin_memcpy(&value, reinterpret_cast<const unsigned char*>(voice) + Offset,
                     sizeof value);
    return value;
}
}  // namespace

__attribute__((noipa))
unsigned NFS_THISCALL ReadVoiceWord58(const VoiceDescription* voice) {
    static_assert(offsetof(VoiceDescription, unk58) == 0x58);
    return ReadVoicePrefixWord<unsigned, offsetof(VoiceDescription, unk58)>(voice);
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadVoiceLevel(const VoiceDescription* voice) {
    static_assert(offsetof(VoiceDescription, level) == 0x14);
    return ReadVoicePrefixWord<unsigned, offsetof(VoiceDescription, level)>(voice);
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadVoicePosition(const VoiceDescription* voice) {
    static_assert(offsetof(VoiceDescription, position) == 0x10);
    return ReadVoicePrefixWord<unsigned, offsetof(VoiceDescription, position)>(voice);
}

__attribute__((noipa))
int NFS_THISCALL ReadVoiceHandle(const VoiceDescription* voice) {
    static_assert(offsetof(VoiceDescription, handle) == 0x4);
    return ReadVoicePrefixWord<int, offsetof(VoiceDescription, handle)>(voice);
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadVoiceDescriptionWord(const VoiceDescription* voice) {
    static_assert(offsetof(VoiceDescription, descriptionHeader) == 0x24);
    return ReadVoicePrefixWord<unsigned, offsetof(VoiceDescription, descriptionHeader)>(voice);
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadVoiceWord64(const VoiceDescription* voice) {
    static_assert(offsetof(VoiceDescription, unk64) == 0x64);
    return ReadVoicePrefixWord<unsigned, offsetof(VoiceDescription, unk64)>(voice);
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadBaseVoiceLevel(const VoiceDescription* voice) {
    static_assert(offsetof(VoiceDescription, level) == 0x14);
    return voice->level;
}
void NFS_THISCALL MarkVoiceDescriptionChanged(VoiceDescription* voice) {
    constexpr auto offset = offsetof(VoiceDescription, changed);
    static_assert(offset == 0x20);
    static_assert(offsetof(VoiceBank, changed) == offset);
    static_assert(offsetof(StreamingVoice, changed) == offset);
    // These three native layouts share the changed word without C++ inheritance.
    using SharedVoiceWord = unsigned __attribute__((may_alias));
    *reinterpret_cast<volatile SharedVoiceWord*>(
        reinterpret_cast<unsigned char*>(voice) + offset) = 1;
}

namespace {
// The voice bank implements these four table slots. The base and streaming
// descriptions report the same error through independently dispatched slots.
constexpr int kUnsupportedVoiceBankEntry = -8;
}  // namespace

// Base and streaming tables have no operation in slot 30.
__attribute__((naked, noipa)) unsigned NFS_THISCALL VoiceDescriptionDefaultSlot30(const VoiceDescription*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

__attribute__((noipa))
int NFS_THISCALL RejectApplyVoiceEntry(VoiceDescription*, unsigned, unsigned) {
    return kUnsupportedVoiceBankEntry;
}

__attribute__((noipa))
int NFS_THISCALL RejectHasVoiceEntry(VoiceDescription*, unsigned) {
    return kUnsupportedVoiceBankEntry;
}

__attribute__((noipa))
int NFS_THISCALL RejectRebufferVoiceEntry(VoiceDescription*, unsigned, unsigned) {
    return kUnsupportedVoiceBankEntry;
}

__attribute__((noipa))
int NFS_THISCALL RejectDropVoiceEntry(VoiceDescription*, unsigned) {
    return kUnsupportedVoiceBankEntry;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0082cfe0, nfs::audio::VoiceDescription::InitializeBase);
NFS_DIAGNOSTIC_CODE(0x0082cfe0, nfs::audio::VoiceDescription::InitializeBase);
NFS_BIND_CODE(0x0082d530, nfs::audio::VoiceDescription::DeleteBase);
NFS_DIAGNOSTIC_CODE(0x0082d530, nfs::audio::VoiceDescription::DeleteBase);
NFS_BIND_CODE(0x0082d030, nfs::audio::VoiceDescription::ChannelCount);
NFS_DIAGNOSTIC_CODE(0x0082d030, nfs::audio::VoiceDescription::ChannelCount);

NFS_BIND_CODE(0x0082a440, nfs::audio::ReadVoiceWord58);
NFS_DIAGNOSTIC_CODE(0x0082a440, nfs::audio::ReadVoiceWord58);
NFS_BIND_CODE(0x0082a450, nfs::audio::ReadVoiceLevel);
NFS_DIAGNOSTIC_CODE(0x0082a450, nfs::audio::ReadVoiceLevel);
NFS_BIND_CODE(0x0082b800, nfs::audio::ReadVoicePosition);
NFS_DIAGNOSTIC_CODE(0x0082b800, nfs::audio::ReadVoicePosition);
NFS_BIND_CODE(0x0082b820, nfs::audio::ReadVoiceHandle);
NFS_DIAGNOSTIC_CODE(0x0082b820, nfs::audio::ReadVoiceHandle);
NFS_BIND_CODE(0x0082b830, nfs::audio::ReadVoiceDescriptionWord);
NFS_DIAGNOSTIC_CODE(0x0082b830, nfs::audio::ReadVoiceDescriptionWord);
NFS_BIND_CODE(0x0082d040, nfs::audio::ReadVoiceWord64);
NFS_DIAGNOSTIC_CODE(0x0082d040, nfs::audio::ReadVoiceWord64);
NFS_BIND_CODE(0x0082d520, nfs::audio::ReadBaseVoiceLevel);
NFS_DIAGNOSTIC_CODE(0x0082d520, nfs::audio::ReadBaseVoiceLevel);

NFS_BIND_CODE(0x0082b850, nfs::audio::MarkVoiceDescriptionChanged);
NFS_DIAGNOSTIC_CODE(0x0082b850, nfs::audio::MarkVoiceDescriptionChanged);
NFS_BIND_CODE(0x0082d070, nfs::audio::RejectApplyVoiceEntry);
NFS_DIAGNOSTIC_CODE(0x0082d070, nfs::audio::RejectApplyVoiceEntry);
NFS_BIND_CODE(0x0082d080, nfs::audio::RejectHasVoiceEntry);
NFS_DIAGNOSTIC_CODE(0x0082d080, nfs::audio::RejectHasVoiceEntry);
NFS_BIND_CODE(0x0082d090, nfs::audio::RejectRebufferVoiceEntry);
NFS_DIAGNOSTIC_CODE(0x0082d090, nfs::audio::RejectRebufferVoiceEntry);
NFS_BIND_CODE(0x0082d0a0, nfs::audio::RejectDropVoiceEntry);
NFS_DIAGNOSTIC_CODE(0x0082d0a0, nfs::audio::RejectDropVoiceEntry);

NFS_BIND_CODE(0x0082d060, nfs::audio::VoiceDescriptionDefaultSlot30);
NFS_DIAGNOSTIC_CODE(0x0082d060, nfs::audio::VoiceDescriptionDefaultSlot30);
