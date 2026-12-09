#include "game/text/game_language.h"
#include "game/string/string.h"
#include "core/hook.h"

// 0x006541B0, named PrintToString in data/symbols.txt. Lay a duration out as
// text: hours, minutes, seconds and hundredths, with the separators the
// current language wants.
//
// cdecl, six stack arguments, bare `ret`, nothing for the caller. One caller,
// 0x006547A0.
//
// Which fields appear is decided by the leading non-zero one, and each of the
// four cases has its own template and its own set of separators:
//
//   hours    "00:00:00"  -- hours, minutes, seconds; the hundredths are lost
//   minutes  "00:00.00"  -- minutes, seconds, hundredths
//   seconds  "00.00"     -- seconds, hundredths
//   neither  "0.00"      -- hundredths alone, behind a fixed zero
//
// The language comes from 0x0056BB20 (the word at 0x008F41C0) and is turned
// into a case through a byte table of thirteen entries; anything outside that
// range takes the same case as most of the languages do. The four byte tables
// stand at 0x00654698, 0x006546BC, 0x006546DC and 0x006546FC and are written
// out here rather than read, because they are the switch and not data the
// body walks.
//
// The flags, as the four blocks use them:
//
//   0x01  negative -- a '-' goes in front
//   0x02  a '+' goes in front instead, when 0x01 is clear
//   0x04  fill the template with digits; without it the dashed twin is taken
//         and the digits are written over it all the same
//   0x08  when room is made for the sign, keep the last character; without it
//         the string loses its last character rather than growing
//   0x10  drop the last three characters -- the hundredths and their
//         separator. Only the three lower blocks look at it.
//
// Room for the sign is made by copying the string one place to the right, and
// only when the leading field is above nine: at nine and below its tens place
// is a space already and the sign can simply be written over it.
//
// The leading field is the only one padded with a space; every field after it
// is padded with a zero.
//
// One thing is the original's own and is written out as it stands. In the
// hours block the French template is "00h00'00", whose minute and second
// places are 3..4 and 6..7 like every other eight-character template -- but
// that case alone leaves the two offsets at 4 and 7, so the minutes land on
// 4..5 and the seconds on 7..8, the second of which is the terminator. Every
// other language in that block moves them down to 3 and 6. The bytes say 4
// and 7 and that is what stands here.

namespace nfs::str {
namespace {

struct DurationText {
    const char* digits;
    const char* dashes;

    constexpr const char* Select(bool filled) const {
        return filled ? digits : dashes;
    }
};

constexpr DurationText kColonTriplet{"00:00:00", "--:--:--"};

struct HourStyle {
    DurationText text;
    unsigned minuteOffset;
    unsigned secondOffset;
};

constexpr HourStyle kHourStyles[] = {
    {{"00h00'00", "--h--'--"}, 4, 7},
    {{"00.00.00", "--.--.--"}, 3, 6},
    {kColonTriplet, 3, 6},
};
constexpr DurationText kMinuteStyles[] = {
    {"00'00\"00", "--'--\"--"},
    kColonTriplet,
    {"00:00,00", "--:--,--"},
    {"00.00,00", "--.--,--"},
    {"00:00.00", "--:--.--"},
};
constexpr DurationText kSecondStyles[] = {
    {"00\"00", "--\"--"},
    {"00:00", "--:--"},
    {"00,00", "--,--"},
    {"00.00", "--.--"},
};
constexpr DurationText kFractionStyles[] = {
    {"0\"00", "0\"--"},
    {"0:00", "0:--"},
    {"0,00", "0,--"},
    {"0.00", "0.--"},
};

// The leading field: two digits ending at `base + 1`, and a value below ten
// leaves a space where its tens digit would be.
void PadTwo(char* base, int value) {
    char* at = base + 1;
    int left = value;
    for (int i = 0; i < 2; ++i) {
        const int digit = left % 10;
        const int rest = left / 10;
        if (digit == 0 && left < 10) {
            *at = ' ';
        } else {
            *at = static_cast<char>(0x30 + digit);
        }
        --at;
        left = rest;
    }
}

// Every field after the leading one: two digits ending at `units`, zero
// padded.
void PlainTwo(char* units, int value) {
    char* at = units;
    int left = value;
    for (int i = 0; i < 2; ++i) {
        const int digit = left % 10;
        left = left / 10;
        *at = static_cast<char>(0x30 + digit);
        --at;
    }
}

// Shift what has been written one place to the right so the sign has a place
// of its own. The length is taken before the copy, and the character dropped
// is the last one of the original string.
void MakeRoomForSign(char* out, char* scratch, bool keepLast) {
    const unsigned length = Length(out);
    Copy(scratch, out);
    if (!keepLast) {
        scratch[length - 1] = '\0';
    }
    Copy(out + 1, scratch);
}

unsigned Pick(const unsigned char* table, unsigned index, unsigned fallback) {
    return index <= 0xcu ? table[index] : fallback;
}

}  // namespace

void PrintToString_6541b0(char* out, unsigned flags, int hours, int minutes,
                          int seconds, int hundredths) {
    static const unsigned char kHours[13] = {0, 2, 2, 2, 2, 1, 1,
                                             2, 2, 2, 2, 2, 1};
    static const unsigned char kMinutes[13] = {0, 1, 4, 4, 2, 3, 3,
                                               4, 4, 4, 4, 2, 3};
    static const unsigned char kSeconds[13] = {0, 1, 3, 3, 2, 2, 2,
                                               3, 3, 3, 3, 2, 2};

    const bool keepLast = ((flags >> 3) & 1u) != 0u;
    const bool filled = (flags & 0x4u) != 0u;
    const unsigned negative = flags & 0x1u;

    char scratch[32];

    if (hours != 0) {
        const unsigned index = ::nfs::text::GameLanguage::Current() - 1u;
        const HourStyle& style = kHourStyles[Pick(kHours, index, 2u)];
        Copy(out, style.text.Select(filled));
        PadTwo(out, hours);
        PlainTwo(out + style.minuteOffset + 1, minutes);
        PlainTwo(out + style.secondOffset + 1, seconds);

        if ((negative != 0u || (flags & 0x2u) != 0u) && hours > 9) {
            MakeRoomForSign(out, scratch, keepLast);
        }
    } else if (minutes != 0) {
        const unsigned index = ::nfs::text::GameLanguage::Current() - 1u;
        Copy(out, kMinuteStyles[Pick(kMinutes, index, 4u)].Select(filled));
        PadTwo(out, minutes);
        PlainTwo(out + 4, seconds);
        PlainTwo(out + 7, hundredths);

        if ((negative != 0u || (flags & 0x2u) != 0u) && minutes > 9) {
            MakeRoomForSign(out, scratch, keepLast);
        }
        if ((flags & 0x10u) != 0u) {
            out[Length(out) - 3] = '\0';
        }
    } else if (seconds != 0) {
        const unsigned index = ::nfs::text::GameLanguage::Current() - 1u;
        Copy(out, kSecondStyles[Pick(kSeconds, index, 3u)].Select(filled));
        PadTwo(out, seconds);
        PlainTwo(out + 4, hundredths);

        if ((negative != 0u || (flags & 0x2u) != 0u) && seconds > 9) {
            MakeRoomForSign(out, scratch, keepLast);
        }
        if ((flags & 0x10u) != 0u) {
            out[Length(out) - 3] = '\0';
        }
    } else {
        const unsigned index = ::nfs::text::GameLanguage::Current() - 1u;
        Copy(out, kFractionStyles[Pick(kSeconds, index, 3u)].Select(filled));
        PlainTwo(out + 3, hundredths);

        if (negative != 0u || (flags & 0x2u) != 0u) {
            MakeRoomForSign(out, scratch, keepLast);
        }
        if ((flags & 0x10u) != 0u) {
            out[Length(out) - 3] = '\0';
        }
    }

    if (negative != 0u) {
        out[0] = '-';
    } else if ((flags & 0x2u) != 0u) {
        out[0] = '+';
    }
}

}  // namespace nfs::str

NFS_BIND_CODE(0x006541b0, nfs::str::PrintToString_6541b0);
NFS_DIAGNOSTIC_CODE(0x006541b0, nfs::str::PrintToString_6541b0);
