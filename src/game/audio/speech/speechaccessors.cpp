#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_event_list.h"
#include "game/ai/pursuit/pursuit_disable_gate.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "game/audio/speech/eax_cop_table.h"
#include "game/runtime/exit_registry.h"
#include "game/audio/original_data/objects.h"
#include "game/sim/tasks/task_queue.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/nis/eaxcop.h"
#include "game/audio/speech/speech_target_state.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
int DropReferences_709d80(void* target);
}  // namespace nfs::attrib
namespace nfs::memory {
void NFS_THISCALL Release_45f2e0(void* self, void* block);
}  // namespace nfs::memory
namespace nfs::stl {
void NFS_THISCALL ListClear_7053d0(void* self);
}  // namespace nfs::stl
namespace nfs::sweep28 {
void NFS_THISCALL UpdateTarget_707760(void* self);
}  // namespace nfs::sweep28



// Small members of the speech module (zSpeech): field readers and writers,
// record iterators, teardown of the per-module lists and a few
// destructors. Most have no caller left in the image (the compiler put
// them inline); the others name theirs.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006FE400, 11 bytes. Clears byte +0x18 of the object this points to,
// if there is one. thiscall, no stack words, `ret`.
void NFS_THISCALL ClearFlag_6fe400(void* self) {
    void* const target = At<void*>(self, 0x0);
    if (target != nullptr) {
        At<unsigned char>(target, 0x18) = 0;
    }
}

// 0x006FEA70, 15 bytes. 0x006E9C60 with the key at +0x50 and 0.25f
// (0x3E800000). thiscall, no stack words, `ret`.
void* NFS_THISCALL StoreQuarter_6fea70(void* self) {
    return ::nfs::sim::TaskQueue::SetPeriodEncoded(At<unsigned>(self, 0x50),
                                             0x3e800000u);
}

// 0x006FEA80, 15 bytes. 0x006E9C60 with the key at +0x4C and 0.1f
// (0x3DCCCCCD). thiscall, no stack words, `ret`.
void* NFS_THISCALL StoreTenth_6fea80(void* self) {
    return ::nfs::sim::TaskQueue::SetPeriodEncoded(At<unsigned>(self, 0x4c),
                                             0x3dcccccdu);
}

// 0x006FEBD0, 14 bytes. The word +0x1A8 of the eight-byte pair `index`.
// thiscall, one stack word, `ret 4`.
unsigned NFS_THISCALL PairSecond_6febd0(void* self, int index) {
    return At<unsigned>(self, index * 8 + 0x1a8);
}

// 0x006FEBE0, 14 bytes. The word +0x1A4 of the eight-byte pair `index`.
// thiscall, one stack word, `ret 4`.
unsigned NFS_THISCALL PairFirst_6febe0(void* self, int index) {
    return At<unsigned>(self, index * 8 + 0x1a4);
}

// 0x006FECE0, 6 bytes. Bit 0 of byte +0x54, in al. thiscall, no stack
// words, `ret`.
unsigned char NFS_THISCALL FlagBit0_6fece0(void* self) {
    return At<unsigned char>(self, 0x54) & 1u;
}

// 0x006FECF0, 8 bytes. Bit 1 of the word +0x54, in al. thiscall, no stack
// words, `ret`.
unsigned char NFS_THISCALL FlagBit1_6fecf0(void* self) {
    return static_cast<unsigned char>(At<unsigned>(self, 0x54) >> 1) & 1u;
}

// 0x00700F30, 14 bytes. 1 when the word at 0x0090D5EC is zero, else 0, as
// a full word (`xor eax,eax; sete al`). cdecl, no arguments, `ret`.
int IsUnset_700f30() {
    return Global<unsigned>(::nfs::ai::PursuitDisabledWordAddress()) == 0 ? 1 : 0;
}

// 0x00703420, 18 bytes. Steps the record pointer held at this forward by
// `count` records of 0x2C bytes; answers this. thiscall, one stack word,
// `ret 4`.
void* NFS_THISCALL Advance_703420(void* self, int count) {
    At<unsigned>(self, 0x0) += static_cast<unsigned>(count * 0x2c);
    return self;
}

// 0x00703D50, 18 bytes. The same backward (`imul ecx,ecx,-0x2C`). thiscall,
// one stack word, `ret 4`.
void* NFS_THISCALL Retreat_703d50(void* self, int count) {
    At<unsigned>(self, 0x0) += static_cast<unsigned>(count * -0x2c);
    return self;
}

// 0x00704660, 26 bytes. Gives the block back to the slot pool at +0x238 of
// the speech manager ([0x00993CC8]) with 0x0045F2E0 (SlotPool::Free,
// thiscall, the block, `ret 4`); nothing without a manager. Called by
// 0x0087FC10, 0x00880370 and 0x00880390. cdecl, one word, `ret`.
using Free704660Fn = void NFS_THISCALL(void* pool, void* block);

void FreeBlock_704660(void* block) {
    void* const manager = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (manager != nullptr) {
        ::nfs::Named<Free704660Fn>(&::nfs::memory::Release_45f2e0)(At<void*>(manager, 0x238),
                                                 block);
    }
}

// 0x00705F50, 18 bytes. Stores the second word at +0x00 and the first at
// +0x04, in that order; answers this. thiscall, two stack words, `ret 8`.
void* NFS_THISCALL SetPair_705f50(void* self, unsigned first,
                                  unsigned second) {
    At<unsigned>(self, 0x0) = second;
    At<unsigned>(self, 0x4) = first;
    return self;
}

// 0x007075F0, 20 bytes. Speech::EventHistory::Reset (0x004BA9E0) on the
// history at 0x00992718, then a tail jump to 0x007053D0 (the list clear)
// on the list at 0x009933E4; both thiscall with no stack words. cdecl, no
// arguments, `ret`.
using Reset7075f0Fn = void NFS_THISCALL(void* self);

void ResetHistory_7075f0() {
    SharedSpeechHistory().ResetUsage();
    ::nfs::Named<Reset7075f0Fn>(&::nfs::stl::ListClear_7053d0)(
        &::nfs::audio::SharedSpeechEvents().events);
}

// 0x00707850, 14 bytes. Slot 53 of 0x008B1D98: 0x00707760 (thiscall, no
// stack words) on this, then byte +0x36 set. thiscall, no stack words,
// `ret`.
using Update707850Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL UpdateAndMark_707850(void* self) {
    auto* const object = static_cast<::nfs::audio::SpeechTargetState*>(self);
    ::nfs::Named<Update707850Fn>(&::nfs::sweep28::UpdateTarget_707760)(self);
    object->targetUpdated = 1;
}

// 0x00707B30, 12 bytes. Slot 245 of 0x008B1D98 (150 of 0x008B21EC): the
// count at +0x50 up by one and the millisecond clock at 0x00925AE8 kept at
// +0x54. thiscall, no stack words, `ret`.
void NFS_THISCALL Count_707b30(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    ++cop->field_50;
    cop->field_54 = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
}

// 0x00707BD0, 13 bytes. Slot 251 of 0x008B1D98 (156 of 0x008B21EC): byte
// +0x3E as a number (`fild` of the zero-extended word), left in st(0).
// thiscall, no stack words, `ret`.
long double NFS_THISCALL ByteValue_707bd0(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    return static_cast<int>(cop->field_3e);
}

// 0x00708A40, 15 bytes. Writes this and the word +0x0C to the two words
// at `out`; answers out. thiscall, one stack word, `ret 4`.
void* NFS_THISCALL Describe_708a40(void* self, unsigned* out) {
    const unsigned word = At<unsigned>(self, 0xc);
    out[0] = reinterpret_cast<unsigned>(self);
    out[1] = word;
    return out;
}

// DropReferences_709d80 (attrib/slotrelease.cpp): cdecl, the object.
using Drop709fc0Fn = int(void* target);

// 0x00709FC0, 26 bytes. Destructor body: table 0x008B1FA0, 0x00709D80 on
// this, then the base table 0x008967FC. Called by 0x0070D6E0. thiscall, no
// stack words, `ret`.
void NFS_THISCALL Destroy_709fc0(void* self) {
    *static_cast<volatile unsigned*>(self) = NFS_AT(rdata_008B1FA0);
    ::nfs::Named<Drop709fc0Fn>(&::nfs::attrib::DropReferences_709d80)(self);
    *static_cast<volatile unsigned*>(self) = NFS_AT(soundObjectBaseDispatch);
}

// 0x0070D6C0, 26 bytes. The same bytes as 0x00709FC0. Called by
// 0x0070E970. thiscall, no stack words, `ret`.
void NFS_THISCALL Destroy_70d6c0(void* self) {
    *static_cast<volatile unsigned*>(self) = NFS_AT(rdata_008B1FA0);
    ::nfs::Named<Drop709fc0Fn>(&::nfs::attrib::DropReferences_709d80)(self);
    *static_cast<volatile unsigned*>(self) = NFS_AT(soundObjectBaseDispatch);
}

// The array destructors of array/destroy.cpp: thiscall, no stack words.
using Destroy70c380Fn = void NFS_THISCALL(void* self);

// 0x0070C380, 34 bytes. The base table 0x008967FC into the part at +0x850
// (address 0 itself without an object: the original writes there, and the
// barrier keeps the write), then a tail jump to 0x0070AF00 with this still
// in ecx. Called by 0x0070E450. thiscall, no stack words, `ret`.
void NFS_THISCALL Destroy_70c380(void* self) {
    unsigned char* const part =
        self != nullptr ? static_cast<unsigned char*>(self) + 0x850
                        : ::nfs::Opaque<unsigned char*>(nullptr);
    *reinterpret_cast<volatile unsigned*>(part) = NFS_AT(soundObjectBaseDispatch);
    ::nfs::CodeAt<Destroy70c380Fn>(0x0070af00u)(self);
}

// 0x0070C3F0, 34 bytes. The same with the part at +0xC70 and 0x0070B1A0.
// Called by 0x0070E470. thiscall, no stack words, `ret`.
void NFS_THISCALL Destroy_70c3f0(void* self) {
    unsigned char* const part =
        self != nullptr ? static_cast<unsigned char*>(self) + 0xc70
                        : ::nfs::Opaque<unsigned char*>(nullptr);
    *reinterpret_cast<volatile unsigned*>(part) = NFS_AT(soundObjectBaseDispatch);
    ::nfs::CodeAt<Destroy70c380Fn>(0x0070b1a0u)(self);
}

namespace {

void DestroySharedSpeechHashMap() {
    Destroy_70c380(&SharedSpeechHashes());
}

void DestroySharedSpeechEventHistory() {
    Destroy_70c3f0(&SharedSpeechHistory());
}

}  // namespace

// Preserve both secondary-table stores in the order used by the native constructors.
attrib::SpeechHashIDMap* NFS_THISCALL ConstructSpeechHashMap(attrib::SpeechHashIDMap* self) {
    auto* const fields = static_cast<volatile attrib::SpeechHashIDMap*>(self);
    fields->pairs = nullptr;
    fields->capacity = 0;
    fields->count = 0;
    fields->secondaryDispatch = NFS_AT(soundObjectBaseDispatch);
    fields->dispatch = NFS_AT(rdata_008B21EC, 0x4u);
    fields->secondaryDispatch = NFS_AT(rdata_008B21EC);
    return self;
}

Speech_EventHistory* NFS_THISCALL ConstructSpeechEventHistory(Speech_EventHistory* self) {
    auto* const fields = static_cast<volatile Speech_EventHistory*>(self);
    fields->entries = nullptr;
    fields->capacity = 0;
    fields->count = 0;
    fields->secondaryDispatch = NFS_AT(soundObjectBaseDispatch);
    fields->dispatch = reinterpret_cast<void**>(NFS_AT(rdata_008B21EC, 0x20u));
    fields->secondaryDispatch = NFS_AT(rdata_008B21EC, 0x1cu);
    return self;
}

int InitializeSharedSpeechHashMap() {
    ConstructSpeechHashMap(&SharedSpeechHashes());
    return runtime::ExitRegistry::RegisterAtExit(DestroySharedSpeechHashMap);
}

int InitializeSharedSpeechEventHistory() {
    ConstructSpeechEventHistory(&SharedSpeechHistory());
    return runtime::ExitRegistry::RegisterAtExit(DestroySharedSpeechEventHistory);
}


namespace {
// Derived speech sources share these words; their C++ overlays need not.
template <std::size_t Offset>
unsigned ReadSpeechSourceWord(const ::nfs::audio::SpeechTargetState* source) {
    unsigned value;
    __builtin_memcpy(&value, reinterpret_cast<const unsigned char*>(source) + Offset,
                     sizeof value);
    return value;
}
}  // namespace

__attribute__((noipa))
unsigned NFS_THISCALL ReadSpeechSourceWord10(const ::nfs::audio::SpeechTargetState* source) {
    static_assert(offsetof(::nfs::audio::SpeechTargetState, unk_10) == 0x10);
    return ReadSpeechSourceWord<offsetof(::nfs::audio::SpeechTargetState, unk_10)>(source);
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadSpeechSourceWord0C(const ::nfs::audio::SpeechTargetState* source) {
    static_assert(offsetof(::nfs::audio::SpeechTargetState, eventTargetWord) == 0xc);
    return ReadSpeechSourceWord<offsetof(::nfs::audio::SpeechTargetState, eventTargetWord)>(source);
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadSpeechSourceWord14(const ::nfs::audio::SpeechTargetState* source) {
    static_assert(offsetof(::nfs::audio::SpeechTargetState, unk_14) == 0x14);
    return ReadSpeechSourceWord<offsetof(::nfs::audio::SpeechTargetState, unk_14)>(source);
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadSpeechSourceWord18(const ::nfs::audio::SpeechTargetState* source) {
    static_assert(offsetof(::nfs::audio::SpeechTargetState, unk_18) == 0x18);
    return ReadSpeechSourceWord<offsetof(::nfs::audio::SpeechTargetState, unk_18)>(source);
}

// Source tables share the same x87 scalars and AL-only replies.
template <std::size_t Offset>
__attribute__((naked, noipa))
float NFS_THISCALL ReadSpeechSourceFloat(const SpeechTargetState*) {
    asm volatile("flds %c0(%%ecx)\n\tret" :: "i"(Offset) : "memory");
}

template <std::size_t Offset>
__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadSpeechSourceFlag(const SpeechTargetState*) {
    asm volatile("movb %c0(%%ecx),%%al\n\tret" :: "i"(Offset) : "eax", "memory");
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadCopSpeechEventCount(const ::nfs::nis::EAXCop* source) {
    static_assert(offsetof(::nfs::nis::EAXCop, field_50) == 0x50);
    return source->field_50;
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x006fe400, nfs::audio::ClearFlag_6fe400);
NFS_DIAGNOSTIC_CODE(0x006fe400, nfs::audio::ClearFlag_6fe400);
NFS_BIND_CODE(0x006fea70, nfs::audio::StoreQuarter_6fea70);
NFS_DIAGNOSTIC_CODE(0x006fea70, nfs::audio::StoreQuarter_6fea70);
NFS_BIND_CODE(0x006fea80, nfs::audio::StoreTenth_6fea80);
NFS_DIAGNOSTIC_CODE(0x006fea80, nfs::audio::StoreTenth_6fea80);
NFS_BIND_CODE(0x006febd0, nfs::audio::PairSecond_6febd0);
NFS_DIAGNOSTIC_CODE(0x006febd0, nfs::audio::PairSecond_6febd0);
NFS_BIND_CODE(0x006febe0, nfs::audio::PairFirst_6febe0);
NFS_DIAGNOSTIC_CODE(0x006febe0, nfs::audio::PairFirst_6febe0);
NFS_BIND_CODE(0x006fece0, nfs::audio::FlagBit0_6fece0);
NFS_DIAGNOSTIC_CODE(0x006fece0, nfs::audio::FlagBit0_6fece0);
NFS_BIND_CODE(0x006fecf0, nfs::audio::FlagBit1_6fecf0);
NFS_DIAGNOSTIC_CODE(0x006fecf0, nfs::audio::FlagBit1_6fecf0);
NFS_BIND_CODE(0x00700f30, nfs::audio::IsUnset_700f30);
NFS_DIAGNOSTIC_CODE(0x00700f30, nfs::audio::IsUnset_700f30);
NFS_BIND_CODE(0x00703420, nfs::audio::Advance_703420);
NFS_DIAGNOSTIC_CODE(0x00703420, nfs::audio::Advance_703420);
NFS_BIND_CODE(0x00703d50, nfs::audio::Retreat_703d50);
NFS_DIAGNOSTIC_CODE(0x00703d50, nfs::audio::Retreat_703d50);
NFS_BIND_CODE(0x00704660, nfs::audio::FreeBlock_704660);
NFS_DIAGNOSTIC_CODE(0x00704660, nfs::audio::FreeBlock_704660);
NFS_BIND_CODE(0x00705f50, nfs::audio::SetPair_705f50);
NFS_DIAGNOSTIC_CODE(0x00705f50, nfs::audio::SetPair_705f50);
NFS_BIND_CODE(0x007075f0, nfs::audio::ResetHistory_7075f0);
NFS_DIAGNOSTIC_CODE(0x007075f0, nfs::audio::ResetHistory_7075f0);
NFS_BIND_CODE(0x00707850, nfs::audio::UpdateAndMark_707850);
NFS_DIAGNOSTIC_CODE(0x00707850, nfs::audio::UpdateAndMark_707850);
NFS_BIND_CODE(0x00707b30, nfs::audio::Count_707b30);
NFS_DIAGNOSTIC_CODE(0x00707b30, nfs::audio::Count_707b30);
NFS_BIND_CODE(0x00707bd0, nfs::audio::ByteValue_707bd0);
NFS_DIAGNOSTIC_CODE(0x00707bd0, nfs::audio::ByteValue_707bd0);
NFS_BIND_CODE(0x00708a40, nfs::audio::Describe_708a40);
NFS_DIAGNOSTIC_CODE(0x00708a40, nfs::audio::Describe_708a40);
NFS_BIND_CODE(0x00709fc0, nfs::audio::Destroy_709fc0);
NFS_DIAGNOSTIC_CODE(0x00709fc0, nfs::audio::Destroy_709fc0);
NFS_BIND_CODE(0x0070d6c0, nfs::audio::Destroy_70d6c0);
NFS_DIAGNOSTIC_CODE(0x0070d6c0, nfs::audio::Destroy_70d6c0);
NFS_BIND_CODE(0x0070c380, nfs::audio::Destroy_70c380);
NFS_DIAGNOSTIC_CODE(0x0070c380, nfs::audio::Destroy_70c380);
NFS_BIND_CODE(0x0070c3f0, nfs::audio::Destroy_70c3f0);
NFS_DIAGNOSTIC_CODE(0x0070c3f0, nfs::audio::Destroy_70c3f0);

NFS_BIND_CODE(0x0070c340, nfs::audio::ConstructSpeechHashMap);
NFS_DIAGNOSTIC_CODE(0x0070c340, nfs::audio::ConstructSpeechHashMap);
NFS_BIND_CODE(0x0070c3b0, nfs::audio::ConstructSpeechEventHistory);
NFS_DIAGNOSTIC_CODE(0x0070c3b0, nfs::audio::ConstructSpeechEventHistory);
NFS_BIND_CODE(0x00889280, nfs::audio::InitializeSharedSpeechHashMap);
NFS_DIAGNOSTIC_CODE(0x00889280, nfs::audio::InitializeSharedSpeechHashMap);
NFS_BIND_CODE(0x008892a0, nfs::audio::InitializeSharedSpeechEventHistory);
NFS_DIAGNOSTIC_CODE(0x008892a0, nfs::audio::InitializeSharedSpeechEventHistory);

NFS_BIND_CODE(0x007001c0, nfs::audio::ReadSpeechSourceWord10);
NFS_DIAGNOSTIC_CODE(0x007001c0, nfs::audio::ReadSpeechSourceWord10);
NFS_BIND_CODE(0x007001e0, nfs::audio::ReadSpeechSourceWord0C);
NFS_DIAGNOSTIC_CODE(0x007001e0, nfs::audio::ReadSpeechSourceWord0C);
NFS_BIND_CODE(0x007001f0, nfs::audio::ReadSpeechSourceWord14);
NFS_DIAGNOSTIC_CODE(0x007001f0, nfs::audio::ReadSpeechSourceWord14);
NFS_BIND_CODE(0x00700200, nfs::audio::ReadSpeechSourceWord18);
NFS_DIAGNOSTIC_CODE(0x00700200, nfs::audio::ReadSpeechSourceWord18);
NFS_BIND_CODE(0x00707b40, nfs::audio::ReadCopSpeechEventCount);
NFS_DIAGNOSTIC_CODE(0x00707b40, nfs::audio::ReadCopSpeechEventCount);

namespace nfs::audio {

enum class CopSpeechTick : unsigned {
    Word4C = offsetof(nis::EAXCop, field_4c),
    Word44 = offsetof(nis::EAXCop, field_44),
    Word54 = offsetof(nis::EAXCop, field_54),
    Word5C = offsetof(nis::EAXCop, field_5c),
};

// Each virtual entry returns the elapsed value in ST0, keeping the signed
// 32-bit delta in EAX and leaving the product at x87 precision.
template <CopSpeechTick Tick>
__attribute__((naked, noipa))
long double NFS_THISCALL ReadCopSpeechElapsed(const nis::EAXCop*) {
    asm volatile(
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov %c[clock],%%eax\n\t"
        "sub %c[tick](%%ecx),%%eax\n\t"
        "mov %%eax,(%%esp)\n\t"
        "fildl (%%esp)\n\t"
        "fmuls %c[scale]\n\t"
        "pop %%ecx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret"
        : : [tick] "i"(static_cast<unsigned>(Tick)),
            [clock] "i"(NFS_AT(publishedWorldClockTicks)), [scale] "i"(NFS_AT(sharedQuarterMillisecond))
        : "eax", "cc", "memory", "st");
}

// Copy each word before loading the next, even if the source overlaps the
// destination. The final stored word remains the physical EAX reply.
template <class Record>
__attribute__((noipa))
unsigned NFS_THISCALL WriteSpeechPosition(Record* record, const unsigned char* source) {
    auto* destination = reinterpret_cast<unsigned char*>(record) + offsetof(Record, positionWords);
    unsigned word;
    for (unsigned i = 0; i != 3; ++i) {
        __builtin_memcpy(&word, source + i * sizeof word, sizeof word);
        __builtin_memcpy(destination + i * sizeof word, &word, sizeof word);
    }
    return word;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00707b50, nfs::audio::ReadCopSpeechElapsed<nfs::audio::CopSpeechTick::Word4C>);
NFS_DIAGNOSTIC_CODE(0x00707b50, nfs::audio::ReadCopSpeechElapsed<nfs::audio::CopSpeechTick::Word4C>);
NFS_BIND_CODE(0x00707b70, nfs::audio::ReadCopSpeechElapsed<nfs::audio::CopSpeechTick::Word44>);
NFS_DIAGNOSTIC_CODE(0x00707b70, nfs::audio::ReadCopSpeechElapsed<nfs::audio::CopSpeechTick::Word44>);
NFS_BIND_CODE(0x00707b90, nfs::audio::ReadCopSpeechElapsed<nfs::audio::CopSpeechTick::Word54>);
NFS_DIAGNOSTIC_CODE(0x00707b90, nfs::audio::ReadCopSpeechElapsed<nfs::audio::CopSpeechTick::Word54>);
NFS_BIND_CODE(0x00707bb0, nfs::audio::ReadCopSpeechElapsed<nfs::audio::CopSpeechTick::Word5C>);
NFS_DIAGNOSTIC_CODE(0x00707bb0, nfs::audio::ReadCopSpeechElapsed<nfs::audio::CopSpeechTick::Word5C>);
NFS_BIND_CODE(0x00700240, nfs::audio::WriteSpeechPosition<nfs::audio::SpeechTargetState>);
NFS_DIAGNOSTIC_CODE(0x00700240, nfs::audio::WriteSpeechPosition<nfs::audio::SpeechTargetState>);
NFS_BIND_CODE(0x00707ad0, nfs::audio::WriteSpeechPosition<nfs::nis::EAXCop>);
NFS_DIAGNOSTIC_CODE(0x00707ad0, nfs::audio::WriteSpeechPosition<nfs::nis::EAXCop>);

NFS_BIND_CODE(0x00700290, nfs::audio::ReadSpeechSourceFloat<offsetof(nfs::audio::SpeechTargetState, unk_2c)>);
NFS_DIAGNOSTIC_CODE(0x00700290, nfs::audio::ReadSpeechSourceFloat<offsetof(nfs::audio::SpeechTargetState, unk_2c)>);
NFS_BIND_CODE(0x007002a0, nfs::audio::ReadSpeechSourceFloat<offsetof(nfs::audio::SpeechTargetState, unk_30)>);
NFS_DIAGNOSTIC_CODE(0x007002a0, nfs::audio::ReadSpeechSourceFloat<offsetof(nfs::audio::SpeechTargetState, unk_30)>);
NFS_BIND_CODE(0x007002b0, nfs::audio::ReadSpeechSourceFlag<offsetof(nfs::audio::SpeechTargetState, hasTarget)>);
NFS_DIAGNOSTIC_CODE(0x007002b0, nfs::audio::ReadSpeechSourceFlag<offsetof(nfs::audio::SpeechTargetState, hasTarget)>);
NFS_BIND_CODE(0x007002d0, nfs::audio::ReadSpeechSourceFloat<offsetof(nfs::audio::SpeechTargetState, targetSizeBits)>);
NFS_DIAGNOSTIC_CODE(0x007002d0, nfs::audio::ReadSpeechSourceFloat<offsetof(nfs::audio::SpeechTargetState, targetSizeBits)>);
NFS_BIND_CODE(0x007002e0, nfs::audio::ReadSpeechSourceFlag<offsetof(nfs::audio::SpeechTargetState, unk_34)>);
NFS_DIAGNOSTIC_CODE(0x007002e0, nfs::audio::ReadSpeechSourceFlag<offsetof(nfs::audio::SpeechTargetState, unk_34)>);
