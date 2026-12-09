#include "game/render/lighting/xbox360_light_materials.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <vector>

namespace nfs::render::xbox360 {
namespace {
struct Entry { std::uint32_t key; std::array<std::uint32_t,30> values; };
std::vector<Entry> entries;
constexpr std::size_t kCount=48;
constexpr std::size_t kStride=4+30*4;
constexpr std::size_t kBytes=16+kCount*kStride+4;

std::uint32_t Read32(const unsigned char* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1])<<8) |
        (std::uint32_t(p[2])<<16) | (std::uint32_t(p[3])<<24);
}
std::uint32_t Crc32(const unsigned char* bytes,std::size_t size) {
    std::uint32_t crc=0xffffffffu;
    for(std::size_t i=0;i<size;++i) {
        crc^=bytes[i];
        for(unsigned bit=0;bit<8;++bit) crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));
    }
    return ~crc;
}
} // namespace

bool PrepareLightMaterials(const char* path) {
    if(LightMaterialsReady()) return true;
    if(!path) return false;
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file || file.tellg()!=static_cast<std::streamoff>(kBytes)) return false;
    std::array<unsigned char,kBytes> bytes{};
    file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(bytes.data()),bytes.size()) ||
       std::memcmp(bytes.data(),"XLM1",4)!=0 || Read32(bytes.data()+4)!=1 ||
       Read32(bytes.data()+8)!=kCount || Read32(bytes.data()+12)!=kStride ||
       Crc32(bytes.data(),bytes.size()-4)!=Read32(bytes.data()+bytes.size()-4)) return false;
    std::vector<Entry> prepared;
    prepared.reserve(kCount);
    for(std::size_t i=0;i<kCount;++i) {
        const auto* source=bytes.data()+16+i*kStride;
        Entry entry{Read32(source),{}};
        if(!prepared.empty() && entry.key<=prepared.back().key) return false;
        for(unsigned value=0;value<entry.values.size();++value) {
            entry.values[value]=Read32(source+4+value*4);
            float number;
            std::memcpy(&number,&entry.values[value],4);
            if(!std::isfinite(number)) return false;
        }
        prepared.push_back(entry);
    }
    entries=std::move(prepared);
    return true;
}
bool LightMaterialsReady() { return entries.size()==kCount; }

const MaterialLightingParameters& ResolveLightMaterial(
    const MaterialLightingParameters& original,LightMaterialCopy& copy) {
    std::uint32_t key;
    std::memcpy(&key,reinterpret_cast<const unsigned char*>(&original)+0xc,4);
    const auto found=std::lower_bound(entries.begin(),entries.end(),key,
        [](const Entry& entry,std::uint32_t sought){return entry.key<sought;});
    if(found==entries.end() || found->key!=key) return original;
    // Preserve only the proven prefix, including identity and platform/list
    // pointers. The extension is entirely supplied by the authored 30 floats.
    std::memcpy(&copy.parameters,&original,0x30);
    std::memcpy(reinterpret_cast<unsigned char*>(&copy)+0x30,found->values.data(),0x78);
    return copy.parameters;
}
} // namespace nfs::render::xbox360
