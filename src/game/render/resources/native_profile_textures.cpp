#include "game/render/resources/native_profile_textures.h"
#include "platform/game_directory.h"
#include <algorithm>
namespace nfs::render {
bool NativeProfileTextures::Prepare(std::span<const unsigned> requestedKeys,const TextureArchive& baseline,std::string& error){
    if(state_==ProfileTextureState::Empty){
        if(!catalog_.Load(platform::BundledAssetPath("profiles/xbox360/TexWizardX360/shader-resources.json"),error)){
            state_=ProfileTextureState::Failed;return false;
        }
        state_=ProfileTextureState::Loading;
    }
    if(state_==ProfileTextureState::Failed)return false;
    std::vector<unsigned> needed;
    for(unsigned key:requestedKeys)if(const auto* entry=catalog_.Lookup(key)){
        if(attempted_.insert(entry->replacement).second)needed.push_back(entry->replacement);
        // The original provider has one witnessed TPK spelling correction.
        // Load both candidates; normalization still requires the actual record.
        if(attempted_.insert(key).second)needed.push_back(key);
    }
    if(!needed.empty() && !textures_.LoadMatching(platform::BundledAssetPath("profiles/xbox360/TexWizardX360/textures.bin"),needed,error)){
        state_=ProfileTextureState::Failed;return false;
    }
    bool complete=true;
    for(unsigned key:requestedKeys)if(const auto* entry=catalog_.Lookup(key)){
        replacements_[key]=ProfileTextureReplacementKey(key,entry->replacement,
            textures_.Find(key)!=nullptr,textures_.Find(entry->replacement)!=nullptr);
        complete=Resolve(key,nullptr,baseline)!=nullptr && complete;
    }
    state_=complete?ProfileTextureState::Ready:ProfileTextureState::Loading;
    return true;
}
const TextureAsset* NativeProfileTextures::Resolve(unsigned requested,const TextureAsset* record,const TextureArchive& baseline)const{
    const auto* entry=catalog_.Lookup(requested);if(!entry)return record;
    const auto selected=replacements_.find(requested);
    const unsigned key=selected==replacements_.end()?entry->replacement:selected->second;
    if(const auto* owned=textures_.Find(key))return owned;
    // As in the original inPack=false path, only the replacement's exact
    // baseline-registry identity can complete a mapped non-pack resource.
    return baseline.Find(key);
}
bool NativeProfileTextures::Upload(void* device,std::span<const unsigned> keys,const TextureArchive& baseline,std::string& error){
    for(unsigned key:keys)if(catalog_.Lookup(key)){
        const auto* record=Resolve(key,nullptr,baseline);
        if(record && textures_.Find(record->key)==record && !textures_.EnsureImage(device,record->key,error))return false;
    }
    return true;
}
void* NativeProfileTextures::Image(unsigned requested,unsigned baselineKey,const TextureArchive& baseline)const{
    if(!catalog_.Lookup(requested))return baseline.Image(baselineKey);
    const auto* record=Resolve(requested,nullptr,baseline);if(!record)return nullptr;
    if(textures_.Find(record->key)==record)return textures_.Image(record->key);
    return baseline.Image(record->key);
}
}
