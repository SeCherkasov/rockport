#pragma once
#include <filesystem>
#include <map>
#include <string>
namespace nfs::render {
struct ProfileTextureMapping {
    unsigned replacement=0;
    std::string role;
    bool permitted=false;
};
unsigned ProfileTextureReplacementKey(unsigned requested,unsigned replacement,
    bool requestedInPack,bool replacementInPack);
// Shared parser/role policy from the original profile-texture provider. A
// catalog never publishes records or activates an application-wide overlay.
class ProfileTextureCatalog final {
public:
    bool Load(const std::filesystem::path&,std::string& error);
    const ProfileTextureMapping* Lookup(unsigned requestedKey)const;
    const std::map<unsigned,ProfileTextureMapping>& Mappings()const{return mappings_;}
private:
    std::map<unsigned,ProfileTextureMapping> mappings_;
};
}
