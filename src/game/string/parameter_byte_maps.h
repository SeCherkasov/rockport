#pragma once

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#include <array>
#endif

namespace nfs::str::parameter_bytes {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {

inline constexpr auto kCharacterClasses = [] {
    std::array<unsigned char, 256> classes{};
    for (unsigned i = 0; i < ' '; ++i) {
        classes[i] = 7;
    }
    constexpr unsigned char punctuation[] = {
        14, 4, 7, 4, 4, 7, 4, 4, 4, 4, 4, 4, 12, 4, 4, 4,
    };
    for (unsigned i = 0; i < sizeof(punctuation); ++i) {
        classes[' ' + i] = punctuation[i];
    }
    classes['='] = 7;
    classes[0x7f] = 7;
    for (unsigned i = 0x80; i < classes.size(); ++i) {
        classes[i] = 2;
    }
    return classes;
}();

inline constexpr char kHexDigits[16] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
};

inline constexpr auto kHexValues = [] {
    std::array<unsigned char, 256> values{};
    values.fill(0x80);
    for (unsigned i = 0; i < 10; ++i) {
        values['0' + i] = i;
    }
    for (unsigned i = 0; i < 6; ++i) {
        values['A' + i] = 10 + i;
        values['a' + i] = 10 + i;
    }
    return values;
}();

inline constexpr auto kUppercase = [] {
    std::array<unsigned char, 256> values{};
    for (unsigned i = 0; i < values.size(); ++i) {
        values[i] = i >= 'a' && i <= 'z' ? i - ('a' - 'A') : i;
    }
    return values;
}();

inline constexpr char kFlagLetters[40] = "@ABCDEFGHIJKLMNOPQRSTUVWXYZ0123-";

// The original signed index of 0x80..0xff reads the 128 bytes before
// the digit table: the class table's last 112 bytes and 16 hex glyphs.
inline constexpr auto kSignedHexValues = [] {
    auto values = kHexValues;
    for (unsigned i = 0x80; i < 0xf0; ++i) {
        values[i] = kCharacterClasses[i + 0x10];
    }
    for (unsigned i = 0xf0; i < values.size(); ++i) {
        values[i] = kHexDigits[i - 0xf0];
    }
    return values;
}();

// The signed flag index reads the preceding 88 uppercase entries and
// 40 alphabet bytes on the same inputs. Preserve those results explicitly.
inline constexpr auto kSignedFlagValues = [] {
    std::array<signed char, 256> values{};
    values.fill(-1);
    for (unsigned i = 0; i < 27; ++i) {
        values['@' + i] = i;
        values[0x60 + i] = i;
    }
    for (unsigned i = 0; i < 4; ++i) {
        values['0' + i] = 27 + i;
    }
    values['-'] = 31;
    for (unsigned i = 0x80; i < 0xd8; ++i) {
        values[i] = static_cast<int>(kUppercase[i + 0x28]) - 256;
    }
    for (unsigned i = 0xd8; i < values.size(); ++i) {
        values[i] = kFlagLetters[i - 0xd8];
    }
    return values;
}();

}  // namespace detail

inline const unsigned char* CharacterClasses() { return detail::kCharacterClasses.data(); }
inline const char* HexDigits() { return detail::kHexDigits; }
inline const unsigned char* HexValues() { return detail::kHexValues.data(); }
inline const unsigned char* UppercaseValues() { return detail::kUppercase.data(); }
inline const char* FlagLetters() { return detail::kFlagLetters; }

inline unsigned SignedHexValue(signed char input) {
    return detail::kSignedHexValues[static_cast<unsigned char>(input)];
}

inline int SignedFlagValue(signed char input) {
    return detail::kSignedFlagValues[static_cast<unsigned char>(input)];
}
#else
inline const unsigned char* CharacterClasses() {
    return reinterpret_cast<const unsigned char*>(0x008C62F8u);
}
inline const char* HexDigits() { return reinterpret_cast<const char*>(0x008C63F8u); }
inline const unsigned char* HexValues() {
    return reinterpret_cast<const unsigned char*>(0x008C6408u);
}
inline const unsigned char* UppercaseValues() {
    return reinterpret_cast<const unsigned char*>(0x008C6508u);
}
inline const char* FlagLetters() { return reinterpret_cast<const char*>(0x008C6608u); }

inline unsigned SignedHexValue(signed char input) {
    return *reinterpret_cast<const unsigned char*>(0x008C6408u + static_cast<int>(input));
}

inline int SignedFlagValue(signed char input) {
    return *reinterpret_cast<const signed char*>(0x008C6630u + static_cast<int>(input));
}
#endif

}  // namespace nfs::str::parameter_bytes
