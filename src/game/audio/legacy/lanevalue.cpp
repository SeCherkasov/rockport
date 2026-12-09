#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/voices/voice_member_weight_tables.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_channel_map.h"
#include "game/audio/voices/voice_description_table.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int ValidateHandle_81f7cb(int handle);
}  // namespace nfs::audio



// Batch 15, nineteenth file.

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

// `fistp` rounds by the control word -- to nearest -- where a C cast would
// truncate, and the original rounds.
inline int RoundToInt(float value) {
    int answer;
    __asm__ volatile("fistpl %0" : "=m"(answer) : "t"(value) : "st");
    return answer;
}

// The original stores the product to a float slot and reads it back, so what
// reaches `fistp` has been rounded to single precision first. An unstored x87
// product would keep extended precision; this puts the store back.
inline float ToFloat(float value) {
    volatile float held = value;
    return held;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0081CDC6 -- give one of a player's lanes a new value, and push the word it
// makes down to whichever voice the lane is sounding through.
//
// cdecl, bare `ret`, three stack arguments; all three callees are bare `ret`
// as well. Nothing is answered but zero, and the two early exits.
//
// The value has two lives at once. As a number it is rounded, once, into the
// low byte of the word a voice carries at +0x1C. As a token it is compared
// against the value at 0x008C5BEC, which stands for "unset": a lane holding it
// is not a number at all, and its voice takes a byte out of a table instead.
// Both comparisons are `fucompp` read through `test ah,0x44`, whose answer
// counts an unordered pair as "not equal", so a plain `!=` matches it exactly.
//
// A lane of -1 means every lane. The two halves of the function split the same
// way twice over -- once to store, once to sound -- and the second half is not
// a loop over the first: the store walks the player's six lanes, while the
// sounding walks the voices the player currently holds, whose count is the
// byte at +0x23 of its block in the pool at 0x009C21F4 and whose numbers are
// the run of words at +0x04. The count is read afresh on every turn, because
// 0x0081F207 may change it.
//
// A named lane goes the other way: the table at 0x008C5BEA says which of the
// player's voices that lane is sounding through, six bytes per count, and
// -128 there means none.
int ApplyLaneValue_81cdc6(int handle, int lane, float value) {
    if (Global<unsigned char>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }

    using FindFn = void*(int);
    unsigned char* const self = static_cast<unsigned char*>(
        ::nfs::CodeAt<FindFn>(0x0081c131u)(handle));
    if (self == nullptr) {
        return -8;
    }
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    if (lane < -1 || lane >= kVoiceGroupChannelLimit) return -8;
#endif

    const int rounded = RoundToInt(ToFloat(value * Global<float>(NFS_AT(sharedAngleUnitsPerDegree))));
    const float unset = VoiceChannelMap::LaneUnset();
    self[0x12] = 0;

    if (lane == -1) {
        // Every lane takes the value; the equal case keeps the token itself,
        // as the original does, rather than the argument that matched it.
        const float chosen = (value == unset) ? unset : value;
        unsigned char* slot = self + 0x13c;
        for (int i = 0; i < 6; ++i) {
            *reinterpret_cast<float*>(slot) = chosen;
            slot[4] = 0;
            slot += 0x24;
        }
    } else {
        unsigned char* const slot = self + lane * 36 + 0x13c;
        if (value != unset) {
            *reinterpret_cast<float*>(slot) = value;
            slot[4] = 1;
        } else {
            *reinterpret_cast<float*>(slot) = unset;
            slot[4] = 0;
        }
    }

    using FirstFn = int(int);
    const int first = ::nfs::Named<FirstFn>(&::nfs::audio::ValidateHandle_81f7cb)(At<int>(self, 4));
    if (first < 0) {
        return 0;
    }

    unsigned char* const block =
        Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + first * 0x90;
    const short* const run = reinterpret_cast<short*>(block + 4);

    using TouchFn = int (int);

    if (lane == -1) {
        if (value == unset) {
            const unsigned mode =
                static_cast<unsigned>(Global<int>(NFS_AT(bss_009C1FDC)));
            const unsigned char* const table =
                Table(::nfs::audio::PrimaryVoiceMemberWeights()) + (block[0x23] + mode * 6u) * 6u;
            for (int i = 0; i < static_cast<int>(block[0x23]); ++i) {
                unsigned char* const pool =
                    Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
                const int which = run[i];
                *reinterpret_cast<short*>(pool + which * 0x90 + 0x1c) =
                    static_cast<short>(table[i] << 8);
                ::nfs::audio::VoiceDescriptionTable::ReloadBackingLevelsRaw(which);
            }
        } else {
            // The count here comes off the player, not off its block.
            const unsigned char* const table =
                Table(::nfs::audio::SecondaryVoiceMemberWeights()) + self[0x16] * 6u;
            for (int i = 0; i < static_cast<int>(block[0x23]); ++i) {
                unsigned char* const pool =
                    Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
                const int which = run[i];
                *reinterpret_cast<short*>(pool + which * 0x90 + 0x1c) =
                    static_cast<short>((table[i] << 8) + rounded);
                ::nfs::audio::VoiceDescriptionTable::ReloadBackingLevelsRaw(which);
            }
        }
        return 0;
    }

    const unsigned count = block[0x23];
    const int mapped = VoiceChannelMap::Read(count, static_cast<unsigned>(lane));
    // The original reads the voice number before this test and throws it away
    // when the lane sounds through none; the read has no effect and is dropped.
    if (mapped == -128) {
        return 0;
    }

    const int which = run[mapped];
    unsigned char* const voice =
        Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + which * 0x90;

    if (value != unset) {
        *reinterpret_cast<short*>(voice + 0x1c) = static_cast<short>(rounded);
    } else {
        const unsigned mode = static_cast<unsigned>(Global<int>(NFS_AT(bss_009C1FDC)));
        *reinterpret_cast<short*>(voice + 0x1c) = static_cast<short>(
            Table(::nfs::audio::PrimaryVoiceMemberWeights())[(count + mode * 6u) * 6u + mapped] << 8);
    }
    ::nfs::audio::VoiceDescriptionTable::ReloadBackingLevelsRaw(which);
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081cdc6, nfs::audio::ApplyLaneValue_81cdc6);
NFS_DIAGNOSTIC_CODE(0x0081cdc6, nfs::audio::ApplyLaneValue_81cdc6);
