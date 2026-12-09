#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace {
std::string Quote(const std::string& value) {
#ifdef _WIN32
    if (value.find('"') != std::string::npos) throw std::runtime_error("quote in path");
    return '"' + value + '"';
#else
    std::string result = "'";
    for (const char c : value) result += c == '\'' ? "'\\''" : std::string(1, c);
    return result + '\'';
#endif
}
std::vector<std::uint32_t> ReadShader(const fs::path& path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) throw std::runtime_error("cannot read " + path.string());
    const auto length = input.tellg();
    if (length < 20 || static_cast<std::uint64_t>(length) % 4)
        throw std::runtime_error("invalid SPIR-V size: " + path.string());
    std::vector<std::uint32_t> words(static_cast<std::size_t>(length) / 4);
    input.seekg(0);
    for (auto& word : words) {
        unsigned char bytes[4];
        if (!input.read(reinterpret_cast<char*>(bytes), 4))
            throw std::runtime_error("short shader read");
        word = std::uint32_t(bytes[0]) | (std::uint32_t(bytes[1]) << 8) |
               (std::uint32_t(bytes[2]) << 16) | (std::uint32_t(bytes[3]) << 24);
    }
    if (words.front() != 0x07230203u) throw std::runtime_error("invalid SPIR-V magic");
    return words;
}
void Emit(std::ostream& output, const std::string& name,
          const std::vector<std::uint32_t>& words) {
    output << "alignas(4) const std::uint32_t " << name << "[] = {\n";
    for (std::size_t i = 0; i < words.size(); ++i) {
        output << "0x" << std::hex << words[i] << "u,";
        if (i % 12 == 11) output << '\n';
    }
    output << std::dec << "\n};\n";
}
}
int main(int argc, char** argv) {
    try {
        if (argc != 5) throw std::runtime_error("usage: build_material_assets SOURCE MANIFEST OUTPUT GLSLANG");
        const fs::path source = argv[1], manifest = argv[2], outputPath = argv[3];
        const std::string compiler = argv[4];
        fs::create_directories(outputPath.parent_path());
        const auto work = outputPath.parent_path() / "material-shaders";
        fs::create_directories(work);
        auto temporary = outputPath;
        temporary += ".tmp";
        std::ifstream input(manifest);
        if (!input) throw std::runtime_error("cannot open shader manifest");
        std::ofstream output(temporary, std::ios::binary);
        if (!output) throw std::runtime_error("cannot create shader output");
        output << "// Compiled from authored native GLSL.\n";
        unsigned count = 0;
        for (std::string line; std::getline(input, line);) {
            if (line.empty() || line.front() == '#') continue;
            std::istringstream record(line);
            std::string symbol, file, trailing;
            if (!(record >> symbol >> file) || (record >> trailing))
                throw std::runtime_error("invalid shader manifest line");
            if (symbol.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") != std::string::npos)
                throw std::runtime_error("invalid shader symbol");
            const auto shader = source / file;
            for (const auto& [target, option] : {std::pair{"vk", "-V"}, std::pair{"gl", "-G"}}) {
                const auto compiled = work / (symbol + "." + target + ".spv");
                const std::string command = Quote(compiler) + " --quiet " + option + " " +
                    Quote(shader.string()) + " -o " + Quote(compiled.string());
                const int status = std::system(command.c_str());
                if (status != 0) throw std::runtime_error("GLSL compilation failed: " + shader.string());
                Emit(output, std::string(target) + symbol, ReadShader(compiled));
            }
            ++count;
        }
        if (!count) throw std::runtime_error("empty shader manifest");
        output.close();
        if (!output) throw std::runtime_error("cannot write shader output");
        fs::rename(temporary, outputPath);
        std::cout << "Native material shaders: " << count << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
