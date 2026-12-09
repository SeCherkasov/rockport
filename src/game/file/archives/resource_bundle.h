#pragma once
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace nfs::file {
// A decoded bChunk run. Chunk payloads borrow storage until the next Read.
class ResourceBundle {
public:
    bool Read(const std::filesystem::path& path, std::string& error);
    template<class Visitor>
    bool Visit(Visitor&& visitor, std::string& error) const {
        std::span<const std::uint8_t> rest(image_);
        while (!rest.empty()) {
            if (rest.size() < 8) {
                error = "truncated bChunk header";
                return false;
            }
            const auto id = ReadWord(rest.data());
            const auto length = ReadWord(rest.data() + 4);
            rest = rest.subspan(8);
            if (length > rest.size()) {
                error = "truncated bChunk payload";
                return false;
            }
            if (id && !visitor(id, rest.first(length))) return false;
            rest = rest.subspan(length);
        }
        return true;
    }
    std::span<const std::uint8_t> Bytes() const { return image_; }
private:
    static std::uint32_t ReadWord(const std::uint8_t* p);
    std::vector<std::uint8_t> image_;
};
}
