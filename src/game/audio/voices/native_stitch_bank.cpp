#include "game/audio/voices/native_stitch_bank.h"
#include <fstream>
#include <stdexcept>
namespace nfs::audio {
namespace {
using Bytes=std::span<const std::uint8_t>;
bool Range(Bytes b,std::size_t p,std::size_t n){return p<=b.size()&&n<=b.size()-p;}
unsigned Word(Bytes b,std::size_t p){
    if(!Range(b,p,4))throw std::runtime_error("truncated cSTICH word");
    return unsigned(b[p])|unsigned(b[p+1])<<8|unsigned(b[p+2])<<16|unsigned(b[p+3])<<24;
}
unsigned Half(Bytes b,std::size_t p){
    if(!Range(b,p,2))throw std::runtime_error("truncated cSTICH half word");
    return unsigned(b[p])|unsigned(b[p+1])<<8;
}
struct Chunk {unsigned id;Bytes payload;std::size_t next;};
Chunk ReadChunk(Bytes b,std::size_t p){
    if(!Range(b,p,8))throw std::runtime_error("truncated cSTICH chunk");
    const auto length=std::size_t(Word(b,p+4));
    if(length>b.size()-p-8)throw std::runtime_error("invalid cSTICH chunk length");
    return {Word(b,p),b.subspan(p+8,length),p+8+length};
}
}
bool NativeStitchBank::Load(const std::filesystem::path& path,std::string& error){
    std::ifstream in(path,std::ios::binary);
    if(!in){error="cannot open cSTICH package: "+path.string();return false;}
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};
    return Decode(bytes,error);
}
bool NativeStitchBank::Decode(std::span<const std::uint8_t> bytes,std::string& error){
    try {
        std::array<std::vector<Stitch>,3> next;
        const auto readStitches=[&](Bytes data){
            for(std::size_t p=0;p<data.size();){
                const auto descriptor=ReadChunk(data,p);
                // The original stops at the first other subchunk.
                if(descriptor.id!=0x0003b502u)break;
                const auto record=descriptor.payload;
                if(!Range(record,0,0x14))throw std::runtime_error("truncated cSTICH descriptor");
                const auto category=std::int8_t(record[8]);
                const unsigned count=record[9];
                if(count>18)throw std::runtime_error("cSTICH exceeds wrapper sample capacity");
                const auto samples=ReadChunk(data,descriptor.next);
                if(std::size_t(count)>samples.payload.size()/16)
                    throw std::runtime_error("truncated cSTICH samples");
                if(category>=0&&category<3){
                    auto& stitch=next[unsigned(category)].emplace_back();
                    stitch.header={Word(record,0),Word(record,4)};
                    for(unsigned i=0;i<6;++i)stitch.unk_0a[i]=record[10+i];
                    for(unsigned i=0;i<count;++i){
                        const std::size_t at=std::size_t(i)*16;
                        const auto b=samples.payload;
                        stitch.samples.push_back({b[at],std::int8_t(b[at+1]),
                            std::uint16_t(Half(b,at+2)),std::uint16_t(Half(b,at+4)),
                            std::uint16_t(Half(b,at+6)),std::uint16_t(Half(b,at+8)),
                            std::uint16_t(Half(b,at+10)),std::int16_t(Half(b,at+12)),b[at+14],b[at+15]});
                    }
                }
                p=samples.next;
            }
        };
        const auto visit=[&](auto&& self,Bytes data,unsigned depth)->void{
            if(depth>32)throw std::runtime_error("cSTICH container nesting is too deep");
            for(std::size_t p=0;p<data.size();){
                const auto chunk=ReadChunk(data,p);
                if(chunk.id==0x8003b500u)readStitches(chunk.payload);
                else if(chunk.id&0x80000000u)self(self,chunk.payload,depth+1);
                p=chunk.next;
            }
        };
        visit(visit,bytes,0);
        if(next[0].empty()&&next[1].empty()&&next[2].empty())
            throw std::runtime_error("package has no cSTICH records");
        categories_=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
const NativeStitchBank::Stitch& NativeStitchBank::Get(unsigned category,unsigned index) const{
    return categories_.at(category).at(index);
}
std::span<const NativeStitchBank::Stitch> NativeStitchBank::Category(unsigned category) const{
    return categories_.at(category);
}
}
