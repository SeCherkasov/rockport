#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/streams/ginsu_synth_data.h"
#include "game/audio/streams/voice_stream_configuration.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/vehicle/carsfx_singleginsueng.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep16 {
}  // namespace nfs::sweep16



// 0x004EE820 -- CARSFX_SingleGinsuEng::SetGinsuParams, slot 16 of
// vtable_008995C8, 471 bytes. thiscall, no stack arguments, bare `ret` at
// three exits. Of zEAXSound2.obj.
//
// It is the one-sink form of audio/voicemix4eea00.cpp (0x004EEA00), and every
// note there about the fraction, the ratio, the three levels, the two stores
// of the middle one and the wide answer of 0x004E14C0 holds here. Three
// things are its own:
//
//   * there is one sink, the one at +0x68, and no second half;
//   * there is no ceiling. The dual form takes the smaller of _ftol of the
//     float at +0x7C of the table at +0x40 and the fifteen bits at the top of
//     the block's +0x08; this one reads the block's +0x08 nowhere at all and
//     hands 0x0081E469 the truncation as it stands;
//   * the closing mark 0x0081BCD9 is called BEFORE 0x004E1CD0 and before
//     +0x84 is worked out, not after -- the whole ramp below sits outside the
//     scope the two marks bracket.
//
// The comparison at 0x004EE866 is `test ah,0x5` with `jp` over the divide, so
// the divide runs on `+0x84 < +0x64` and a non-number takes the same path as
// greater-or-equal.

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

// 0x0081D7EF, 0x0081E4BE, 0x0081E469, 0x0081E3CB -- cdecl, two arguments,
// bare `ret`.
using SetFn = void(void* sink, int value);
// 0x0081E557, 0x0081E318 -- cdecl, three arguments, bare `ret`.
// 0x0081E318 answers with the body's type; the other seats keep theirs.
// 0x0081BCCB, 0x0081BCD9 -- cdecl, no arguments; the scope markers.
using MarkFn = int ();
// 0x004E14C0 -- thiscall, one stack argument, `ret 0x4`. The argument is a
// float and the answer is left on the register stack.

constexpr auto kWorld = NFS_DATA_LOCATION(bss_00911FA8);
constexpr auto kFullScale = NFS_DATA_LOCATION(rdata_00899088);  // 4096.0f
constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);       // 0.5f
constexpr auto kSpan = NFS_DATA_LOCATION(sharedFloat120);       // 120.0f
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);       // 0.0f
constexpr unsigned kSixty = 0x42700000u;      // 60.0f, an immediate

inline int ClampLevel(int value) {
    if (value < 0) {
        return 0;
    }
    if (value > 0x7f) {
        return 0x7f;
    }
    return value;
}



// The low sixteen bits of the block's first word, gated on the world.
inline int BlockKey(void* self) {
    void* const block = At<void*>(self, 0x10);
    if (block == nullptr) {
        return 0;
    }
    if (At<void*>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kWorld)), 0x24), 0x24) == nullptr) {
        return 0;
    }
    return At<int>(block, 0x00) & 0xffff;
}

}  // namespace

void NFS_THISCALL CARSFX_SingleGinsuEng_SetGinsuParams(void* self) {
    auto* const singleginsueng = static_cast<CARSFX_SingleGinsuEng*>(self);
    if (singleginsueng->field_4c == 0) {
        return;
    }

    void* const block = singleginsueng->field_10;

    int fraction = 0;
    if (block != nullptr) {
        fraction = At<int>(block, 0x04) & 0x7fff;
    }

    void* const shape = singleginsueng->field_40;
    int level = At<int>(shape, 0x3c) * fraction;
    level >>= 15;

    unsigned carried = At<unsigned>(self, 0x84);
    float ratio = 1.0f;
    if (At<float>(self, 0x84) < At<float>(self, 0x64)) {
        const long double wide =
            static_cast<long double>(At<float>(self, 0x84)) /
            static_cast<long double>(At<float>(self, 0x64));
        carried = At<unsigned>(self, 0x64);
        volatile float rounded = static_cast<float>(wide);
        ratio = rounded;
    }

    void* const table = singleginsueng->field_44;
    const int gain = ClampLevel(At<int>(table, 0xc8) >> 8);

    level >>= 8;
    singleginsueng->field_88 = level;
    level = ClampLevel(level);
    singleginsueng->field_88 = level;

    const int spread = ClampLevel((At<int>(table, 0xc4) * fraction) >> 0x17);

    ::nfs::audio::AudioLibraryMutex::Enter();

    ::nfs::audio::VoiceDescriptionTable::SetGroupLevel(
        reinterpret_cast<int>(singleginsueng->field_68), singleginsueng->field_88);
    ::nfs::audio::VoiceDescriptionTable::SetGroupSingleFollowerWords(reinterpret_cast<int>(singleginsueng->field_68), BlockKey(self),
                                          0);
    ::nfs::audio::VoiceDescriptionTable::SetGroupBalance(
        reinterpret_cast<int>(singleginsueng->field_68),
        ::nfs::math::IntegerConversion::ToInt32(
            static_cast<long double>(ratio) *
            static_cast<long double>(singleginsueng->field_3c) *
            static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kFullScale)))));
    ::nfs::audio::VoiceDescriptionTable::DispatchGroupArgument(
        reinterpret_cast<int>(singleginsueng->field_68),
        ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(At<float>(singleginsueng->field_40, 0x7c))));
    ::nfs::audio::VoiceDescriptionTable::SetGroupMemberByte(reinterpret_cast<int>(singleginsueng->field_68), gain);
    ::nfs::audio::VoiceDescriptionTable::SetGroupSlotLevel(
        reinterpret_cast<int>(singleginsueng->field_68), 0, spread);

    // 0x004EE97A. The scope closes here, ahead of everything below.
    ::nfs::audio::AudioLibraryMutex::Leave();

    VoiceStreamConfiguration::UpdateFrequency(static_cast<VoiceStreamWorkspace*>(singleginsueng->field_58), carried, kSixty);

    void* const source = singleginsueng->field_58;
    const int count = At<int>(source, 0x24);
    long double value;
    if (count != 0 && At<void*>(source, 0x28) != nullptr) {
        volatile float at = static_cast<float>(
            static_cast<long double>(At<float>(source, 0x40)) +
            static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kHalf))));
        const long double answer =
            GinsuSynthData::CyclePeriod(static_cast<GinsuSynthData*>(At<void*>(source, 0x28)), at);
        volatile float whole = static_cast<float>(count);
        value = static_cast<long double>(whole) / answer;
    } else {
        value = static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero)));
    }

    {
        volatile float published = static_cast<float>(
            value * static_cast<long double>(ratio) *
            static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kSpan))));
        At<float>(self, 0x84) = published;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ee820, nfs::audio::CARSFX_SingleGinsuEng_SetGinsuParams);
NFS_DIAGNOSTIC_CODE(0x004ee820, nfs::audio::CARSFX_SingleGinsuEng_SetGinsuParams);
