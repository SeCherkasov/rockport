#pragma once
// Shared host-side DDS importer and native TPK writer.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
namespace fs = std::filesystem;
using Bytes = std::vector<std::uint8_t>;
static std::uint32_t read32(const Bytes& b, std::size_t p) {
    if (p + 4 > b.size()) throw std::runtime_error("truncated metadata or DDS");
    return b[p] | (std::uint32_t(b[p+1]) << 8) | (std::uint32_t(b[p+2]) << 16) | (std::uint32_t(b[p+3]) << 24);
}
static void put32(Bytes& b, std::size_t p, std::uint32_t v) {
    if (p + 4 > b.size()) throw std::runtime_error("invalid output field");
    for (unsigned i=0;i<4;++i) b[p+i] = std::uint8_t(v >> (8*i));
}
static void append(Bytes& b, const Bytes& v) { b.insert(b.end(), v.begin(), v.end()); }
static Bytes read_file(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read " + path.string());
    return Bytes(std::istreambuf_iterator<char>(in), {});
}
static Bytes slice(const Bytes& b, std::size_t p, std::size_t n) {
    if (p > b.size() || n > b.size()-p) throw std::runtime_error("metadata range exceeds file");
    return Bytes(b.begin()+p, b.begin()+p+n);
}
static Bytes chunk(std::uint32_t id, const Bytes& payload) {
    if (payload.size() > 0xffffffffu) throw std::runtime_error("texture pack too large");
    Bytes result(8); put32(result,0,id); put32(result,4,payload.size()); append(result,payload); return result;
}
static std::uint32_t hash_name(const std::string& text) {
    std::uint32_t h=0xffffffffu;
    for (unsigned char c:text) h=h*33+c;
    return h;
}
static unsigned log2_exact(unsigned v) {
    if (!v || (v & (v-1)) || v>32768) throw std::runtime_error("DDS dimensions must be powers of two <=32768");
    unsigned n=0;while(v>1){v>>=1;++n;}return n;
}
static std::size_t mip_bytes(unsigned w,unsigned h,unsigned block) {
    return std::size_t(std::max(1u,(w+3)/4))*std::max(1u,(h+3)/4)*block;
}
struct Texture { std::string name; std::uint32_t hash; Bytes record,platform,pixels; };
static int build_texture_pack(const fs::path& input,const fs::path& output,
                              const std::string& identity,std::uint32_t packKey,
                              const std::string& prefix,const fs::path& metadata = {},
                              const std::string& mixedIdentity = {},
                              const std::vector<Texture>& extraTextures = {},
                              const std::string& mappingRole = {}) {
    std::vector<std::pair<std::string,std::uint32_t>> mappings;
    std::vector<Texture> textures;
    if(!input.empty()) for(const auto& item:fs::recursive_directory_iterator(input)) {
        if(!item.is_regular_file() || item.path().extension()!=".dds") continue;
        const std::string original=item.path().stem().string();
        const std::string name=prefix+original;const auto hash=hash_name(name);
        mappings.emplace_back(original,hash);
        const Bytes dds=read_file(item.path());
        if(dds.size()<128 || std::memcmp(dds.data(),"DDS ",4) || read32(dds,4)!=124 || read32(dds,76)!=32)
            throw std::runtime_error("invalid DDS header: "+name);
        const auto fourcc=read32(dds,84);unsigned block=0;std::uint32_t format=fourcc;
        if(fourcc==0x31545844u) block=8; else if(fourcc==0x33545844u || fourcc==0x35545844u) block=16;
        else if(!fourcc && read32(dds,80)==0x41 && read32(dds,88)==32 &&
                read32(dds,92)==0xff0000 && read32(dds,96)==0xff00 &&
                read32(dds,100)==0xff && read32(dds,104)==0xff000000) format=21;
        else throw std::runtime_error("DDS must be DXT1/3/5 or BGRA8: "+name);
        const unsigned w=read32(dds,16),h=read32(dds,12),levels=std::max(1u,read32(dds,28));
        const unsigned lw=log2_exact(w),lh=log2_exact(h);
        if(read32(dds,24)>1 || read32(dds,112) || levels>std::max(lw,lh)+1)
            throw std::runtime_error("DDS must be a 2D mip chain: "+name);
        std::size_t size=0;for(unsigned mip=0;mip<levels;++mip) size+=block?mip_bytes(std::max(1u,w>>mip),std::max(1u,h>>mip),block):std::size_t(std::max(1u,w>>mip))*std::max(1u,h>>mip)*4;
        if(dds.size()!=128+size) {
            // Supplied manual-package artwork retains unused complete
            // mip tails beyond the DDS-declared level count. Validate that
            // exact envelope, then preserve only the authored active levels.
            std::size_t full=size;
            for(unsigned mip=levels;mip<=std::max(lw,lh);++mip)
                full+=block?mip_bytes(std::max(1u,w>>mip),std::max(1u,h>>mip),block):std::size_t(std::max(1u,w>>mip))*std::max(1u,h>>mip)*4;
            if(dds.size()!=128+full) throw std::runtime_error("DDS payload size mismatch: "+name);
        }
        // PC texture records: runtime pointers start null. Compression and mip
        // flags follow the original pack's DXT1/single-level and DXT5/mip templates.
        Texture t{name,hash,Bytes(124),Bytes(32),slice(dds,128,size)};
        put32(t.record,0x28,0x001a93cfu);
        t.record[0x4a]=block ? (levels>1 ? 0x26 : 0x22) : 0x20;
        t.record[0x51]=5; t.record[0x55]=2; t.record[0x56]=1;
        t.record[0x63]=1; t.record[0x65]=1;
        put32(t.platform,8,1); put32(t.platform,12,5); put32(t.platform,16,6);
        std::fill(t.record.begin()+12,t.record.begin()+36,0);
        std::copy_n(name.begin(),std::min<std::size_t>(24,name.size()),t.record.begin()+12);
        put32(t.record,0x24,hash);put32(t.record,0x38,size);put32(t.record,0x40,block?mip_bytes(w,h,block):std::size_t(w)*h*4);
        t.record[0x44]=w&255;t.record[0x45]=w>>8;t.record[0x46]=h&255;t.record[0x47]=h>>8;
        t.record[0x48]=lw;t.record[0x49]=lh;t.record[0x4e]=levels;put32(t.platform,20,format);
        textures.push_back(std::move(t));
    }
    for (const auto& texture : extraTextures) {
        if (texture.name.rfind(prefix, 0) != 0)
            throw std::runtime_error("imported texture has incompatible private prefix");
        mappings.emplace_back(texture.name.substr(prefix.size()), texture.hash);
        textures.push_back(texture);
    }
    if(textures.empty()) throw std::runtime_error("no DDS textures");
    std::sort(textures.begin(),textures.end(),[](const auto& a,const auto& b){return a.hash<b.hash;});
    Bytes hash_table,record_table,platform_table,pixels;
    for(std::size_t i=0;i<textures.size();++i) {
        auto& t=textures[i];
        if(i && textures[i-1].hash==t.hash) throw std::runtime_error("duplicate texture hash: "+t.name);
        Bytes pair(8);put32(pair,0,t.hash);append(hash_table,pair);
        put32(t.record,0x30,pixels.size());append(record_table,t.record);append(platform_table,t.platform);append(pixels,t.pixels);
    }
    Bytes owner(124);
    put32(owner,0,4);
    if(identity.size()>27) throw std::runtime_error("pack identity too long");
    std::copy(identity.begin(),identity.end(),owner.begin()+4);
    const auto& mixed=mixedIdentity.empty()?identity:mixedIdentity;
    if(mixed.size()>63) throw std::runtime_error("mixed pack identity too long");
    std::copy(mixed.begin(),mixed.end(),owner.begin()+0x20);
    put32(owner,0x60,packKey);
    Bytes head=chunk(0x33310001u,owner);
    append(head,chunk(0x33310002u,hash_table));append(head,chunk(0x33310004u,record_table));append(head,chunk(0x33310005u,platform_table));
    Bytes body=chunk(0,Bytes(48));append(body,chunk(0xb3310000u,head));
    // Reserve one extra alignment block between header and data.
    append(body,chunk(0,Bytes(128+((128-((8+body.size()+8)%128))%128))));
    Bytes info(24);put32(info,8,1);put32(info,12,packKey);
    Bytes data=chunk(0x33320001u,info);
    append(data,chunk(0,Bytes(80)));
    Bytes payload(120,0x11);append(payload,pixels);
    append(data,chunk(0x33320002u,payload));append(body,chunk(0xb3320000u,data));
    const Bytes result=chunk(0xb3300000u,body);
    if(!output.parent_path().empty())fs::create_directories(output.parent_path());
    std::ofstream out(output,std::ios::binary);out.write(reinterpret_cast<const char*>(result.data()),result.size());
    if(!out) throw std::runtime_error("cannot write output");
    if(!metadata.empty()) {
        std::ofstream mapping(metadata);
        mapping << "{\"textures\":[";
        std::sort(mappings.begin(),mappings.end());
        bool first=true;
        for(const auto& item:mappings) {
            if(item.first.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-")!=std::string::npos)
                throw std::runtime_error("unsupported texture name in metadata");
            if(!first) mapping << ','; first=false;
            mapping << "[\"" << item.first << "\",\"0x" << std::hex << item.second << '"';
            if(!mappingRole.empty()) {
                // SKY_ names denote coloured sky artwork, even in a pack whose
                // other records are resources for effects. Preserve baseline skies.
                const auto role=mappingRole=="shader-resource" && item.first.rfind("SKY_",0)==0
                    ? "primary-image" : mappingRole;
                mapping << ",\"" << role << '"';
            }
            mapping << ']';
        }
        mapping << "]}\n";
        if(!mapping) throw std::runtime_error("cannot write metadata");
    }
    std::cout<<textures.size()<<" textures, "<<result.size()<<" bytes: "<<output.string()<<'\n';return 0;
}
