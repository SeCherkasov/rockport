#pragma once
#include "game/render/resources/texture_archive.h"
#include "game/render/textures/profile_texture_catalog.h"
#include "game/render/textures/profile_textures.h"
#include <set>
namespace nfs::render {
// A private native subset of the existing provider. Readiness covers demanded
// mappings, never the application-wide Xbox bank or a primary-image overlay.
class NativeProfileTextures final {
public:
    bool Prepare(std::span<const unsigned> requestedKeys,const TextureArchive& baseline,std::string& error);
    bool Upload(void* device,std::span<const unsigned> requestedKeys,const TextureArchive& baseline,std::string& error);
    const TextureAsset* Resolve(unsigned requestedKey,const TextureAsset* baselineRecord,const TextureArchive& baseline) const;
    void* Image(unsigned requestedKey,unsigned baselineKey,const TextureArchive& baseline) const;
    bool Mapped(unsigned requestedKey)const{return catalog_.Lookup(requestedKey)!=nullptr;}
    ProfileTextureState State()const{return state_;}
    std::size_t ResidentCount()const{return textures_.Textures().size();}
    const ProfileTextureCatalog& Catalog()const{return catalog_;}
private:
    ProfileTextureCatalog catalog_;
    TextureArchive textures_;
    std::set<unsigned> attempted_;
    std::map<unsigned,unsigned> replacements_;
    ProfileTextureState state_=ProfileTextureState::Empty;
};
}
