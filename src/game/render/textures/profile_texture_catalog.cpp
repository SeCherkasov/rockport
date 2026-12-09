#include "game/render/textures/profile_texture_catalog.h"
#include "game/string/string.h"
#include <fstream>
#include <iterator>
namespace nfs::render {
unsigned ProfileTextureReplacementKey(unsigned requested,unsigned replacement,bool requestedInPack,bool replacementInPack){
    // Supplied opacity spelling mismatch, originally PrepareProfileTextures.
    if(requested==0xd97a7da0u && replacement==0x94c5ad1fu && requestedInPack && !replacementInPack)
        return requested;
    return replacement;
}
namespace {
// Our derived metadata requires [source,replacement,role] for every entry.
// Source artwork mappings remain external and unmodified. Never activate
// primary world/car/sky images; effect artwork and shader data are permitted.
class MetadataReader {
public:
    explicit MetadataReader(const std::string& source) : source_(source) {
        if (source_.compare(0, 3, "\xef\xbb\xbf") == 0) position_ = 3;
    }
    bool Read(std::map<unsigned, ProfileTextureMapping>& mappings) {
        std::string property;
        if (!Take('{') || !String(property) || property != "textures" ||
            !Take(':') || !Take('[')) return false;
        if (!Take(']')) {
            do {
                std::string before, after, role;
                unsigned from, to;
                if (!Take('[') || !String(before) || !Take(',') ||
                    !String(after) || !Take(',') || !String(role) || !Take(']') ||
                    !Key(before, from) || !Key(after, to)) return false;
                const bool permitted=role=="normal-data" || role=="specular-data" ||
                    role=="opacity-mask" || role=="noise" || role=="mask" ||
                    role=="effect-data" || role=="effect-artwork" ||
                    role=="reflection" || role=="lookup" || role=="shader-resource";
                if (!permitted && role!="primary-image") return false;
                // The derived document has one role per identity. Contradictory
                // duplicate roles must not hide an allowed or blocked entry.
                if (!mappings.emplace(from,ProfileTextureMapping{to,role,permitted}).second) return false;
            } while (Take(','));
            if (!Take(']')) return false;
        }
        return Take('}') && Skip() && position_ == source_.size() &&
               !mappings.empty();
    }
private:
    bool Skip() {
        for (;;) {
            while (position_ < source_.size()) {
                const char c = source_[position_];
                if (c != ' ' && c != '\t' && c != '\n' && c != '\r') break;
                ++position_;
            }
            if (position_ + 1 >= source_.size() ||
                source_[position_] != '/' || source_[position_ + 1] != '/')
                return true;
            position_ += 2;
            while (position_ < source_.size() && source_[position_] != '\n')
                ++position_;
        }
    }
    bool Take(char wanted) {
        Skip();
        if (position_ == source_.size() || source_[position_] != wanted)
            return false;
        ++position_;
        return true;
    }
    bool String(std::string& result) {
        if (!Take('"')) return false;
        while (position_ < source_.size()) {
            char c = source_[position_++];
            if (c == '"') return true;
            if (static_cast<unsigned char>(c) < 0x20u) return false;
            if (c == '\\') {
                if (position_ == source_.size()) return false;
                c = source_[position_++];
                switch (c) {
                case '"': case '\\': case '/': break;
                case 'b': c = '\b'; break;
                case 'f': c = '\f'; break;
                case 'n': c = '\n'; break;
                case 'r': c = '\r'; break;
                case 't': c = '\t'; break;
                default: return false;
                }
            }
            result.push_back(c);
        }
        return false;
    }
    static bool Key(const std::string& text, unsigned& key) {
        if (text.empty()) return false;
        if (text.compare(0, 2, "0x") != 0) {
            key = str::Hash(text.c_str());
            return key != 0;
        }
        if (text.size() <= 2 || text.size() > 10) return false;
        key = 0;
        for (std::size_t i = 2; i < text.size(); ++i) {
            const char c = text[i];
            unsigned digit;
            if (c >= '0' && c <= '9') digit = c - '0';
            else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
            else return false;
            key = key * 16u + digit;
        }
        return key != 0;
    }
    const std::string& source_;
    std::size_t position_ = 0;
};

}
bool ProfileTextureCatalog::Load(const std::filesystem::path& path,std::string& error) {
    std::ifstream input(path,std::ios::binary|std::ios::ate);
    if(!input || input.tellg()<0 || input.tellg()>1024*1024){error="cannot read profile texture catalog: "+path.string();return false;}
    input.seekg(0);const std::string text{std::istreambuf_iterator<char>(input),{}};
    std::map<unsigned,ProfileTextureMapping> staged;
    if(input.bad() || !MetadataReader(text).Read(staged)){error="invalid profile texture catalog: "+path.string();return false;}
    mappings_.swap(staged);return true;
}
const ProfileTextureMapping* ProfileTextureCatalog::Lookup(unsigned key)const {
    const auto found=mappings_.find(key);
    return found!=mappings_.end()&&found->second.permitted?&found->second:nullptr;
}
}
