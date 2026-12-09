#include "game/file/archives/resource_bundle.h"
#include "game/file/archives/compressed_block_format.h"
#include "game/file/archives/resource_block.h"
#include <cstring>
#include <fstream>
#include <limits>

namespace nfs::file {
std::uint32_t ResourceBundle::ReadWord(const std::uint8_t* p) {
    std::uint32_t word;
    std::memcpy(&word, p, sizeof(word));
    return word;
}

bool ResourceBundle::Read(const std::filesystem::path& path, std::string& error) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    const auto size = input.tellg();
    if (size < 0 || size > std::numeric_limits<std::uint32_t>::max()) {
        error = "cannot open resource bundle: " + path.string();
        return false;
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    if (!input.seekg(0) || (!bytes.empty() && !input.read(reinterpret_cast<char*>(bytes.data()), size))) {
        error = "cannot read resource bundle: " + path.string();
        return false;
    }
    if (bytes.size() >= 4) {
        switch (static_cast<CompressedBlockTag>(ReadWord(bytes.data()))) {
        case CompressedBlockTag::Jdlz:
        case CompressedBlockTag::Comp:
        case CompressedBlockTag::Huffman:
        case CompressedBlockTag::Raw:
            if (DecodeResourceBlock(bytes, image_)) return true;
            error = "invalid compressed resource bundle: " + path.string();
            return false;
        }
    }
    image_.swap(bytes);
    return true;
}
}
