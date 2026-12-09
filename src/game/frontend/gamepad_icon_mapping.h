#pragma once

#include <array>
#include <cstddef>

namespace nfs::frontend {
// FEImage texture substitutions shared by the i686 visitor and the native renderer.
inline constexpr auto GamepadIconHashes = [] {
    constexpr const char* names[][4] = {
        {"L1", "XBOX_L1", "PS_L1", "NINTENDO_L1"},
        {"PC_KEY_Q", "XBOX_KEY_Q", "PS_KEY_Q", "NINTENDO_KEY_Q"},
        {"PC_GREATERTHAN_LESSTHAN", "XBOX_GREATERTHAN_LESSTHAN", "PS_GREATERTHAN_LESSTHAN", "NINTENDO_GREATERTHAN_LESSTHAN"},
        {"R1", "XBOX_R1", "PS_R1", "NINTENDO_R1"},
        {"PC_KEY_ENTER", "XBOX_KEY_ENTER", "PS_KEY_ENTER", "NINTENDO_KEY_ENTER"},
        {"PC_KEY_ESC_FRENCH", "XBOX_KEY_ESC_FRENCH", "PS_KEY_ESC_FRENCH", "NINTENDO_KEY_ESC_FRENCH"},
        {"PC_KEY_ESC", "XBOX_KEY_ESC", "PS_KEY_ESC", "NINTENDO_KEY_ESC"},
        {"PC_KEY_1", "XBOX_KEY_1", "PS_KEY_1", "NINTENDO_KEY_1"},
        {"PC_KEY_2", "XBOX_KEY_2", "PS_KEY_2", "NINTENDO_KEY_2"},
        {"PC_KEY_3", "XBOX_KEY_3", "PS_KEY_3", "NINTENDO_KEY_3"},
        {"PC_KEY_4", "XBOX_KEY_4", "PS_KEY_4", "NINTENDO_KEY_4"},
        {"PC_ARROW_KEYS_UP_DOWN", "XBOX_ARROW_KEYS_UP_DOWN", "PS_ARROW_KEYS_UP_DOWN", "NINTENDO_ARROW_KEYS_UP_DOWN"},
        {"PC_LOAD", "XBOX_LOAD", "PS_LOAD", "NINTENDO_LOAD"},
        {"PC_ARROW_KEYS", "XBOX_ARROW_KEYS", "PS_ARROW_KEYS", "NINTENDO_ARROW_KEYS"},
    };
    std::array<std::array<unsigned, 4>, std::size(names)> hashes{};
    for (std::size_t row = 0; row < hashes.size(); ++row) {
        for (std::size_t style = 0; style < hashes[row].size(); ++style) {
            unsigned key = 0xffffffffu;
            for (const char* p = names[row][style]; *p; ++p)
                key = key * 33u + static_cast<unsigned char>(*p);
            hashes[row][style] = key;
        }
    }
    return hashes;
}();

inline unsigned GamepadIconKey(unsigned original, unsigned style) {
    for (const auto& row : GamepadIconHashes)
        for (unsigned key : row)
            if (key == original) return row[style];
    return original;
}
}
