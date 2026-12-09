#include "game/audio/voices/voice_channel_adjustments.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/banks/csis_instance_registry.h"
#include "game/audio/banks/voice_bank_slots.h"
#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/voices/voice_group_playback.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/streams/sound_header_decoder.h"
#include "game/audio/streams/stream_header_parser.h"
#include "game/audio/voices/voice_player_playback.h"
#include "game/audio/memory/audio_record_arena.h"
#include "game/audio/device/sound_settings_page.h"
#include "game/audio/mixer/ratio_filter_stage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/audio.h"
#include "platform/win32/strmtrap.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void* self);;
using Guarded_831782Fn = int NFS_THISCALL(void* self);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int MapError_81b1e7(int code);
int Position_81f7ff(int index);
int ValidateHandle_81f7cb(int handle);
void SettleVoices_81bed4(void* player);
}  // namespace nfs::audio
namespace nfs::sweep16 {
}  // namespace nfs::sweep16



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

// 0x00862F00, 187 bytes. Largest remaining play time among the voices of
// a group: -10 while the mixer is down (byte 0x009C2188); the group handle
// comes from 0x0081F7CB (-7 when negative, which is also the floor). Each
// voice of the group (0x008223C3 walks the index) with a 0x90-byte record
// in the table at 0x009C21F4 whose +0x18 is not positive and whose position
// (0x0081F7FF) is not negative scores ((+0x14 - position) * 100 / word
// +0x20 << 12) / word +0x8E << 12, / word +0x6E, or 0x7FFFFFFF when +0x8E
// is at most 0x10. Answers the best score. cdecl, `ret`.
int Remaining_862f00(int group) {
    using ResolveFn = int(int);
    using PositionFn = int(int);

    if (Global<uint8_t>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) == 0) {
        return -10;
    }
    int best = -7;
    const int handle = ::nfs::Named<ResolveFn>(&::nfs::audio::ValidateHandle_81f7cb)(group);
    if (handle < 0) {
        return best;
    }
    int index = -1;
    while (::nfs::audio::VoiceDescriptionTable::NextInGroup(handle, &index) != 0) {
        unsigned char* const record =
            Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + index * 0x90;
        if (At<int>(record, 0x18) > 0) {
            continue;
        }
        const int position = ::nfs::Named<PositionFn>(&::nfs::audio::Position_81f7ff)(index);
        if (position < 0) {
            continue;
        }
        const unsigned short rate = At<unsigned short>(record, 0x8e);
        int score;
        if (rate > 0x10) {
            score = (At<int>(record, 0x14) - position) * 100 /
                    static_cast<int>(At<unsigned short>(record, 0x20));
            score = (score << 12) / static_cast<int>(rate);
            score = (score << 12) /
                    static_cast<int>(At<unsigned short>(record, 0x6e));
        } else {
            score = 0x7fffffff;
        }
        if (score > best) {
            best = score;
        }
    }
    return best;
}

// 0x00824FF0, 121 bytes. Step a byte-coded reader: skip 0xFC fillers at
// the cursor +0x0, keep the code at +0x4 and answer 0 on 0xFF. Past the
// code, 0xFD and 0xFE carry nothing; any other code has a length byte --
// 0xFF there means a four-byte length read by 0x008244AC -- then the
// payload, whose start goes to +0xC and, when it is at most four bytes,
// its value (0x008244AC again) to +0x8. The cursor ends past the payload.
// Answers 1. cdecl, bare ret.
int Step_824ff0(void* reader) {
    using ReadFn = unsigned(const unsigned char*, unsigned);
    unsigned char*& cursor = At<unsigned char*>(reader, 0x0);
    while (*cursor == 0xfc)
        ++cursor;
    const unsigned char* at = cursor;
    At<unsigned>(reader, 0x4) = *at;
    if (*at == 0xff)
        return 0;
    cursor = const_cast<unsigned char*>(at) + 1;
    const unsigned code = At<unsigned>(reader, 0x4);
    if (code == 0xfd || code == 0xfe)
        return 1;
    At<unsigned>(reader, 0x10) = at[1];
    if (at[1] == 0xff) {
        const unsigned length =
            ::nfs::CodeAt<ReadFn>(0x008244acu)(at + 2, 4);
        cursor += 4;
        At<unsigned>(reader, 0x10) = length;
    }
    ++cursor;
    At<unsigned char*>(reader, 0xc) = cursor;
    if (At<unsigned>(reader, 0x10) <= 4)
        At<unsigned>(reader, 0x8) = ::nfs::CodeAt<ReadFn>(0x008244acu)(
            cursor, At<unsigned>(reader, 0x10));
    cursor += At<unsigned>(reader, 0x10);
    return 1;
}

// 0x008262DA, 144 bytes. Hand a block of planes to 0x0081F026: for each of
// the (signed) count +0x3 planes the start +0x68[i] and the end
// +0x80[i] + +0x68[0], both moved by `offset`, go into two six-word lists
// that are otherwise zero. The fourth argument is not read. cdecl, bare
// ret.
int Submit_8262da(void* block, unsigned offset, unsigned target,
                  unsigned /*unused*/, unsigned fifth, unsigned sixth) {
    unsigned starts[6] = {0, 0, 0, 0, 0, 0};
    unsigned ends[6] = {0, 0, 0, 0, 0, 0};
    const int count = At<signed char>(block, 0x3);
    const unsigned first = At<unsigned>(block, 0x68);
    for (int i = 0; i < count; ++i) {
        starts[i] = At<unsigned>(block, 0x68 + i * 4) + offset;
        ends[i] = At<unsigned>(block, 0x80 + i * 4) + first + offset;
    }
    // The voice's answer is ours: 0x00823BF9 tests eax right after us.
    return ::nfs::audio::VoicePlayerPlayback::Start(
        __builtin_bit_cast(int, target), At<unsigned>(block, 0x5c), At<unsigned>(block, 0x60), 0, 0,
        fifth, sixth, starts, ends, &At<unsigned char>(block, 0x98),
        At<unsigned>(block, 0xc8), At<signed char>(block, 0x2));
}

// 0x008222A1, 172 bytes. Register an object with the running system:
// refuse with -10 unless the flag byte 0x009C2188 is set; otherwise set
// the hook word 0x009C21E4 to 0x0081F86B, take a slot from 0x00823E0B,
// hand its number back through `handle` and fill the 8-byte slot record in
// the table at 0x009C21F8 with the object and a busy byte. When the signed
// byte 0x009C218E is positive, each of the object's word-counted +0x6
// parts is walked: 0x00823E2D gives its list, and past the four-byte head
// every item is decoded by 0x00823E83 into a 0xCC-byte record and applied
// by 0x00822240 until the decoder answers zero. The busy byte is cleared
// and 8 answered. cdecl, bare ret.
int RegisterVoiceBankSlot(unsigned* handle, void* object) {
    using TakeFn = unsigned();
    if (Global<uint8_t>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) == 0)
        return -10;
    NFS_OBJ(bss_009C21E4) = CodeAddress(0x0081f86bu);
    const unsigned slot = ::nfs::CodeAt<TakeFn>(0x00823e0bu)();
    *handle = slot;
    unsigned char* record = Global<unsigned char*>(NFS_AT(bss_009C21F8)) + slot * 8;
    At<void*>(record, 0x0) = object;
    At<unsigned char>(record, 0x4) = 1;
    if (Global<signed char>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.listenerCount)) > 0) {
        alignas(4) unsigned char decoded[0xcc];
        for (unsigned part = 0; part < At<unsigned short>(object, 0x6);
             ++part) {
            unsigned char* cursor =
                static_cast<unsigned char*>(::nfs::audio::MessageBankLayout::RelativeEntry(object, __builtin_bit_cast(int, part)));
            if (cursor == nullptr)
                continue;
            cursor += 4;
            unsigned more;
            do {
                more = StreamHeaderParser::Parse(&cursor, decoded);
                VoiceGroupPlayback::FlushPendingBankEvents(decoded, -1, 0);
            } while (more != 0);
        }
    }
    At<unsigned char>(record, 0x4) = 0;
    return 8;
}

// 0x0081B7AE, 147 bytes. Start up: prepare a 0xCC-byte request on the
// stack (0x0081E639) and ask 0x0081B1E7 with what that answers; a negative
// answer is handed to 0x0081B1E7 once more and its answer returned.
// Otherwise the two runs of four words from 0x009C1B0C and 0x009C1B34
// (eight bytes apart) are cleared along with 0x009C1B2C, the byte
// 0x009C2251 and 0x009C2254; the request is marked (+0x44 = 1, +0x46 =
// 0x24), sent with the word at 0x0090BCE4 (0x0081EF6F) and closed
// (0x0081E6AE), and the library starts with 0x009C1B50 and 0x009C1AF8.
// The original extra outgoing word is not read by Start. Answers 0, cdecl.
int Start_81b7ae(unsigned) {
    using CheckFn = int(int);
    using SendFn = void(void*, unsigned);
    using CloseFn = int(void*);
    alignas(4) unsigned char request[0xcc];
    const int answer = ::nfs::Named<CheckFn>(&::nfs::audio::MapError_81b1e7)(
        ::nfs::audio::SoundSettingsPage::Snapshot(request));
    if (answer < 0)
        return ::nfs::Named<CheckFn>(&::nfs::audio::MapError_81b1e7)(answer);
    unsigned* first = ::nfs::OpaqueAt<unsigned>(NFS_AT(bss_009C1B0C));
    unsigned* second = ::nfs::OpaqueAt<unsigned>(NFS_AT(bss_009C1B34));
    for (unsigned i = 0; i < 8; i += 2) {
        first[i] = 0;
        second[i] = 0;
    }
    const unsigned word = NFS_OBJ(data_0090BCE4);
    NFS_OBJ(bss_009C1B2C) = 0;
    Global<unsigned char>(NFS_AT(bss_009C2251)) = 0;
    Global<unsigned>(NFS_AT(bss_009C2254)) = 0;
    At<unsigned char>(request, 0x44) = 1;
    At<unsigned short>(request, 0x46) = 0x24;
    ::nfs::CodeAt<SendFn>(0x0081ef6fu)(request, word);
    ::nfs::audio::SoundSettingsPage::Adopt(request);
    AudioLibraryLifecycle::Start(reinterpret_cast<void*>(Global<unsigned>(NFS_AT(bss_009C1B50))),
        __builtin_bit_cast(int, NFS_OBJ(bss_009C1AF8)));
    return 0;
}

// 0x0082621F, 156 bytes. Set the level of voice `index` (0x5C-byte records
// from the table at 0x009C2520). A positive level makes sure the voice has
// its 0x58-byte effect block at +0x58 -- allocated by 0x0081E9E7, +0x4
// cleared, +0x18 = 0x50, +0x1A = 0, set up by 0x00824DD2 and linked into
// +0x40 by 0x00824500 -- and hands 0x00824DFD the pair {level << 8, word
// 0x009C2046 << 8}. Zero or less unlinks the block (0x00824540), frees it
// (0x0081EAE9) and clears the field. cdecl, bare ret.
void SetLevel_82621f(unsigned index, int level) {
    using LinkFn = void(void*, void*);
    unsigned char* voice =
        Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().recordTable)) + index * 0x5c;
    if (level > 0) {
        if (At<void*>(voice, 0x58) == nullptr) {
            void* block = ::nfs::audio::AudioRecordArena::Allocate(0x58);
            At<void*>(voice, 0x58) = block;
            At<unsigned>(block, 0x4) = 0;
            At<unsigned short>(At<void*>(voice, 0x58), 0x18) = 0x50;
            At<unsigned char>(At<void*>(voice, 0x58), 0x1a) = 0;
            RatioFilterStage::Initialize(At<RatioFilterState*>(voice, 0x58));
            ::nfs::CodeAt<LinkFn>(0x00824500u)(&At<unsigned char>(voice, 0x40),
                                               At<void*>(voice, 0x58));
        }
        unsigned pair[2];
        pair[1] = static_cast<unsigned>(
                      Global<uint16_t>(NFS_ADDR(AudioSettingsState().page.format.rate))) << 8;
        pair[0] = static_cast<unsigned>(level) << 8;
        RatioFilterStage::Configure(At<RatioFilterState*>(voice, 0x58),
                                    reinterpret_cast<const int*>(pair));
        return;
    }
    if (void* block = At<void*>(voice, 0x58)) {
        ::nfs::CodeAt<LinkFn>(0x00824540u)(&At<unsigned char>(voice, 0x40),
                                           block);
        ::nfs::audio::AudioRecordArena::ReleaseBlock(At<void*>(voice, 0x58));
        At<void*>(voice, 0x58) = nullptr;
    }
}

// 0x00825069, 308 bytes. Read a stream header: zero the format (4 bytes),
// the info block (0x68) and the count block (0x1C) with the fill at
// 0x00822050, reset the info (0x0081E2CB) and walk the records from
// data + 8 with the reader 0x00824FF0 until it stops or code 0xFE comes.
// The original files every record's value and start into two tables in
// its frame by code (0..0x2A and 0x80..0xAD); nothing reads the tables
// back except four slots the upper range lands on -- code 0x82 is the
// channel count (default 1), 0x84 the rate (0xBB80), 0x85 the count (0)
// and 0xA0 the bit depth (10) -- so only those are kept here. Code 0x14
// also appends its start and length to the info block at +0x48/+0x58.
// The format takes channels, bits and rate at +0x2/+0x3/+0x0, the count
// block its first word; the info block gets +0x8 = 4, +0x7 = 2 and, from
// +0xC on, one word per channel from the row `channels` of the six-word
// table at 0x009C21F4. cdecl, bare ret.
//
// Five words, not four: the frame is set as ebp = esp - 0x64 after the push,
// so `data` is [ebp+0x70], the second word, and the first ([ebp+0x6C]) is
// never read. Its one caller pushes 0 there (0x00821CD7).
void ReadHeader_825069(unsigned /*unused*/, unsigned char* data,
                       unsigned char* format, unsigned char* info,
                       unsigned* counts) {
    using FillFn = void(void*, unsigned);
    using ResetFn = int (void*);
    using StepFn = int(void*);
    struct Reader {
        unsigned char* cursor;
        unsigned code;
        unsigned value;
        unsigned start;
        unsigned length;
    };
    ::nfs::CodeAt<FillFn>(0x00822050u)(format, 0x4);
    ::nfs::CodeAt<FillFn>(0x00822050u)(info, 0x68);
    ::nfs::CodeAt<FillFn>(0x00822050u)(counts, 0x1c);
    SoundHeaderDecoder::Initialize(info);
    unsigned count = 0;
    unsigned channels = 1;
    unsigned rate = 0xbb80;
    unsigned bits = 0xa;
    Reader reader;
    reader.cursor = data + 8;
    unsigned char* chunk = info + 0x58;
    int more = ::nfs::Named<StepFn>(&::nfs::audio::Step_824ff0)(&reader);
    while (more != 0) {
        const int code = static_cast<int>(reader.code);
        if (code < 0x2b) {
            if (code == 0x14) {
                At<unsigned>(chunk, 0) = reader.length;
                At<unsigned>(chunk - 0x10, 0) = reader.start;
                chunk += 4;
            }
        } else if (code >= 0x80 && code < 0xae) {
            if (code == 0x82)
                channels = reader.value;
            else if (code == 0x84)
                rate = reader.value;
            else if (code == 0x85)
                count = reader.value;
            else if (code == 0xa0)
                bits = reader.value;
        } else if (code == 0xfe) {
            break;
        }
        more = ::nfs::Named<StepFn>(&::nfs::audio::Step_824ff0)(&reader);
    }
    format[2] = static_cast<unsigned char>(channels);
    format[3] = static_cast<unsigned char>(bits);
    At<unsigned short>(format, 0x0) = static_cast<unsigned short>(rate);
    counts[0] = count;
    At<unsigned short>(info, 0x8) = 4;
    info[7] = 2;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    // Leave the decoded count intact without reading past the adjustment table.
    if (format[2] > kVoiceGroupChannelLimit) return;
#endif
    const auto* const adjustments = VoiceChannelAdjustments::Base();
    for (unsigned i = 0; i < format[2]; ++i)
        At<unsigned short>(info, 0xc + i * 2) =
            VoiceChannelAdjustments::Read(adjustments, format[2], i);
}
namespace {

// Clamp the byte-counted +0xD values that follow `record` +0x8 into the
// {min, max} pairs at +0x10 of `owner`, as 0x00819875 does before it sends
// them; only when the byte +0xC says the ranges exist.
void ClampToRanges(unsigned char* owner, unsigned char* record) {
    if (owner[0xc] == 0)
        return;
    const int* ranges = reinterpret_cast<const int*>(owner + 0x10);
    int* values = reinterpret_cast<int*>(record + 0x8);
    for (int i = 0; i < owner[0xd]; ++i) {
        int value = values[i];
        if (value < ranges[i * 2])
            value = ranges[i * 2];
        else if (value > ranges[i * 2 + 1])
            value = ranges[i * 2 + 1];
        values[i] = value;
    }
}

}  // namespace

// 0x00819875, 288 bytes. Keep a sound object's handle at +0x8 in step
// with its record (at +0x10, or past the +0xD {min, max} range pairs when
// +0xC is set): a record whose +0x4 is set drops the handle (0x00831782,
// thiscall); one whose +0x0 is set and has no handle yet gets one from
// 0x00831714 with the clamped values (a negative answer leaves none); a
// cleared record with a handle sends it the clamped values (0x008311C6).
// Answers what the handle reports through 0x008311AA, or 0 with no handle.
// The original reads the report back from its argument slot; a local is
// used here. cdecl, bare ret.
unsigned Sync_819875(unsigned char* owner) {
    using DropFn = int NFS_THISCALL (void*);
    using SendFn = void NFS_THISCALL(void*, void*);
    using ReportFn = void NFS_THISCALL(void*, unsigned*);
    unsigned char* record = owner + 0x10;
    if (owner[0xc] != 0)
        record += owner[0xd] * 8;
    void*& handle = At<void*>(owner, 0x8);
    if (At<unsigned>(record, 0x4) != 0) {
        if (handle != nullptr) {
            ::nfs::Named<::nfs::audio::Guarded_831782Fn>(&::nfs::audio::Guarded_831782)(handle);
            handle = nullptr;
        }
    } else if (At<unsigned>(record, 0x0) != 0) {
        if (handle == nullptr) {
            ClampToRanges(owner, record);
            if (csis_instances::CreateUnlocked(reinterpret_cast<void**>(owner),
                                               record + 0x8, &handle) < 0)
                handle = nullptr;
        }
    } else if (handle != nullptr) {
        ClampToRanges(owner, record);
        MessageBankNodeLists::Notify(handle, record + 0x8);
    }
    void* current = handle;
    if (current == nullptr)
        return 0;
    unsigned report = 0;
    MessageBankNodeLists::ReadReferenceCount(current, &report);
    return report;
}

// 0x0081C218, 301 bytes. Advance voice `index` (objects from 0x009C1B68)
// by one buffer: take the next node of the ring (+0x138 steps through the
// list headed at +0x120), have 0x00821C7C mix `buffer` + 8 with the voice
// state +0x18 and the pending state +0x84 into it, and keep the first word
// of the result at node +0x18 with +0x24 cleared. Every pending event word
// from +0xCC is posted as {3, word, word + 0x10, -, node +0xC} to each of
// the (signed byte 0x009C218E) listeners in the table at 0x009C21C4 and
// cleared. The buffer is handed to 0x00862B92 with +0x0, and node +0x10
// takes 0x0081C0CF's answer. When the pending state (+0x18 against +0x14,
// the 0x68 bytes at +0x84 against +0x1C, and +0x9C) differs, a voice with
// the word +0x14 set is marked 2; otherwise the pending state is taken
// over. A voice not marked 1 is (re)started by 0x0081BED4 and marked 1.
// The event word the original leaves unset is left unset. Answers 0.
// cdecl, bare ret.
int Advance_81c218(unsigned index, unsigned char* buffer) {
    using ListenFn = void(unsigned*);
    using ReleaseFn = void(void*, unsigned char*);
    using StateFn = unsigned(void*);
    using StartFn = void(void*);
    unsigned char* voice = Global<unsigned char*>(NFS_AT(bss_009C1B68) + index * 4);
    unsigned char* cursor = At<unsigned char*>(voice, 0x138);
    unsigned char* node = cursor != nullptr
                              ? At<unsigned char*>(cursor, 0x0)
                              : At<unsigned char*>(voice, 0x120);
    At<unsigned char*>(voice, 0x138) = node;
    unsigned mixed[7];
    SoundHeaderDecoder::Decode(0, buffer + 8, voice + 0x18,
                                      voice + 0x84, mixed, node + 0x25);
    At<unsigned>(node, 0x18) = mixed[0];
    node[0x24] = 0;
    unsigned* pending = &At<unsigned>(voice, 0xcc);
    while (*pending != 0) {
        unsigned event[5];
        event[0] = 3;
        event[1] = pending[0];
        event[2] = pending[4];
        event[4] = At<unsigned>(node, 0xc);
        pending[0] = 0;
        pending[4] = 0;
        ++pending;
        for (int i = 0; i < Global<signed char>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.listenerCount)); ++i)
            Global<ListenFn*>(NFS_ADDR(::nfs::audio::AudioCallbackState().eventListeners) + i * 4)(event);
    }
    ::nfs::CodeAt<ReleaseFn>(0x00862b92u)(At<void*>(voice, 0x0), buffer);
    At<unsigned>(node, 0x10) =
        ::nfs::CodeAt<StateFn>(0x0081c0cfu)(voice + 0x18);
    bool same = At<unsigned>(voice, 0x14) == At<unsigned>(voice, 0x18);
    if (same) {
        const unsigned* now = &At<unsigned>(voice, 0x1c);
        const unsigned* next = &At<unsigned>(voice, 0x84);
        for (unsigned i = 0; i < 0x1a; ++i) {
            if (now[i] != next[i]) {
                same = false;
                break;
            }
        }
    }
    if (!same || At<unsigned>(voice, 0x9c) != 0) {
        if (At<unsigned short>(voice, 0x14) != 0) {
            voice[0x10] = 2;
            return 0;
        }
        const unsigned state = At<unsigned>(voice, 0x18);
        ::nfs::CopyWords(voice + 0x1c, voice + 0x84, 0x1a);
        At<unsigned>(voice, 0x9c) = 0;
        At<unsigned>(voice, 0x14) = state;
    }
    if (voice[0x10] != 1) {
        ::nfs::Named<StartFn>(&::nfs::audio::SettleVoices_81bed4)(voice);
        voice[0x10] = 1;
    }
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00862f00, nfs::audio::Remaining_862f00);
NFS_DIAGNOSTIC_CODE(0x00862f00, nfs::audio::Remaining_862f00);
NFS_BIND_CODE(0x00824ff0, nfs::audio::Step_824ff0);
NFS_DIAGNOSTIC_CODE(0x00824ff0, nfs::audio::Step_824ff0);
NFS_BIND_CODE(0x008262da, nfs::audio::Submit_8262da);
NFS_DIAGNOSTIC_CODE(0x008262da, nfs::audio::Submit_8262da);
NFS_BIND_CODE(0x008222a1, nfs::audio::RegisterVoiceBankSlot);
NFS_DIAGNOSTIC_CODE(0x008222a1, nfs::audio::RegisterVoiceBankSlot);
NFS_BIND_CODE(0x0081b7ae, nfs::audio::Start_81b7ae);
NFS_DIAGNOSTIC_CODE(0x0081b7ae, nfs::audio::Start_81b7ae);
NFS_BIND_CODE(0x0082621f, nfs::audio::SetLevel_82621f);
NFS_DIAGNOSTIC_CODE(0x0082621f, nfs::audio::SetLevel_82621f);
NFS_BIND_CODE(0x00825069, nfs::audio::ReadHeader_825069);
NFS_DIAGNOSTIC_CODE(0x00825069, nfs::audio::ReadHeader_825069);
NFS_BIND_CODE(0x00819875, nfs::audio::Sync_819875);
NFS_DIAGNOSTIC_CODE(0x00819875, nfs::audio::Sync_819875);
NFS_BIND_CODE(0x0081c218, nfs::audio::Advance_81c218);
NFS_DIAGNOSTIC_CODE(0x0081c218, nfs::audio::Advance_81c218);
