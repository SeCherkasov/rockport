#pragma once

#include <vulkan/vulkan_core.h>
#include "platform/render/pipeline_state.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace nfs::platform::render::gpu::detail {

struct VulkanPipelineRecipe {
    std::uint64_t vertexHash=0,fragmentHash=0;
    std::uint32_t primitive=0,colourFormat=0,depthFormat=0,samples=1,auxiliaryColourFormat=0;
    PipelineState pipeline{};
    std::vector<VkVertexInputAttributeDescription> attributes;
    std::vector<VkVertexInputBindingDescription> bindings;
    bool operator==(const VulkanPipelineRecipe& other) const {
        if(vertexHash!=other.vertexHash || fragmentHash!=other.fragmentHash ||
           primitive!=other.primitive || colourFormat!=other.colourFormat ||
           auxiliaryColourFormat!=other.auxiliaryColourFormat ||
           depthFormat!=other.depthFormat || samples!=other.samples || PipelineKeyWords(pipeline)!=PipelineKeyWords(other.pipeline) ||
           attributes.size()!=other.attributes.size() || bindings.size()!=other.bindings.size())return false;
        for(unsigned i=0;i<attributes.size();++i) {
            const auto& a=attributes[i];const auto& b=other.attributes[i];
            if(a.location!=b.location || a.binding!=b.binding || a.format!=b.format || a.offset!=b.offset)return false;
        }
        for(unsigned i=0;i<bindings.size();++i) {
            const auto& a=bindings[i];const auto& b=other.bindings[i];
            if(a.binding!=b.binding || a.stride!=b.stride || a.inputRate!=b.inputRate)return false;
        }
        return true;
    }
};

// Optional warmup metadata, never authoritative game or driver state. Every
// value is encoded explicitly so cache files do not depend on ABI or padding.
class VulkanPipelineRecipes {
    static constexpr unsigned Limit=1024,MaximumBytes=4u*1024*1024;
    static constexpr std::uint32_t Magic=0x5250464eu,Version=4;
    std::vector<VulkanPipelineRecipe> entries_;
    // Immutable startup prefix: prewarm indices remain stable as learned entries append.
    std::vector<VulkanPipelineRecipe> seeds_;
    // Entries are append-only while prewarm owns their indices. Late expensive
    // discoveries are staged separately and promoted only in the saved bank.
    static constexpr unsigned SlowLimit=64;
    static constexpr std::uint64_t SlowThresholdNs=1000000;
    struct SlowRecipe { VulkanPipelineRecipe recipe;std::uint64_t nanoseconds=0; };
    std::vector<SlowRecipe> slow_;

    using Bytes=std::vector<unsigned char>;
    static std::filesystem::path Path(const std::filesystem::path& base) {
        auto result=base;result+=".recipes";return result;
    }
    static std::FILE* Open(const std::filesystem::path& path,bool write) {
#ifdef _WIN32
        return _wfopen(path.c_str(),write?L"wb":L"rb");
#else
        return std::fopen(path.c_str(),write?"wb":"rb");
#endif
    }
    static void Word(Bytes& bytes,std::uint32_t value) {
        for(unsigned i=0;i<4;++i)bytes.push_back(static_cast<unsigned char>(value>>(i*8)));
    }
    static void Wide(Bytes& bytes,std::uint64_t value) {Word(bytes,value);Word(bytes,value>>32);}
    static std::uint64_t Checksum(const unsigned char* bytes,std::size_t size) {
        std::uint64_t hash=14695981039346656037ull;
        for(std::size_t i=0;i<size;++i){hash^=bytes[i];hash*=1099511628211ull;}
        return hash;
    }
    struct Reader {
        const Bytes& bytes;
        std::size_t end,position=0;
        bool ok=true;
        std::uint32_t Word() {
            if(position>end || end-position<4){ok=false;return 0;}
            std::uint32_t value=0;
            for(unsigned i=0;i<4;++i)value|=std::uint32_t(bytes[position++])<<(i*8);
            return value;
        }
        std::uint64_t Wide() {
            const std::uint64_t low=Word(),high=Word();return low|(high<<32);
        }
    };
    static bool Colour(std::uint32_t format) {
        switch(format) {
        case VK_FORMAT_UNDEFINED:case VK_FORMAT_B8G8R8A8_UNORM:case VK_FORMAT_B8G8R8A8_SRGB:
        case VK_FORMAT_R8G8B8A8_UNORM:case VK_FORMAT_R8G8B8A8_SRGB:case VK_FORMAT_R5G6B5_UNORM_PACK16:
        case VK_FORMAT_A1R5G5B5_UNORM_PACK16:case VK_FORMAT_R4G4B4A4_UNORM_PACK16:case VK_FORMAT_R8_UNORM:
        case VK_FORMAT_R16G16_SFLOAT:case VK_FORMAT_R16G16B16A16_SFLOAT:case VK_FORMAT_R32_SFLOAT:
        case VK_FORMAT_R32G32B32A32_SFLOAT:return true;
        default:return false;
        }
    }
    static bool Vertex(std::uint32_t format) {
        switch(format) {
        case VK_FORMAT_B8G8R8A8_UNORM:
        case VK_FORMAT_R32_SFLOAT:case VK_FORMAT_R32G32_SFLOAT:case VK_FORMAT_R32G32B32_SFLOAT:case VK_FORMAT_R32G32B32A32_SFLOAT:
        case VK_FORMAT_R16_SFLOAT:case VK_FORMAT_R16G16_SFLOAT:case VK_FORMAT_R16G16B16_SFLOAT:case VK_FORMAT_R16G16B16A16_SFLOAT:
        case VK_FORMAT_R8_USCALED:case VK_FORMAT_R8G8_USCALED:case VK_FORMAT_R8G8B8_USCALED:case VK_FORMAT_R8G8B8A8_USCALED:
        case VK_FORMAT_R8_UNORM:case VK_FORMAT_R8G8_UNORM:case VK_FORMAT_R8G8B8_UNORM:case VK_FORMAT_R8G8B8A8_UNORM:
        case VK_FORMAT_R16_SSCALED:case VK_FORMAT_R16G16_SSCALED:case VK_FORMAT_R16G16B16_SSCALED:case VK_FORMAT_R16G16B16A16_SSCALED:
        case VK_FORMAT_R16_SNORM:case VK_FORMAT_R16G16_SNORM:case VK_FORMAT_R16G16B16_SNORM:case VK_FORMAT_R16G16B16A16_SNORM:return true;
        default:return false;
        }
    }
    static bool Valid(const VulkanPipelineRecipe& recipe) {
        if(!ValidPipeline(recipe.pipeline) || recipe.primitive>5 || !Colour(recipe.colourFormat) ||
           (recipe.auxiliaryColourFormat && (recipe.auxiliaryColourFormat!=recipe.colourFormat ||
            recipe.colourFormat!=VK_FORMAT_B8G8R8A8_UNORM || recipe.depthFormat || recipe.samples!=1)) ||
           (recipe.depthFormat!=VK_FORMAT_UNDEFINED && recipe.depthFormat!=VK_FORMAT_D16_UNORM &&
            recipe.depthFormat!=VK_FORMAT_D24_UNORM_S8_UINT) ||
           (!recipe.colourFormat && !recipe.depthFormat) || !recipe.samples || recipe.samples>64 ||
           (recipe.samples&(recipe.samples-1)) || recipe.attributes.size()>32 || recipe.bindings.size()>16)return false;
        std::uint32_t bindings=0,locations=0;
        for(const auto& binding:recipe.bindings) {
            if(binding.binding>=16 || binding.stride>65535 ||
               (binding.inputRate!=VK_VERTEX_INPUT_RATE_VERTEX && binding.inputRate!=VK_VERTEX_INPUT_RATE_INSTANCE) ||
               (bindings&(1u<<binding.binding)))return false;
            bindings|=1u<<binding.binding;
        }
        for(const auto& attribute:recipe.attributes) {
            if(attribute.location>=32 || attribute.binding>=16 || attribute.offset>65535 ||
               !Vertex(attribute.format) || !(bindings&(1u<<attribute.binding)) ||
               (locations&(1u<<attribute.location)))return false;
            locations|=1u<<attribute.location;
        }
        // Actual device format/offset/stride limits are checked again before
        // warmup. The limits above only bound the portable serialized recipe.
        return true;
    }
public:
    const std::vector<VulkanPipelineRecipe>& Entries() const {return entries_;}
    bool Full() const {return entries_.size()>=Limit;}
    bool Append(const VulkanPipelineRecipe& recipe,std::uint64_t creationNs=0) {
        if(Full() && creationNs<SlowThresholdNs)return false;
        if(!Valid(recipe) || std::find(entries_.begin(),entries_.end(),recipe)!=entries_.end())return false;
        if(!Full()){entries_.push_back(recipe);return true;}
        const auto found=std::find_if(slow_.begin(),slow_.end(),[&](const auto& s){return s.recipe==recipe;});
        if(found!=slow_.end()) {
            if(creationNs<=found->nanoseconds)return false;
            found->nanoseconds=creationNs;return true;
        }
        if(slow_.size()<SlowLimit){slow_.push_back({recipe,creationNs});return true;}
        const auto worst=std::min_element(slow_.begin(),slow_.end(),[](const auto& a,const auto& b){return a.nanoseconds<b.nanoseconds;});
        if(creationNs<=worst->nanoseconds)return false;
        *worst={recipe,creationNs};return true;
    }
    std::size_t WarmupCount() const {return seeds_.size()+entries_.size();}
    const VulkanPipelineRecipe& WarmupRecipe(std::size_t index) const {
        return index<seeds_.size()?seeds_[index]:entries_[index-seeds_.size()];
    }
    bool Load(const std::filesystem::path& cachePath) {return Load(cachePath,false);}
    // Called once at startup, before any prewarm indices are published. Never saved.
    bool ImportSeed(const std::filesystem::path& cachePath,unsigned& added) {
        added=0;if(!seeds_.empty() || cachePath.empty())return false;
        VulkanPipelineRecipes seed;
        if(!seed.Load(cachePath,true))return false;
        for(const auto& recipe:seed.Entries())
            if(std::find(entries_.begin(),entries_.end(),recipe)==entries_.end())seeds_.push_back(recipe);
        added=static_cast<unsigned>(seeds_.size());return true;
    }
private:
    bool Load(const std::filesystem::path& cachePath,bool seed) {
        entries_.clear();seeds_.clear();slow_.clear();if(cachePath.empty())return false;
        auto* file=Open(Path(cachePath),false);if(!file)return false;
        long length=-1;
        if(std::fseek(file,0,SEEK_END)==0)length=std::ftell(file);
        if(length<20 || length>MaximumBytes || std::fseek(file,0,SEEK_SET)!=0){std::fclose(file);return false;}
        Bytes bytes(static_cast<std::size_t>(length));
        const bool read=std::fread(bytes.data(),1,bytes.size(),file)==bytes.size();
        const bool closed=std::fclose(file)==0;if(!read || !closed)return false;
        Reader checksum{bytes,bytes.size(),bytes.size()-8};
        if(checksum.Wide()!=Checksum(bytes.data(),bytes.size()-8))return false;
        Reader reader{bytes,bytes.size()-8};
        if(reader.Word()!=Magic)return false;
        const auto version=reader.Word();if(seed?version!=Version:(version!=3 && version!=Version))return false;
        const unsigned count=reader.Word();if(count>(seed?128u:Limit) || (seed && !count))return false;
        std::vector<VulkanPipelineRecipe> loaded;
        loaded.reserve(count);
        for(unsigned i=0;i<count;++i) {
            VulkanPipelineRecipe recipe;
            recipe.vertexHash=reader.Wide();recipe.fragmentHash=reader.Wide();
            recipe.primitive=reader.Word();recipe.colourFormat=reader.Word();
            recipe.depthFormat=reader.Word();recipe.samples=reader.Word();
            if(version>=4)recipe.auxiliaryColourFormat=reader.Word();
            std::array<unsigned,PipelineWordCount> stateWords{};
            for(auto& word:stateWords)word=reader.Word();
            if(!ReadPipelineWords(recipe.pipeline,stateWords))return false;
            const unsigned attributes=reader.Word(),bindings=reader.Word();
            if(!reader.ok || attributes>32 || bindings>16)return false;
            recipe.attributes.reserve(attributes);recipe.bindings.reserve(bindings);
            for(unsigned j=0;j<attributes;++j) {
                const auto location=reader.Word(),binding=reader.Word(),format=reader.Word(),offset=reader.Word();
                recipe.attributes.push_back({location,binding,static_cast<VkFormat>(format),offset});
            }
            for(unsigned j=0;j<bindings;++j) {
                const auto binding=reader.Word(),stride=reader.Word(),rate=reader.Word();
                recipe.bindings.push_back({binding,stride,static_cast<VkVertexInputRate>(rate)});
            }
            if(!reader.ok || !Valid(recipe))return false;
            if(std::find(loaded.begin(),loaded.end(),recipe)==loaded.end())loaded.push_back(std::move(recipe));
        }
        if(!reader.ok || reader.position!=reader.end)return false;
        entries_=std::move(loaded);return true;
    }
public:
    bool Save(const std::filesystem::path& cachePath) const {
        if(cachePath.empty())return false;
        Bytes bytes;bytes.reserve(12+entries_.size()*1024+8);
        Word(bytes,Magic);Word(bytes,Version);Word(bytes,entries_.size());
        std::array<unsigned,SlowLimit> priority{};
        for(unsigned i=0;i<slow_.size();++i)priority[i]=i;
        std::sort(priority.begin(),priority.begin()+slow_.size(),[&](unsigned a,unsigned b){
            return slow_[a].nanoseconds!=slow_[b].nanoseconds?slow_[a].nanoseconds>slow_[b].nanoseconds:a<b;
        });
        // At most64 old tail entries are displaced. The previous first960
        // entries survive every promotion; newly learned slow work leads next
        // load's protected prefix. The v4 file layout and 1024 cap stay unchanged.
        for(unsigned i=0;i<entries_.size();++i) {
            const auto& recipe=i<slow_.size()?slow_[priority[i]].recipe:entries_[i-slow_.size()];
            Wide(bytes,recipe.vertexHash);Wide(bytes,recipe.fragmentHash);
            Word(bytes,recipe.primitive);Word(bytes,recipe.colourFormat);Word(bytes,recipe.depthFormat);Word(bytes,recipe.samples);
            Word(bytes,recipe.auxiliaryColourFormat);
            for(auto word:PipelineWords(recipe.pipeline))Word(bytes,word);
            Word(bytes,recipe.attributes.size());Word(bytes,recipe.bindings.size());
            for(const auto& a:recipe.attributes){Word(bytes,a.location);Word(bytes,a.binding);Word(bytes,a.format);Word(bytes,a.offset);}
            for(const auto& b:recipe.bindings){Word(bytes,b.binding);Word(bytes,b.stride);Word(bytes,b.inputRate);}
        }
        Wide(bytes,Checksum(bytes.data(),bytes.size()));if(bytes.size()>MaximumBytes)return false;
        const auto destination=Path(cachePath);
        auto temporary=destination;
#ifdef _WIN32
        temporary+=L".tmp-"+std::to_wstring(GetCurrentProcessId());
#else
        temporary+=".tmp-"+std::to_string(getpid());
#endif
        auto* file=Open(temporary,true);if(!file)return false;
        const bool complete=std::fwrite(bytes.data(),1,bytes.size(),file)==bytes.size();
        const bool closed=std::fclose(file)==0;
        bool replaced=false;
        if(complete && closed) {
#ifdef _WIN32
            replaced=MoveFileExW(temporary.c_str(),destination.c_str(),MOVEFILE_REPLACE_EXISTING)!=0;
#else
            replaced=std::rename(temporary.c_str(),destination.c_str())==0;
#endif
        }
        if(!replaced){std::error_code error;std::filesystem::remove(temporary,error);}
        return replaced;
    }
};

} // namespace nfs::platform::render::gpu::detail
