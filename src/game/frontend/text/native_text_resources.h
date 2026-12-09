#pragma once

#include "game/frontend/text/fengfont.h"

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace nfs::render { class TextureArchive; }

namespace nfs::frontend::native {

struct NativeLanguageSelection {
    std::uint32_t key = 0;
    std::filesystem::path file;
    bool simplifiedChinese = false;
};

// Uses the existing installation Language setting and the installed package.
// A missing/unavailable language falls back to the game's English default.
NativeLanguageSelection SelectInstalledLanguage();

struct NativeFont {
    std::uint32_t key = 0;
    std::uint32_t textureKey = 0;
    std::vector<unsigned char> resource;
    FEngFont font{};
};

// Packed language entries and FNTF metrics retain their file offsets. Only
// FEngFont and texture handles use native pointers.
class NativeTextResources {
public:
    static constexpr std::uint32_t LanguageChunk = 0x39000;
    static constexpr std::uint32_t FontChunk = 0x30201;

    bool RegisterChunk(std::uint32_t kind, std::span<const std::uint8_t> payload,
                       std::string& error);
    const char* Lookup(std::uint32_t key) const;
    // FEng Lookup_57E920 preserves an authored wide string when absent.
    const char* LookupExact(std::uint32_t key) const;
    unsigned Widen(const char* text, std::span<unsigned short> output) const;
    NativeFont* FindFont(std::uint32_t key);
    NativeFont* BindFont(std::uint32_t key, const render::TextureArchive& textures);
    std::span<const NativeFont> Fonts() const { return fonts_; }
    void Clear();

private:
    const char* FindLanguageText(std::uint32_t key) const;
    std::vector<std::uint8_t> language_;
    std::uint32_t count_ = 0, entries_ = 0, strings_ = 0, encoding_ = 0;
    std::vector<NativeFont> fonts_;
};

} // namespace nfs::frontend::native
