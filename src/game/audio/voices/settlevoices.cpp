#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/voices/voice_member_weight_tables.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/voices/voice_channel_map.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/voices/voice_group_playback.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int ValidateHandle_81f7cb(int handle);
}  // namespace nfs::audio
namespace nfs::sweep16 {
}  // namespace nfs::sweep16



// SettleVoices, EA library unit 19.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

inline const unsigned char* Table(unsigned address) {
    const unsigned char* place = reinterpret_cast<const unsigned char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

inline int ReadVoiceLane(unsigned count, unsigned index) {
    static_assert(2 + 6 * 255 + 254 < sizeof(AudioVoiceLaneStorage));
    const auto* bytes = reinterpret_cast<const volatile unsigned char*>(&AudioVoiceLaneState());
    const unsigned char lane = bytes[2 + count * 6 + index];
    return __builtin_bit_cast(signed char, lane);
}

inline void CopyWords(void* to, const void* from, unsigned words) {
    void* d = to;
    const void* s = from;
    __asm__ volatile("rep movsl" : "+D"(d), "+S"(s), "+c"(words) : : "memory");
}

// `fistp` rounds by the control word -- to nearest, as the game leaves it --
// where a C cast would truncate. The original rounds, so this does.
inline int RoundToInt(float value) {
    int answer;
    __asm__ volatile("fistpl %0" : "=m"(answer) : "t"(value) : "st");
    return answer;
}

// The original stores the product to a float slot and reads it back, so the
// value that reaches `fistp` has been rounded to single precision. On x87 an
// unstored product keeps extended precision, and this puts the store back.
inline float ToFloat(float value) {
    volatile float held = value;
    return held;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0081BED4 -- hand a player's current settings down to the voices it is
// sounding, and mark it settled.
//
// cdecl, bare `ret`, one stack argument, nothing answered -- neither caller
// (0x0081C334, 0x0081C81F) reads eax after the call.
//
// The voices live in the pool at 0x009C21F4, 0x90 bytes apiece, and the
// player's own are named by a run of words that starts one word past its first
// voice: `first * 0x90 + 4`, stepping two bytes a voice. The count is the byte
// at +0x16.
//
// Which of the player's settings a voice takes is not the voice's number but a
// lane, read as a signed byte at 0x0090BCEA + 6 * count + index. Counts
// above six reach live neighbouring settings. A lane is 0x24 bytes at
// +0x13C of the player.
//
// Two passes go over the same run. The first copies the curve at +0x104 into
// each voice's own at +0x64 (as many words as 0x0090BD18 says), sets the
// voice's level at +0x38 from the lane and its scaled twin at +0x48, and tells
// 0x0081D7A4. The second, skipped for a player marked at +0x12, writes the
// voice's word at +0x1C: a lane still holding the unset value at 0x008C5BE8
// takes a byte out of the table at 0x008C5CAA, and any other lane is scaled
// and rounded into the low byte, with a byte of 0x008C5D3A above it when the
// lane's flag at +0x04 is clear.
//
// The unset test is `fucompp` with `test ah,0x44` / `jp`, whose answer is "not
// equal" for an unordered pair as well, so a plain `!=` matches it exactly.
void SettleVoices_81bed4(void* player) {
    unsigned char* const self = static_cast<unsigned char*>(player);
    const volatile unsigned char& voiceCount = self[0x16];

    At<int>(self, 4) = ::nfs::audio::VoiceGroupPlayback::Start(
        At<int>(self, 8), self + 0x14, self + 0x1c, self + 0xec);

    using FirstFn = int(int);
    const int first = ::nfs::Named<FirstFn>(&::nfs::audio::ValidateHandle_81f7cb)(At<int>(self, 4));

    using TouchFn = void(int);
    // 0x0081F207 answers in eax; the named seat drops it.
    using Touch81f207Fn = int(int);

    {
        unsigned step = static_cast<unsigned>(first) * 0x90u + 4u;
        for (unsigned i = 0; i < voiceCount; ++i) {
            unsigned char* const pool = Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
            const int which = *reinterpret_cast<short*>(pool + step);
            unsigned char* const voice = pool + which * 0x90;

            const int lane = ReadVoiceLane(voiceCount, i);
            unsigned char* const values = self + lane * 36 + 0x13c;

            const int wide = Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount));
            if (wide > 0) {
                CopyWords(*reinterpret_cast<void**>(voice + 0x64),
                          At<void*>(self, 0x104), static_cast<unsigned>(wide));
            }

            const float level = *reinterpret_cast<float*>(values + 8);
            *reinterpret_cast<float*>(voice + 0x38) = level;
            *reinterpret_cast<float*>(voice + 0x48) =
                level * Global<float>(NFS_ADDR(AudioVoiceLaneState().levelScale));

            ::nfs::Named<TouchFn>(&::nfs::audio::VoiceDescriptionTable::PublishSlots)(which);
            step += 2;
        }
    }

    if (self[0x12] == 0) {
        // Pan table bases hold the entry count; the lane and back-edge
        // loads still use the current count byte (81C01F and 81C09C).
        const unsigned count = voiceCount;
        unsigned step = static_cast<unsigned>(first) * 0x90u + 4u;
        for (unsigned i = 0, limit = count; i < limit; limit = voiceCount) {
            unsigned char* const pool = Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
            const int which = *reinterpret_cast<short*>(pool + step);
            unsigned char* const voice = pool + which * 0x90;

            const int lane = ReadVoiceLane(voiceCount, i);
            unsigned char* const values = self + lane * 36 + 0x13c;

            const float held = *reinterpret_cast<float*>(values);
            if (held != VoiceChannelMap::SettleUnset()) {
                const int rounded =
                    RoundToInt(ToFloat(held * Global<float>(NFS_AT(sharedAngleUnitsPerDegree))));
                short word = static_cast<short>(rounded);
                if (values[4] == 0) {
                    word = static_cast<short>(
                        (Table(::nfs::audio::SecondaryVoiceMemberWeights())[count * 6u + i] << 8) + rounded);
                }
                *reinterpret_cast<short*>(voice + 0x1c) = word;
            } else {
                *reinterpret_cast<short*>(voice + 0x1c) = static_cast<short>(
                    Table(::nfs::audio::PrimaryVoiceMemberWeights())[count * 6u + i] << 8);
            }

            ::nfs::audio::VoiceDescriptionTable::ReloadBackingLevelsRaw(which);
            step += 2;
            ++i;
        }
    }

    if (At<int>(self, 0x118) != 0) {
        VoiceDescriptionTable::ApplyIndexedGroupValue(
            At<int>(self, 4), reinterpret_cast<int>(self + 0x108));
    }
    self[0x10] = 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081bed4, nfs::audio::SettleVoices_81bed4);
NFS_DIAGNOSTIC_CODE(0x0081bed4, nfs::audio::SettleVoices_81bed4);
