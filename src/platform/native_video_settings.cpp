#include "platform/native_video_settings.h"
#include "platform/render/resources.h"
#include "core/config.h"
#include "game/render/device/native_depth_of_field_policy.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>
#ifdef _WIN32
#include <windows.h>
#else
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#endif

namespace nfs::platform {
namespace {
unsigned antiAliasingSupport=1;
unsigned ReadVideoRegistryValue(const char* name,unsigned fallback=0) {
    unsigned value=0;
#ifdef _WIN32
    HKEY key=nullptr;
    // The original is an i686 process; retain its registry view on x64.
    if(RegOpenKeyExA(HKEY_LOCAL_MACHINE,"Software\\EA Games\\Need for Speed Most Wanted",0,
        KEY_READ|KEY_WOW64_32KEY,&key)!=ERROR_SUCCESS)return fallback;
    DWORD type=REG_DWORD,size=sizeof(value);
    const auto result=RegQueryValueExA(key,name,nullptr,&type,
        reinterpret_cast<BYTE*>(&value),&size);
    RegCloseKey(key);
    if(result!=ERROR_SUCCESS||type!=REG_DWORD||size!=sizeof(value))return fallback;
#else
    // Same case-folded hex components and DWORD envelope as linux/imports.cpp
    // RegistryComponent/RegistryPath/RegQueryValueExA. This reader never writes.
    const auto component=[](std::string_view text) {
        constexpr char digits[]="0123456789abcdef";std::string result;
        for(unsigned char c:text) {
            if(c>='A'&&c<='Z')c+=unsigned('a'-'A');
            result+=digits[c>>4];result+=digits[c&15];
        }
        return result;
    };
    std::filesystem::path root;
    if(const char* config=std::getenv("XDG_CONFIG_HOME"))root=config;
    else if(const char* home=std::getenv("HOME"))root=std::filesystem::path(home)/".config";
    else root=".config";
    auto path=root/"rockport/settings/2147483650";
    for(const auto part:{"Software","EA Games","Need for Speed Most Wanted",name})path/=component(part);
    std::ifstream file(path,std::ios::binary);
    unsigned char bytes[8]{};
    if(!file.read(reinterpret_cast<char*>(bytes),sizeof(bytes))||file.peek()!=std::char_traits<char>::eof())return fallback;
    const auto word=[](const unsigned char* p){return unsigned(p[0])|(unsigned(p[1])<<8)|(unsigned(p[2])<<16)|(unsigned(p[3])<<24);};
    if(word(bytes)!=4)return fallback;
    value=word(bytes+4);
#endif
    return value;
}
}
unsigned ReadNativeAntiAliasingQuality() {
    if(const int value=ConfiguredAntiAliasingQuality();value>=0)return unsigned(value);
    static const unsigned value=ReadVideoRegistryValue("g_FSAALevel");
    return value&0x80000000u?0u:value;
}
unsigned ReadNativeTextureFilteringLevel() {
    if(const int value=ConfiguredTextureFiltering();value>=0)return unsigned(value);
    static const unsigned imported=ReadVideoRegistryValue("g_TextureFiltering");
    return imported;
}
bool ReadNativeMotionBlurEnabled() {
    static const bool imported=ReadVideoRegistryValue("g_MotionBlurEnable",1)!=0;
    return imported;
}
unsigned ReadNativeDepthOfFieldDetail() {
    return ::nfs::render::NativeDepthOfFieldPolicy::Stock(int(ReadNativePerformanceLevel()));
}
unsigned ReadNativePerformanceLevel() {
    if(const int level=ConfiguredNativePerformanceLevel();level>=0)return unsigned(level);
    return std::clamp(ReadVideoRegistryValue("g_PerformanceLevel",5),1u,5u);
}
unsigned ReadNativeVideoDetail(NativeVideoDetail detail) {
    const unsigned index=unsigned(detail);
    if(const int value=ConfiguredNativeVideoDetail(index);value>=0)return unsigned(value);
    // The original renderer reads the imported video globals in memory. An
    // option saved in rockport.cfg takes precedence on every subsequent call.
    static const auto imported=[] {
        constexpr const char* names[]{"g_WorldLodLevel","g_CarLodLevel","g_ShadowDetail",
            "g_RoadReflectionEnable","g_CarEnvironmentMapEnable","g_CarEnvironmentMapUpdateData",
            "g_RainEnable","g_OverBrightEnable"};
        constexpr unsigned defaults[]{2,1,2,2,3,1,1,1};
        constexpr unsigned maximum[]{3,1,2,3,3,1,1,1};
        std::array<unsigned,std::size(names)> values{};
        for(unsigned i=0;i<values.size();++i)
            values[i]=std::min(ReadVideoRegistryValue(names[i],defaults[i]),maximum[i]);
        return values;
    }();
    return index<imported.size()?imported[index]:0;
}
bool ReadNativeVisualTreatmentEnabled() {
    if(const int value=ConfiguredVisualTreatment();value>=0)return value!=0;
    static const bool imported=ReadVideoRegistryValue("g_VisualTreatment",1)!=0;
    return imported;
}
unsigned ReadNativeVisualTreatmentMode() {
    return ReadVideoRegistryValue("VTMode");
}
void SetNativeAntiAliasingSupport(unsigned samples){antiAliasingSupport=samples;}
unsigned NativeAntiAliasingSupport(){return antiAliasingSupport;}
unsigned NativeAntiAliasingMaximum(){
    unsigned count=0;for(unsigned samples=2;samples<=16;samples<<=1)if(antiAliasingSupport&samples)++count;
    return count?count-1:0;
}
render::gpu::SamplerDesc NativeTextureFiltering(unsigned level,
        const render::DeviceFeatures& features,unsigned vendorId) {
    using namespace render::gpu;
    SamplerDesc sampler;
    // RenderState6CFCE0/FilteringLevel6C1500 and ShaderResources defaults
    // use the same min/mag capability checks and Matrox exclusion.
    const bool anisotropic=level==2;
    sampler.minFilter=anisotropic&&features.minAnisotropy&&vendorId!=0x102bu?Filter::Anisotropic:Filter::Linear;
    sampler.magFilter=anisotropic&&features.magAnisotropy&&vendorId!=0x102bu?Filter::Anisotropic:Filter::Linear;
    sampler.mipFilter=level?MipFilter::Linear:MipFilter::Nearest;
    sampler.anisotropy=anisotropic?features.maxAnisotropy:1;
    return sampler;
}
unsigned NativeAntiAliasingSamples(unsigned quality,unsigned supported,bool normalizeVulkan) {
    if(!quality||(quality&0x80000000u))return 1;
    unsigned count=0;
    for(unsigned samples=2;samples<=16;samples<<=1)if(supported&samples)++count;
    // Quality zero is Off. The first supported MSAA mode occupies index zero
    // in 006BFAB0's enumeration and is therefore skipped by positive quality.
    const unsigned maximum=count?count-1:0;
    unsigned remaining=normalizeVulkan?std::min(quality,maximum):quality;
    if(!remaining)return 1;
    for(unsigned samples=2;samples<=16;samples<<=1)
        if((supported&samples)&&remaining--==0)return samples;
    return 1;
}
}
