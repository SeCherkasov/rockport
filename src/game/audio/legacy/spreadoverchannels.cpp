#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/state/audio_clock_state.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_channel_map.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/voices/parameter_glide.h"
#include "game/audio/nodes/audio_node_list.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/field.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



namespace nfs::audio {

namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline T ReadAt(unsigned address) {
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address),
                     sizeof value);
    return value;
}

inline void StoreFloat(void* base, int offset, float value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

// 0x0081D5C5 opens `fld DWORD PTR ds:0x890968` and then `mov [esi+0x8],eax`
// without ever writing esi -- the channel comes in that register, and both of
// its call sites in 0x0081D5F2 set it with `lea` right before the call. This is
// the thunk for that: one argument stays on the stack, the last one goes to esi.
NFS_PASS_ESI_CDECL_R(1, void, SetChannelLevel, (float, void*), 0x0081d5c5u)

}  // namespace

// 0x0081BDB2. Starts the same figure on all six channels of one record, each
// with its own falloff, and answers 0, -8 (no such record) or -10 (nothing
// running).
//
// A count of zero or less is not a spread at all: the whole thing turns into
// one call to 0x0081D5F2 with -1 for the channel, which is that function's own
// way of saying "all six", and its answer is passed straight out. The figure
// handed over is the same product this function would otherwise have spread.
//
// Otherwise six channel blocks of 0x24 bytes each, starting at record+0x15C,
// are walked. Every block is measured against the constant at 0x00890968, and
// the comparison is written the way the original writes it: `fucompp` with
// `test ah,0x44` and `jnp`, which takes the jump only when the two are equal --
// so an unordered pair counts as different, which is what `!=` means in C++ as
// well.
//
// The step per block is `0x0089096C / count` and the figure is
// `count_argument * 0x00890BF0`, both worked out once before the loop; the
// original keeps them in its frame at -8 and -4 and reads -4 twice, once as a
// float to compute with and once as four bytes to copy into the block at -4.
// Those four bytes are the same bits, and they are taken here by copying the
// object rather than by reading the same place through a second type: that is
// the difference between a value and undefined behaviour at -O3.
//
// The block's own field at +0 is written twice on purpose -- first the
// difference, then that difference scaled -- and a barrier stands between the
// two, because nothing between them reads the field and the compiler would
// otherwise be free to drop the first store. The original makes it, so we make
// it.
//
// 0x00819648 and 0x0081962E both end on `ret 4` and are reached with the list
// head 0x009C1B5C in ecx: thiscall, one argument.
int SpreadOverChannels_81bdb2(int recordId, int count, int amount) {
    if (ReadAt<unsigned char>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }

    unsigned char* const record =
        ::nfs::CodeAt<unsigned char*(int)>(0x0081c131u)(recordId);
    if (record == nullptr) {
        return -8;
    }

    const float figure = float(amount) * ReadAt<float>(NFS_AT(earlySharedFloatOneOver127));

    if (count <= 0) {
        return ::nfs::CodeAt<int(int, int, float)>(0x0081d5f2u)(recordId, -1,
                                                                figure);
    }

    const float step = ReadAt<float>(NFS_AT(sharedUnitAndBaseInterface)) / float(count);
    const float zero = ReadAt<float>(NFS_AT(sharedFloatZero));

    unsigned figureBits;
    __builtin_memcpy(&figureBits, &figure, sizeof figureBits);

    unsigned char* block = record + 0x15c;
    for (int turn = 0; turn < 6; ++turn) {
        if (Read<float>(block, 0) != zero) {
            ::nfs::audio::AudioNodeList::Unlink(
                reinterpret_cast<void*>(NFS_AT(bss_009C1B5C)), block - 0x14);
        }

        const float difference = figure - Read<float>(block, -0x18);
        StoreFloat(block, 0, difference);
        __asm__ volatile("" ::: "memory");

        ::nfs::StoreWord(block, -0x4, figureBits);
        // List membership follows the stored f32 step, not a wider x87 product.
        // Native FSTP/FLD can turn a nonzero product into zero before this test.
        auto* const storedStep = reinterpret_cast<volatile float*>(block);
        *storedStep = difference * step * ReadAt<float>(NFS_ADDR(::nfs::audio::AudioUpdateRate()));

        if (*storedStep != zero) {
            ::nfs::StoreWord(block, -0x8, block - 0x20);
            ::nfs::StoreWord(block, -0xc,
                reinterpret_cast<unsigned>(&AudioParameterGlide::Tick));
            ::nfs::audio::AudioNodeList::PushFront(
                reinterpret_cast<void*>(NFS_AT(bss_009C1B5C)), block - 0x14);
        }

        block += 0x24;
    }

    return 0;
}

// 0x0081D5F2. Puts one figure on one channel of one record -- or on all six,
// when the channel is -1 -- and then does the same to whatever the record's own
// entry at +0x04 points at in the table behind 0x009C21F4.
//
// The first half is the six-or-one choice. The channel blocks are the same
// 0x24-byte ones as next door, at record+0x13C plus 0x24 each; the original
// reaches the single one with `lea esi,[ebx+eax*4+0x13c]` off `eax = 9*channel`,
// which is the same 0x24 stride written as a multiply. The figure goes to
// 0x0081D5C5, which takes the block in esi.
//
// The second half starts from 0x0081F7CB's answer for the record's +0x04. A
// negative answer ends the function. A non-negative one is an index into the
// 0x90-byte rows behind 0x009C21F4.
//
// For channel -1 that row's byte at +0x23 is a count and the words from +0x04
// are indices of further rows: each row whose float at +0x38 differs from the
// figure gets the figure, gets 0x0090BD14 times the figure at +0x48, and is
// announced through 0x0081D7A4.
//
// For a named channel the same row is reached through the table of six-byte
// entries at 0x008C5BEA -- three words per count value, picked by the count at
// +0x23 and the channel -- and -128 in that table means there is nothing for
// this pair. The row found that way is cleared at +0x30 first and then gets the
// same three steps.
//
// The answer is 0 on every path that gets past the two refusals, whichever half
// ran and whether or not it did anything.
int SetChannelFigure_81d5f2(int recordId, int channel, float figure) {
    if (ReadAt<unsigned char>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }

    unsigned char* const record =
        ::nfs::CodeAt<unsigned char*(int)>(0x0081c131u)(recordId);
    if (record == nullptr) {
        return -8;
    }
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    if (channel < -1 || channel >= kVoiceGroupChannelLimit) return -8;
#endif

    if (channel == -1) {
        unsigned char* block = record + 0x13c;
        for (int turn = 0; turn < 6; ++turn) {
            SetChannelLevel(figure, block);
            block += 0x24;
        }
    } else {
        SetChannelLevel(figure, record + 0x24 * unsigned(channel) + 0x13c);
    }

    const int found =
        ::nfs::CodeAt<int(unsigned)>(0x0081f7cbu)(Read<unsigned>(record, 0x04));
    if (found < 0) {
        return 0;
    }

    unsigned char* const table = ReadAt<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
    unsigned char* const row = table + 0x90u * unsigned(found);
    const unsigned char count = Read<unsigned char>(row, 0x23);

    if (channel == -1) {
        for (unsigned taken = 0; taken < count; ++taken) {
            const int named = Read<short>(row, int(0x04 + 2u * taken));
            unsigned char* const other = table + 0x90u * unsigned(named);
            if (figure != Read<float>(other, 0x38)) {
                StoreFloat(other, 0x38, figure);
                StoreFloat(other, 0x48, ReadAt<float>(NFS_ADDR(AudioVoiceLaneState().levelScale)) * figure);
                ::nfs::Named<void(int)>(&::nfs::audio::VoiceDescriptionTable::PublishSlots)(named);
            }
        }
        return 0;
    }

    const int slot = VoiceChannelMap::Read(count, static_cast<unsigned>(channel));
    if (slot == -128) {
        return 0;
    }

    const int named = Read<short>(row, int(0x04 + 2u * unsigned(slot)));
    unsigned char* const other = table + 0x90u * unsigned(named);
    StoreFloat(other, 0x30, 0.0f);
    if (figure != Read<float>(other, 0x38)) {
        StoreFloat(other, 0x38, figure);
        StoreFloat(other, 0x48, ReadAt<float>(NFS_ADDR(AudioVoiceLaneState().levelScale)) * figure);
        ::nfs::Named<void(int)>(&::nfs::audio::VoiceDescriptionTable::PublishSlots)(named);
    }
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081bdb2, nfs::audio::SpreadOverChannels_81bdb2);
NFS_DIAGNOSTIC_CODE(0x0081bdb2, nfs::audio::SpreadOverChannels_81bdb2);
NFS_BIND_CODE(0x0081d5f2, nfs::audio::SetChannelFigure_81d5f2);
NFS_DIAGNOSTIC_CODE(0x0081d5f2, nfs::audio::SetChannelFigure_81d5f2);
