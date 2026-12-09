// Host C++17 packer for externally supplied profile artwork.
#include "texture_pack_builder.h"
#include <set>
#include <sstream>

namespace {
int BuildRoleMappings(const fs::path& input,const fs::path& output) {
    if(fs::absolute(input).lexically_normal()==fs::absolute(output).lexically_normal() ||
       (fs::exists(output) && fs::equivalent(input,output)))
        throw std::runtime_error("mapping output aliases external role input");
    const Bytes source=read_file(input);
    if(source.size()>1024*1024) throw std::runtime_error("role input is too large");
    std::istringstream lines(std::string(source.begin(),source.end()));
    std::string line,text="{\"textures\":[";
    std::set<std::uint32_t> keys;
    auto key=[](const std::string& name) {
        if(name.empty() || name.find_first_not_of(
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-")!=std::string::npos)
            throw std::runtime_error("invalid mapping resource identity");
        if(name.rfind("0x",0)!=0) return hash_name(name);
        if(name.size()<3 || name.size()>10 || name.find_first_not_of("0123456789abcdefABCDEF",2)!=std::string::npos)
            throw std::runtime_error("invalid hexadecimal mapping key");
        return static_cast<std::uint32_t>(std::stoul(name,nullptr,16));
    };
    while(std::getline(lines,line)) {
        std::istringstream fields(line); std::string from,to,role,extra;
        if(!(fields>>from) || from[0]=='#') continue;
        if(!(fields>>to>>role) || fields>>extra) throw std::runtime_error("expected source replacement role");
        const bool valid=role=="normal-data" || role=="specular-data" || role=="opacity-mask" ||
            role=="noise" || role=="mask" || role=="effect-data" || role=="effect-artwork" ||
            role=="reflection" || role=="lookup" || role=="shader-resource" || role=="primary-image";
        const auto fromKey=key(from),toKey=key(to);
        if(!valid || !fromKey || !toKey || !keys.insert(fromKey).second)
            throw std::runtime_error("invalid role or duplicate/zero mapping key");
        if(keys.size()!=1) text+=',';
        text+="[\""+from+"\",\""+to+"\",\""+role+"\"]";
    }
    if(keys.empty()) throw std::runtime_error("empty role mapping input");
    text+="]}\n";
    if(!output.parent_path().empty()) fs::create_directories(output.parent_path());
    std::ofstream destination(output,std::ios::binary);
    destination.write(text.data(),text.size());
    if(!destination) throw std::runtime_error("cannot write role metadata");
    std::cout<<keys.size()<<" role mappings: "<<output.string()<<'\n';
    return 0;
}

void ValidateFrontendFaces(const fs::path& directory) {
    const char* tags[] = {"QRACE", "CAREER", "CSHOP", "CARLOT"};
    const char* faces[] = {"XPOS", "XNEG", "YPOS", "YNEG", "ZPOS", "ZNEG"};
    unsigned count=0;
    for (const auto& entry : fs::recursive_directory_iterator(directory))
        if (entry.is_regular_file() && entry.path().extension()==".dds") ++count;
    if (count!=24) throw std::runtime_error("frontend cube pack requires exactly 24 authored faces");
    for (const char* tag : tags) for (const char* face : faces) {
        const std::string name=std::string(tag)+"_"+face+".dds";
        const Bytes dds=read_file(directory/name);
        // Exact supplied 4.2 files: a single 256x256 BGRA8 level, with alpha.
        // Reject compressed, resized, opaque or oversized faces before packing.
        if (dds.size()!=128+256*256*4 || std::memcmp(dds.data(),"DDS ",4) ||
            read32(dds,4)!=124 || read32(dds,12)!=256 || read32(dds,16)!=256 ||
            read32(dds,24)>1 || read32(dds,28)!=1 || read32(dds,76)!=32 ||
            read32(dds,80)!=0x41 || read32(dds,84)!=0 || read32(dds,88)!=32 ||
            read32(dds,92)!=0xff0000 || read32(dds,96)!=0xff00 ||
            read32(dds,100)!=0xff || read32(dds,104)!=0xff000000 || read32(dds,112)!=0)
            throw std::runtime_error("invalid authored frontend cube face: "+name);
    }
}

// RVM_MASK is stock InGameA artwork, absent in the frontend residency set.
// Import only that record into the private bank so preparation need not load
// the whole gameplay pack. ASI 0x1003427f..a4 requests this exact stock name.
Texture ImportProfileTexture(const fs::path& path,bool xenon) {
    const Bytes bytes = read_file(path);
    constexpr std::uint32_t stockKey = 0xcf29d0dfu;
    Texture found;
    unsigned matches = 0;
    auto children = [&](std::size_t start, std::size_t end, auto&& visit) {
        while (start < end) {
            if (end - start < 8) throw std::runtime_error("truncated stock texture chunk");
            const auto id = read32(bytes,start), size = read32(bytes,start+4);
            const auto payload = start+8;
            if (size > end-payload) throw std::runtime_error("stock texture chunk exceeds parent");
            visit(id,payload,static_cast<std::size_t>(size));
            start = payload+size;
        }
    };
    children(0,bytes.size(),[&](auto id,auto pack,auto packSize) {
        if (id != 0xb3300000u) return;
        std::size_t records=0,recordBytes=0,platforms=0,platformBytes=0,pixels=0,pixelBytes=0;
        children(pack,pack+packSize,[&](auto section,auto payload,auto size) {
            if (section!=0xb3310000u && section!=0xb3320000u) return;
            children(payload,payload+size,[&](auto part,auto data,auto length) {
                if (part==0x33310004u) {
                    if(records) throw std::runtime_error("duplicate stock texture record table");
                    records=data;recordBytes=length;
                } else if(part==0x33310005u) {
                    if(platforms) throw std::runtime_error("duplicate stock texture platform table");
                    platforms=data;platformBytes=length;
                } else if(part==0x33320002u) {
                    if(pixels) throw std::runtime_error("duplicate stock texture pixel table");
                    pixels=data;pixelBytes=length;
                }
            });
        });
        if (!records) return;
        if(recordBytes%124 || !platforms || platformBytes!=recordBytes/124*32)
            throw std::runtime_error("invalid stock texture table extents");
        for(std::size_t index=0;index<recordBytes/124;++index) {
            const auto record=records+index*124;
            if(!xenon && read32(bytes,record+0x24)!=stockKey) continue;
            if(++matches!=1) throw std::runtime_error("profile import requires exactly one texture");
            const auto platform=platforms+index*32;
            const auto offset=read32(bytes,record+0x30),size=read32(bytes,record+0x38);
            // Exact supported stock resource contract: 256x64, one DXT3 level.
            if(!xenon && (std::memcmp(bytes.data()+record+12,"RVM_MASK\0",9) ||
               read32(bytes,record+0x44)!=0x00400100u || bytes[record+0x4e]!=1 ||
               read32(bytes,platform+20)!=0x33545844u || size!=16384))
                throw std::runtime_error("unsupported or truncated stock RVM_MASK");
            if(!pixels || pixelBytes<120 || offset>pixelBytes-120 || size>pixelBytes-120-offset)
                throw std::runtime_error("profile imported pixels exceed their mapped chunk");
            unsigned length=0;
            while(length<24 && bytes[record+12+length]) ++length;
            if(!length || length==24) throw std::runtime_error("invalid source texture name");
            const std::string original(bytes.begin()+record+12,bytes.begin()+record+12+length);
            if(hash_name(original)!=read32(bytes,record+0x24))
                throw std::runtime_error("source texture name/key mismatch");
            if(xenon) {
                const unsigned dimensions=read32(bytes,record+0x44),w=dimensions&65535,h=dimensions>>16;
                const unsigned levels=bytes[record+0x4e],format=read32(bytes,platform+20);
                const unsigned lw=log2_exact(w),lh=log2_exact(h);
                if(!levels || levels>std::max(lw,lh)+1 || bytes[record+0x48]!=lw || bytes[record+0x49]!=lh)
                    throw std::runtime_error("invalid imported atlas dimensions/levels");
                const unsigned block=format==0x31545844u?8:
                    (format==0x33545844u || format==0x35545844u)?16:0;
                if(!block && format!=21) throw std::runtime_error("unsupported imported atlas format");
                std::size_t minimum=0,aligned=0;
                for(unsigned mip=0;mip<levels;++mip) {
                    const unsigned mw=std::max(1u,w>>mip),mh=std::max(1u,h>>mip);
                    const std::size_t n=block?mip_bytes(mw,mh,block):std::size_t(mw)*mh*4;
                    minimum+=n; aligned+=(n+4095)&~std::size_t(4095);
                }
                if(size<minimum || size>aligned)
                    throw std::runtime_error("imported atlas bytecount disagrees with dimensions/format/levels");
            }
            const std::string name=(xenon?"X360_XENON_":"X360_")+original;
            if(name.size()>23) throw std::runtime_error("private texture name exceeds record capacity");
            found={name,hash_name(name),slice(bytes,record,124),slice(bytes,platform,32),
                   slice(bytes,pixels+120+offset,size)};
            std::fill_n(found.record.begin(),36,0);
            std::copy(name.begin(),name.end(),found.record.begin()+12);
            put32(found.record,0x24,found.hash);
            std::fill_n(found.platform.begin(),8,0);
        }
    });
    if(matches!=1) throw std::runtime_error("required profile source texture not found");
    return found;
}
}

int main(int argc,char** argv) try {
    if(argc==4 && std::string(argv[1])=="mappings") return BuildRoleMappings(argv[2],argv[3]);
    if (argc==5 && std::string(argv[1])=="frontend") {
        ValidateFrontendFaces(argv[2]);
        return build_texture_pack(argv[2],argv[3],"XBOX360_FRONTEND",hash_name("XBOX360_FRONTEND"),
            "X360_FE_",argv[4],{},{},"reflection");
    }
    if(argc==5 && std::string(argv[1])=="xenon") {
        auto aliases=[](const fs::path& a,const fs::path& b) {
            return fs::absolute(a).lexically_normal()==fs::absolute(b).lexically_normal() ||
                (fs::exists(a) && fs::exists(b) && fs::equivalent(a,b));
        };
        if(aliases(argv[2],argv[3]) || aliases(argv[2],argv[4]) || aliases(argv[3],argv[4]))
            throw std::runtime_error("Xenon output aliases another input/output");
        const std::vector<Texture> imports{ImportProfileTexture(argv[2],true)};
        return build_texture_pack({},argv[3],"XBOX360_XENON",hash_name("XBOX360_XENON"),
            "X360_XENON_",argv[4],{},imports,"shader-resource");
    }
    if(argc!=4 && argc!=5) throw std::runtime_error("usage: build_profile_textures <dds-directory> <output.tpk> <output.json> [stock-InGameA.bun]");
    std::vector<Texture> imports;
    if(argc==5) imports.push_back(ImportProfileTexture(argv[4],false));
    return build_texture_pack(argv[1],argv[2],"XBOX360_SUPPLEMENTAL",hash_name("XBOX360_SUPPLEMENTAL"),"X360_",argv[3],{},imports,"shader-resource");
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
