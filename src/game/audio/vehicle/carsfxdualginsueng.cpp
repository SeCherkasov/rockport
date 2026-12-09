#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/streams/ginsu_synth_data.h"
#include "game/audio/streams/voice_stream_configuration.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/vehicle/carsfx_dualginsueng.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep16 {
}  // namespace nfs::sweep16



// CARSFX_DualGinsuEng, zEAXSound2.obj.

// 0x004EEA00 -- slot 16 of vtable_00899610.
//
// thiscall, no stack arguments, bare `ret` at 0x004EECF9. The other way out is
// the tail jump to 0x0081BCD9 at 0x004EECF0, written here as a call: the
// target takes nothing and the two forms differ only in who does the `ret`.
//
// The body publishes the same five settings onto two sinks -- the one at +0x68
// and the one at +0x80 -- from one reading block at +0x10 and two tables at
// +0x40 and +0x44. Nothing happens at all while the byte at +0x4C is clear.
//
// What is read once and kept for both halves:
//   the fifteen-bit fraction  (self->+0x10)->+0x04 & 0x7FFF, or zero when
//   there is no block; `ceiling`, the smaller of _ftol of the float at +0x7C
//   of the table at +0x40 and the fifteen bits at the top of the block's
//   +0x08; and `carried`, the word that goes to 0x004E1CD0 twice -- the bits
//   of +0x84 normally, the bits of +0x64 when +0x84 is the smaller of the two.
//   The same comparison sets `ratio` to their quotient instead of one.
//
// Comparison at 0x004EEA82 is `test ah,0x5` with `jp` over the divide, so the
// divide runs on `+0x84 < +0x64` and a non-number takes the same path as
// greater-or-equal.
//
// Each half then computes three levels -- +0xC8 of the table at +0x44 shifted
// down eight, the fraction against +0x3C (first half) or +0x40 (second) of the
// table at +0x40 shifted down fifteen and then eight, and the fraction against
// +0xC4 of the table at +0x44 shifted down twenty-three -- clamps each to
// 0..0x7F and hands them to 0x0081D7EF, 0x0081E3CB and 0x0081E318. The middle
// one is published at +0x88 (first half) or +0x8C (second) twice: the original
// stores it before the clamp and again after, and both stores are kept.
//
// Between them 0x0081E557 gets the low sixteen bits of the block's first word,
// but only while 0x00911FA8's +0x24->+0x24 is set; 0x0081E4BE gets _ftol of
// `ratio` times +0x3C times 4096.0f; and 0x0081E469 gets `ceiling`.
//
// The one piece of real arithmetic sits between the halves: when the thing at
// +0x58 has both a +0x24 and a +0x28, +0x84 becomes
//   (float)(+0x58)->+0x24  /  0x004E14C0((+0x58)->+0x28, (+0x58)->+0x40 + 0.5f)
// times `ratio` times 120.0f; with either missing the quotient is replaced by
// the zero at 0x00890968. 0x004E14C0 leaves its answer on the register stack,
// so it is declared wide and nothing rounds it on the way into the divide.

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
// 0x004E14C0 -- thiscall, one stack argument, `ret 0x4`; its first instruction
// reads `[ecx+0x10]`, so the object is real. The argument is a float, and the
// answer is left on the register stack.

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
    void* const block = static_cast<CARSFX_DualGinsuEng*>(self)->field_10;
    if (block == nullptr) {
        return 0;
    }
    if (At<void*>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kWorld)), 0x24), 0x24) == nullptr) {
        return 0;
    }
    return At<int>(block, 0x00) & 0xffff;
}

}  // namespace

void NFS_THISCALL CARSFX_DualGinsuEng_SetGinsuParams(void* self) {
    auto* const dualginsueng = static_cast<CARSFX_DualGinsuEng*>(self);
    if (dualginsueng->field_4c == 0) {
        return;
    }

    void* const block = dualginsueng->field_10;

    int fraction = 0;
    if (block != nullptr) {
        fraction = At<int>(block, 0x04) & 0x7fff;
    }

    void* const shape = dualginsueng->field_40;
    int level = At<int>(shape, 0x3c) * fraction;
    level >>= 15;

    int ceiling = 0;
    if (block != nullptr) {
        ceiling = (At<int>(block, 0x08) >> 16) & 0x7fff;
    }

    const int truncated = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(At<float>(shape, 0x7c)));
    const int reading = (truncated < ceiling) ? truncated : ceiling;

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

    void* const table = dualginsueng->field_44;
    int gain = ClampLevel(At<int>(table, 0xc8) >> 8);

    level >>= 8;
    dualginsueng->field_88 = level;
    level = ClampLevel(level);
    dualginsueng->field_88 = level;

    int spread = ClampLevel((At<int>(table, 0xc4) * fraction) >> 0x17);

    ::nfs::audio::AudioLibraryMutex::Enter();

    void* sink = dualginsueng->field_68;
    ::nfs::audio::VoiceDescriptionTable::SetGroupLevel(reinterpret_cast<int>(sink), dualginsueng->field_88);
    ::nfs::audio::VoiceDescriptionTable::SetGroupSingleFollowerWords(reinterpret_cast<int>(dualginsueng->field_68), BlockKey(self),
                                          0);
    ::nfs::audio::VoiceDescriptionTable::SetGroupBalance(
        reinterpret_cast<int>(dualginsueng->field_68),
        ::nfs::math::IntegerConversion::ToInt32(
            static_cast<long double>(ratio) *
            static_cast<long double>(dualginsueng->field_3c) *
            static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kFullScale)))));
    ::nfs::audio::VoiceDescriptionTable::DispatchGroupArgument(reinterpret_cast<int>(dualginsueng->field_68), reading);
    ::nfs::audio::VoiceDescriptionTable::SetGroupMemberByte(reinterpret_cast<int>(dualginsueng->field_68), gain);
    ::nfs::audio::VoiceDescriptionTable::SetGroupSlotLevel(
        reinterpret_cast<int>(dualginsueng->field_68), 0, spread);

    VoiceStreamConfiguration::UpdateFrequency(static_cast<VoiceStreamWorkspace*>(dualginsueng->field_58), carried, kSixty);

    void* const source = dualginsueng->field_58;
    const int count = At<int>(source, 0x24);
    long double value;
    if (count != 0 && At<void*>(source, 0x28) != nullptr) {
        volatile float at =
            static_cast<float>(static_cast<long double>(At<float>(source, 0x40)) +
                               static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kHalf))));
        const long double answer = GinsuSynthData::CyclePeriod(static_cast<GinsuSynthData*>(
            At<void*>(source, 0x28)), at);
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

    void* const shapeAgain = dualginsueng->field_40;
    void* const tableAgain = dualginsueng->field_44;
    gain = ClampLevel(At<int>(tableAgain, 0xc8) >> 8);

    int second = At<int>(shapeAgain, 0x40) * fraction;
    second >>= 15;
    second >>= 8;
    dualginsueng->field_8c = second;
    second = ClampLevel(second);
    dualginsueng->field_8c = second;

    spread = ClampLevel((At<int>(tableAgain, 0xc4) * fraction) >> 0x17);

    sink = dualginsueng->field_80;
    ::nfs::audio::VoiceDescriptionTable::SetGroupLevel(reinterpret_cast<int>(sink), second);
    ::nfs::audio::VoiceDescriptionTable::SetGroupSingleFollowerWords(reinterpret_cast<int>(dualginsueng->field_80), BlockKey(self),
                                          0);
    ::nfs::audio::VoiceDescriptionTable::SetGroupBalance(
        reinterpret_cast<int>(dualginsueng->field_80),
        ::nfs::math::IntegerConversion::ToInt32(
            static_cast<long double>(ratio) *
            static_cast<long double>(dualginsueng->field_3c) *
            static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kFullScale)))));
    ::nfs::audio::VoiceDescriptionTable::DispatchGroupArgument(reinterpret_cast<int>(dualginsueng->field_80), reading);
    ::nfs::audio::VoiceDescriptionTable::SetGroupMemberByte(reinterpret_cast<int>(dualginsueng->field_80), gain);
    ::nfs::audio::VoiceDescriptionTable::SetGroupSlotLevel(
        reinterpret_cast<int>(dualginsueng->field_80), 0, spread);

    VoiceStreamConfiguration::UpdateFrequency(static_cast<VoiceStreamWorkspace*>(dualginsueng->field_70), carried, kSixty);

    ::nfs::audio::AudioLibraryMutex::Leave();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004eea00, nfs::audio::CARSFX_DualGinsuEng_SetGinsuParams);
NFS_DIAGNOSTIC_CODE(0x004eea00, nfs::audio::CARSFX_DualGinsuEng_SetGinsuParams);
