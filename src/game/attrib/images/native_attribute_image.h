#pragma once

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace nfs::attrib {

// VPAK/ChunkImage records have DWORD file coordinates. Resolve just the
// original binary/image relocations needed by frontend and vehicle bases;
// never publish a serialized pointer as a native address (6643B0/45A190).
class NativeAttributeImage {
public:
    static constexpr std::size_t Missing=std::numeric_limits<std::size_t>::max();
    struct Collection { std::uint32_t key, owner, parent; std::size_t header, base; };
    struct Class { std::uint32_t key, buckets; std::size_t header, fields; };
    std::vector<std::uint8_t> bytes;
    std::vector<Collection> collections;
    std::vector<Class> classes;
    std::unordered_map<std::size_t, std::size_t> pointers;

    bool Range(std::size_t p, std::size_t n) const {
        return p <= bytes.size() && n <= bytes.size() - p;
    }
    std::uint32_t Word(std::size_t p) const {
        if (!Range(p, 4)) return 0;
        return std::uint32_t(bytes[p]) | (std::uint32_t(bytes[p+1]) << 8) |
            (std::uint32_t(bytes[p+2]) << 16) | (std::uint32_t(bytes[p+3]) << 24);
    }
    std::size_t Pointer(std::size_t p) const {
        const auto found = pointers.find(p);
        return found == pointers.end() ? Missing : found->second;
    }
    std::string String(std::size_t p) const {
        if (!Range(p, 1)) return {};
        auto end = std::find(bytes.begin()+p, bytes.end(), 0);
        return end == bytes.end() ? std::string{} : std::string(bytes.begin()+p, end);
    }
    const Collection* Find(std::uint32_t owner, std::uint32_t key) const {
        for (const auto& collection : collections)
            if (collection.key == key && collection.owner == owner) return &collection;
        return nullptr;
    }
    bool Load(const std::filesystem::path& path, std::string_view entry, std::string& error) {
        collections.clear();
        classes.clear();
        pointers.clear();
        std::ifstream input(path, std::ios::binary | std::ios::ate);
        const auto size = input.tellg();
        if (size < 0 || size > std::numeric_limits<std::uint32_t>::max()) {
            error = "cannot open attribute pack: " + path.string(); return false;
        }
        bytes.resize(static_cast<std::size_t>(size));
        if (!input.seekg(0) || (!bytes.empty() &&
            !input.read(reinterpret_cast<char*>(bytes.data()), size))) {
            error = "cannot read attribute pack: " + path.string(); return false;
        }
        return AppendEntry(entry, error);
    }

    // VPAK entries use coordinates in the same file. Import just their
    // relocation and export tables when multiple vaults are needed together.
    bool AppendEntry(std::string_view entry, std::string& error) {
        NativeAttributeImage added;
        if (!ParseEntry(entry, added, error)) return false;
        for (const auto& [from,to] : added.pointers) {
            const auto prior = pointers.find(from);
            if (prior != pointers.end() && prior->second != to) {
                error = "conflicting attribute vault relocations";
                return false;
            }
        }
        pointers.merge(added.pointers);
        classes.insert(classes.end(), added.classes.begin(), added.classes.end());
        collections.insert(collections.end(), added.collections.begin(), added.collections.end());
        return true;
    }

private:
    bool ParseEntry(std::string_view entry, NativeAttributeImage& added, std::string& error) const {
        if (!Range(0, 16) || Word(0) != 0x4b415056u ||
            Word(4) > (bytes.size()-16)/20) {
            error = "invalid frontend attribute pack"; return false;
        }
        std::size_t binary = Missing, image = Missing, length = 0;
        for (unsigned i=0; i<Word(4); ++i) {
            const std::size_t row = 16 + i*20;
            if (String(std::size_t(Word(8)) + Word(row)) != entry) continue;
            binary=Word(row+12); image=Word(row+16); length=Word(row+8);
            if (!Range(binary, Word(row+4)) || !Range(image, length)) {
                error="truncated frontend attribute entry"; return false;
            }
            break;
        }
        if (image == Missing) { error="missing frontend attribute entry"; return false; }
        std::size_t exports=Missing, relocations=Missing, relocationEnd=0;
        const auto end=image+length;
        for (std::size_t p=image; p<end;) {
            if (end-p < 8 || Word(p+4) < 8 || Word(p+4)>end-p) {
                error="invalid frontend attribute image chunk"; return false;
            }
            if (Word(p)==0x4578704eu) exports=p;
            if (Word(p)==0x5074724eu) { relocations=p+8; relocationEnd=p+Word(p+4); }
            p+=Word(p+4);
        }
        if (exports==Missing || relocations==Missing || end-exports<12) {
            error="missing frontend attribute image tables"; return false;
        }
        std::size_t base=Missing;
        for (auto p=relocations; p+12<=relocationEnd; p+=12) {
            const unsigned op=Word(p+4)&0xffffu, index=Word(p+4)>>16;
            if (op==2) { base=index==0 ? image : index==1 ? binary : Missing; continue; }
            if (op<1 || op>5) break; // ChunkImage::ApplyOne terminator.
            if (base==Missing || !Range(base, Word(p)) || !Range(base+Word(p),4)) {
                error="invalid frontend attribute relocation target"; return false;
            }
            if (op==3 && index<=1) {
                const auto source=index==0 ? image : binary;
                if (!Range(source, Word(p+8)) || !Range(source+Word(p+8),1)) {
                    error="invalid frontend attribute relocation source"; return false;
                }
                added.pointers[base+Word(p)]=source+Word(p+8);
            }
        }
        const auto count=Word(exports+8);
        if (count>(end-exports-12)/20) { error="truncated frontend exports"; return false; }
        for (unsigned i=0;i<count;++i) {
            const auto row=exports+12+i*20;
            if (Word(row+4)==0x5e970cbcu) {
                const auto relative=Word(row+16);
                if (relative>length || length-relative<28) {
                    error="truncated frontend attribute class"; return false;
                }
                const auto header=image+relative;
                added.classes.push_back({Word(header),Word(header+4),header,added.Pointer(header+12)});
                continue;
            }
            if (Word(row+4)!=0x8e112eb7u) continue; // Collection export handler.
            const auto relative=Word(row+16);
            if (relative>length || length-relative<32) {
                error="truncated frontend collection"; return false;
            }
            const auto header=image+relative;
            added.collections.push_back({Word(header),Word(header+4),Word(header+8),
                                         header,added.Pointer(header+0x1c)});
        }
        return true;
    }
};

} // namespace nfs::attrib
