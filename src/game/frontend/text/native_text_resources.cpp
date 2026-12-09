#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/language/text_encoding.h"
#include "game/frontend/portoptions.h"

#include "game/render/resources/texture_archive.h"

#include <algorithm>
#include <bit>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <string_view>
#if defined(_WIN32)
#include <windows.h>
#endif

namespace nfs::frontend::native {
namespace {
std::uint32_t Word(std::span<const std::uint8_t> bytes, std::size_t offset) {
    std::uint32_t value;
    std::memcpy(&value, bytes.data() + offset, sizeof(value));
    return value;
}
std::uint32_t NameHash(std::string_view text) {
    std::uint32_t key = 0xffffffffu;
    for (unsigned char c : text) {
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        key = key * 33u + c;
    }
    return key;
}
bool ReadName(std::span<const std::uint8_t> bytes, std::size_t offset,
              std::string_view& name) {
    const char* begin = reinterpret_cast<const char*>(bytes.data() + offset);
    const char* end = static_cast<const char*>(std::memchr(begin, 0, 0x100));
    if (end == nullptr) return false;
    name = {begin, static_cast<std::size_t>(end - begin)};
    return true;
}
// 0x585BA0 strips the language suffix only for the lookup key. The preset
// remains keyed by the original request name.
std::uint32_t FontKey(std::string_view name) {
    constexpr std::string_view languages[] = {"ENGLISH", "FRENCH", "GERMAN",
        "ITALIAN", "SPANISH", "SWEDISH", "DUTCH", "POLISH", "FINNISH", "DANISH"};
    const auto separator = name.rfind('_');
    if (separator != std::string_view::npos) {
        const auto suffix = name.substr(separator + 1);
        for (auto language : languages)
            if (NameHash(suffix) == NameHash(language)) return NameHash(name.substr(0, separator));
    }
    return NameHash(name);
}
bool EqualName(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const auto upper = [](unsigned char c) { return c >= 'a' && c <= 'z' ? c - 32 : c; };
        if (upper(a[i]) != upper(b[i])) return false;
    }
    return true;
}
std::string InstallationLanguage() {
#if defined(_WIN32)
    // The original installer/game uses the 32-bit registry view. Retain it
    // when this executable runs in the native 64-bit view.
    for (REGSAM view : {KEY_WOW64_32KEY, KEY_WOW64_64KEY}) {
        HKEY key = nullptr;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "Software\\EA Games\\Need for Speed Most Wanted",
                          0, KEY_READ | view, &key) != ERROR_SUCCESS) continue;
        char value[0x104]{};
        DWORD type = 0, size = sizeof(value) - 1;
        const auto status = RegQueryValueExA(key, "Language", nullptr, &type,
                                             reinterpret_cast<BYTE*>(value), &size);
        RegCloseKey(key);
        if (status == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ)) return value;
    }
#else
    // This is the existing Linux import service's registry-shaped store;
    // reading it creates neither a new setting nor a directory.
    const char* config = std::getenv("XDG_CONFIG_HOME");
    const char* home = std::getenv("HOME");
    std::filesystem::path root = config != nullptr ? std::filesystem::path(config)
        : std::filesystem::path(home != nullptr ? home : ".") / ".config";
    root /= "rockport/settings/2147483650";
    constexpr std::string_view parts[] = {"software", "ea games", "need for speed most wanted", "language"};
    constexpr char hex[] = "0123456789abcdef";
    for (auto part : parts) {
        std::string encoded;
        for (unsigned char c : part) { encoded += hex[c >> 4]; encoded += hex[c & 15]; }
        root /= encoded;
    }
    std::ifstream input(root, std::ios::binary);
    std::uint32_t type = 0;
    char value[0x104]{};
    if (input.read(reinterpret_cast<char*>(&type), 4) && (type == 1 || type == 2)) {
        input.read(value, sizeof(value) - 1);
        return value;
    }
#endif
    return {};
}
std::filesystem::path LanguageFile(std::string_view name) {
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator("LANGUAGES", error)) {
        if (entry.is_regular_file(error) && EqualName(entry.path().filename().string(), name)) return entry.path();
    }
    return {};
}
}

NativeLanguageSelection SelectInstalledLanguage() {
    struct Row { const char* installation; const char* file; std::uint32_t key; };
    // 0x6CB680 installation-language mapping, followed by 0x56B7E0's
    // canonical package names. English US/UK share language zero.
    constexpr Row rows[] = {
        {"English US", "English.bin", 0}, {"English UK", "English.bin", 0},
        {"French", "French.bin", 1}, {"German", "German.bin", 2},
        {"Italian", "Italian.bin", 3}, {"Spanish", "Spanish.bin", 4},
        {"Swedish", "Swedish.bin", 6}, {"Danish", "Danish.bin", 7},
        {"Dutch", "Dutch.bin", 5}, {"Korean", "Korean.bin", 8},
        {"Chinese (Traditional)", "Chinese.bin", 9}, {"Chinese (Simplified)", "Chinese.bin", 9},
        {"Japanese", "Japanese.bin", 10}, {"Thai", "Thai.bin", 11},
        {"Polish", "Polish.bin", 12}, {"Finnish", "Finnish.bin", 13},
    };
    const auto installed = InstallationLanguage();
    for (const auto& row : rows)
        if (EqualName(installed, row.installation)) {
            auto file = LanguageFile(row.file);
            if (!file.empty()) return {row.key, std::move(file),EqualName(installed,"Chinese (Simplified)")};
            break;
        }
    return {0, LanguageFile("English.bin")};
}

bool NativeTextResources::RegisterChunk(std::uint32_t kind,
    std::span<const std::uint8_t> payload, std::string& error) {
    if (kind == LanguageChunk) {
        if (payload.size() < 16) { error = "Truncated language chunk"; return false; }
        const auto encoding = Word(payload, 0), count = Word(payload, 4), entries = Word(payload, 8), strings = Word(payload, 12);
        if (entries > payload.size() || count > (payload.size() - entries) / 8 || strings >= payload.size() ||
            encoding > payload.size() || payload.size() - encoding < 4 + 256 * 2) {
            error = "Language table offsets exceed the chunk"; return false;
        }
        std::uint32_t previous = 0;
        for (std::uint32_t i = 0; i < count; ++i) {
            const auto key = Word(payload, entries + i * 8), offset = Word(payload, entries + i * 8 + 4);
            if ((i != 0 && key < previous) || offset >= payload.size() - strings ||
                std::memchr(payload.data() + strings + offset, 0, payload.size() - strings - offset) == nullptr) {
                error = "Invalid sorted language entry"; return false;
            }
            previous = key;
        }
        language_.assign(payload.begin(), payload.end());
        count_ = count; entries_ = entries; strings_ = strings; encoding_ = encoding;
        return true;
    }
    if (kind != FontChunk) return true;
    if (payload.size() < 0x240) { error = "Truncated font chunk"; return false; }
    std::string_view name, texture;
    if (!ReadName(payload, 0, name) || !ReadName(payload, 0x100, texture)) {
        error = "Unterminated font resource name"; return false;
    }
    const auto resource = payload.subspan(0x200);
    if (Word(resource, 0) != 0x46544e46u) { error = "Invalid FNTF font resource"; return false; }
    unsigned short glyphCount;
    std::memcpy(&glyphCount, resource.data() + 0xa, sizeof(glyphCount));
    const auto table = Word(resource, 0x14), kern = Word(resource, 0x18);
    const unsigned stride = (Word(resource, 0xc) & 0x40000u) != 0 ? 16 : 12;
    if (table > resource.size() || glyphCount > (resource.size() - table) / stride || kern > resource.size()) {
        error = "Font metric offsets exceed the resource"; return false;
    }
    NativeFont loaded;
    loaded.key = FontKey(name); loaded.textureKey = NameHash(texture);
    loaded.resource.assign(resource.begin(), resource.end());
    loaded.font.lineHeight = static_cast<float>(std::bit_cast<std::int32_t>(Word(resource, 0x24)));
    loaded.font.baseline = 0; loaded.font.lineAdvanceScale = 1;
    // The four code-defined FEng style presets from 0x8F48B8.
    switch (NameHash(name)) {
        case 0xdca5485au: loaded.font.baseline = 18; loaded.font.lineAdvanceScale = 2; break;
        case 0x833a8678u: loaded.font.baseline = 22; loaded.font.lineAdvanceScale = 2; break;
        case 0xf88a75f9u: loaded.font.baseline = 18; break;
        case 0x71c777d7u: loaded.font.baseline = 23; break;
    }
    fonts_.push_back(std::move(loaded));
    return true;
}

const char* NativeTextResources::FindLanguageText(std::uint32_t key) const {
    std::uint32_t low = 0, high = count_;
    while (low < high) {
        const auto middle = low + (high - low) / 2;
        const auto found = Word(language_, entries_ + middle * 8);
        if (found < key) low = middle + 1;
        else if (found > key) high = middle;
        else return reinterpret_cast<const char*>(language_.data() + strings_ + Word(language_, entries_ + middle * 8 + 4));
    }
    return nullptr;
}
const char* NativeTextResources::Lookup(std::uint32_t key) const {
    if (const char* text = FindLanguageText(key)) return text;
    if (const char* text = frontend::PortOptionsText(key)) return text;
    return FindLanguageText(0x9bb9ccc3u);
}
const char* NativeTextResources::LookupExact(std::uint32_t key) const {
    if (const char* text = FindLanguageText(key)) return text;
    return frontend::PortOptionsText(key);
}
unsigned NativeTextResources::Widen(const char* text, std::span<unsigned short> output) const {
    if (text == nullptr || output.empty() || language_.empty()) return 0;
    output.back() = 0;
    return language::TextEncoding::Widen(
        const_cast<std::uint8_t*>(language_.data()) + encoding_, output.data(),
        static_cast<int>(output.size() - 1), reinterpret_cast<const unsigned char*>(text));
}
NativeFont* NativeTextResources::FindFont(std::uint32_t key) {
    for (auto i = fonts_.rbegin(); i != fonts_.rend(); ++i)
        if (i->key == key) {
            i->font.glyphResource = i->resource.data();
            return &*i;
        }
    return nullptr;
}
NativeFont* NativeTextResources::BindFont(std::uint32_t key, const render::TextureArchive& textures) {
    auto* font = FindFont(key);
    if (font != nullptr) font->font.texture = textures.Image(font->textureKey);
    return font;
}
void NativeTextResources::Clear() {
    language_.clear(); fonts_.clear(); count_ = entries_ = strings_ = encoding_ = 0;
}
} // namespace nfs::frontend::native
