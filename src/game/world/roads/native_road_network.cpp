#include "platform/game_directory.h"
#include "game/world/roads/native_road_network.h"
#include <bit>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <limits>
#include <fstream>
#include <sstream>

namespace nfs::world {
namespace {
using Bytes=std::span<const unsigned char>;
unsigned Word(Bytes b,std::size_t p) { unsigned v; std::memcpy(&v,b.data()+p,4); return v; }
unsigned Half(Bytes b,std::size_t p) { unsigned short v; std::memcpy(&v,b.data()+p,2); return v; }
bool Range(Bytes b,std::size_t p,std::size_t n) { return p<=b.size()&&n<=b.size()-p; }
float LengthScale(void*) { return std::bit_cast<float>(0x3c7a00fau); } // 88D560
float LaneScale(void*) { return std::bit_cast<float>(0x3c480640u); } // 88D520
float ControlScale(void*,bool start) { return start ? 0.007629511f : std::bit_cast<float>(0x3bfa00fau); }
unsigned LaneMask(void*,unsigned lane) {
    constexpr unsigned masks[]={0x402,2,0xffffdf5b,0x472,0xffffdf7f,0x402,0x402,0xffffffff};
    return lane<8 ? masks[lane] : 0;
}
unsigned LaneRunMask(void*,unsigned lane) {
    constexpr unsigned masks[]={0xffffdf7f,2,0xffffdf7f,0xffffdf7b,0xffffdf7f,0x402,0xffffdf7f,0xffffffff};
    return lane<8 ? masks[lane] : 0;
}
bool False(void*) { return false; }
void NoTrail(WRoadNav&,unsigned) {}
}
bool NativeRoadNetwork::Load(const std::filesystem::path& path,std::string& error) {
    // 789980/76CEB0: CARP owns the RN and sparse collision-grid tables.
    NativeRoadNetwork next;
    std::error_code ec;
    const auto fileSize=std::filesystem::file_size(path,ec);
    if(ec||fileSize>64u*1024u*1024u) {error="road track bundle exceeds bounded resident image";return false;}
    if (!next.bundle_.Read(path,error)) return false;
    const auto b=next.bundle_.Bytes();
    std::size_t root=0,rootEnd=0;
    bool malformed=false;
    std::function<void(std::size_t,std::size_t,unsigned)> walk=[&](auto p,auto end,unsigned depth) {
        if(depth>12) { malformed=true; return; }
        while(p<end) {
            if(end-p<8 || Word(b,p+4)>end-p-8) { malformed=true; return; }
            const unsigned id=Word(b,p),size=Word(b,p+4);
            if(id==0x3b800u) {
                auto aligned=(p+8+15)&~std::size_t(15);
                if(Range(b,aligned,16)&&Word(b,aligned)==0x43415250u) {
                    if(root)malformed=true;
                    root=aligned;rootEnd=p+8+size;
                }
            }
            if(id&0x80000000u) walk(p+8,p+8+size,depth+1);
            p+=8+size;
        }
    };
    walk(0,b.size(),0);
    if(malformed||!root) { error="track has no valid CARP resource group"; return false; }
    auto group=[&](std::size_t p,unsigned tag)->std::size_t {
        if(p<root||p>rootEnd||rootEnd-p<16||(Word(b,p+4)&2)==0) return 0;
        const auto offset=std::size_t(Word(b,p+12))*16;
        if(offset>rootEnd-p) return 0;
        const auto first=Word(b,p+4)>>5,second=Word(b,p+8);
        if(std::size_t(first)+second>(rootEnd-p-offset)/16) return 0;
        for(std::size_t i=0;i<std::size_t(first)+second;++i) {
            auto row=p+offset+i*16;
            if(Word(b,row)==tag) return row;
        }
        return 0;
    };
    auto payload=[&](std::size_t p)->std::size_t {
        if(p<root||p>rootEnd||rootEnd-p<16||(Word(b,p+4)&2)==0) return 0;
        const auto offset=Word(b,p+12),size=Word(b,p+4)>>8;
        return offset<=rootEnd-p&&size<=rootEnd-p-offset ? p+offset : 0;
    };
    const auto rn=group(root,0x524e6770),cd=group(root,0x43446174);
    const auto header=payload(group(rn,0x524e6864));
    if(!header||!Range(b,header,10)) { error="missing RNhd road network header"; return false; }
    next.nodesCount_=Half(b,header+2); next.segmentsCount_=Half(b,header+4);
    // RNpf carries its own authoritative row count. Stock RNhd +6 is zero
    // even though its RNpf table is populated (789980 publishes both).
    const auto profilesRow=group(rn,0x524e7066);
    next.profilesCount_=profilesRow ? Word(b,profilesRow+8) : 0;
    next.roadsCount_=Half(b,header+8);
    auto table=[&](unsigned tag,unsigned count,unsigned stride,std::size_t& out) {
        const auto row=group(rn,tag); out=payload(row);
        return out&&Word(b,row+8)==count&&(Word(b,row+4)>>8)>=std::size_t(count)*stride;
    };
    if(!next.nodesCount_||!next.segmentsCount_||next.nodesCount_>32767||next.segmentsCount_>32767||!table(0x524e6e64,next.nodesCount_,32,next.nodes_)||
       !table(0x524e7367,next.segmentsCount_,22,next.segments_)||
       !table(0x524e7066,next.profilesCount_,64,next.profiles_)||
       !table(0x524e7264,next.roadsCount_,8,next.roads_)) {
        error="invalid road network table sizes"; return false;
    }
    for(unsigned i=0;i<next.nodesCount_;++i) {
        const auto p=next.nodes_+i*32;
        for(unsigned axis=0;axis<3;++axis)
            if(!std::isfinite(std::bit_cast<float>(Word(b,p+axis*4)))) { error="non-finite road node"; return false; }
        const short profile=static_cast<short>(Half(b,p+14));
        if(profile>=0&&unsigned(profile)>=next.profilesCount_) { error="invalid road node profile"; return false; }
        if(Half(b,p+12)!=i||b[p+16]>7) {error="invalid road node adjacency header";return false;}
        for(unsigned j=0;j<b[p+16];++j)
            if(Half(b,p+18+j*2)>=next.segmentsCount_) {error="invalid road node adjacency segment";return false;}
    }
    for(unsigned i=0;i<next.segmentsCount_;++i) {
        auto p=next.segments_+i*22;
        if(Half(b,p)>=next.nodesCount_||Half(b,p+2)>=next.nodesCount_) { error="invalid road segment node"; return false; }
        const auto flags=Half(b,p+10);
        if(!(flags&1)&&(flags&0x80)&&Half(b,p+6)>=next.roadsCount_) {error="invalid road shortcut owner";return false;}
    }
    for(unsigned i=0;i<next.profilesCount_;++i) {
        const auto p=next.profiles_+i*64;
        if(b[p]>15||b[p+1]>b[p]) { error="invalid road lane profile"; return false; }
    }
    next.grid_=payload(group(cd,0x43477264));
    const auto cellRow=group(cd,0x4347636e),cellPayload=payload(cellRow);
    if(!next.grid_||!Range(b,next.grid_,32)||!cellPayload) { error="missing authored road spatial grid"; return false; }
    const auto rows=Word(b,next.grid_+24),columns=Word(b,next.grid_+28);
    if(!rows||!columns||rows>65536||columns>65536||std::uint64_t(rows)*columns>65536) { error="invalid road grid dimensions"; return false; }
    next.cells_.assign(rows*columns,0);
    auto cell=cellPayload; const auto cellEnd=cellPayload+(Word(b,cellRow+4)>>8);
    for(unsigned i=0;i<Word(b,cellRow+8);++i) {
        if(!Range(b,cell,20)||cell>cellEnd||cellEnd-cell<20) { error="truncated road grid cell"; return false; }
        const unsigned count=b[cell+8]+b[cell+9]+b[cell+10]+b[cell+11],index=Half(b,cell+4);
        const auto size=20+count*4;
        if(index>=next.cells_.size()||next.cells_[index]||size>cellEnd-cell||Half(b,cell+18)+unsigned(b[cell+11])*4>count*4) { error="invalid road grid cell"; return false; }
        for(unsigned j=0;j<b[cell+11];++j)
            if(Half(b,cell+20+Half(b,cell+18)+j*4)>=next.segmentsCount_) { error="invalid road grid segment"; return false; }
        next.cells_[index]=cell; cell+=size;
    }
    if(cell!=cellEnd) { error="road grid cell extent mismatch"; return false; }
    *this=std::move(next); error.clear(); return true;
}
bool NativeRoadNetwork::LoadFromRoot(const std::filesystem::path& root,std::string& error) {
    std::ifstream input(::nfs::platform::BundledAssetPath("manifests/race-world.txt"));
    if(!input) {error="cannot open race-world.txt";return false;}
    std::string line;
    while(std::getline(input,line)) {
        std::istringstream fields(line);std::string tag,path;
        if(!(fields>>tag)||tag.front()=='#')continue;
        if(tag=="track"&&fields>>path) {
            const std::filesystem::path relative(path);
            if(relative.is_absolute()||std::find(relative.begin(),relative.end(),"..")!=relative.end()) {error="invalid track bundle path";return false;}
            return Load(root/relative,error);
        }
    }
    error="race-world.txt has no track bundle";return false;
}
std::span<const unsigned char> NativeRoadNetwork::Nodes() const { return bundle_.Bytes().subspan(nodes_,nodesCount_*32); }
std::span<const unsigned char> NativeRoadNetwork::Segments() const { return bundle_.Bytes().subspan(segments_,segmentsCount_*22); }
std::span<const unsigned char> NativeRoadNetwork::Roads() const { return bundle_.Bytes().subspan(roads_,roadsCount_*8); }
const unsigned char* NativeRoadNetwork::NodeData(void* p) { return static_cast<NativeRoadNetwork*>(p)->Nodes().data(); }
const unsigned char* NativeRoadNetwork::SegmentData(void* p) { return static_cast<NativeRoadNetwork*>(p)->Segments().data(); }
const unsigned char* NativeRoadNetwork::ProfileData(void* p) { auto& s=*static_cast<NativeRoadNetwork*>(p); return s.bundle_.Bytes().data()+s.profiles_; }
const unsigned char* NativeRoadNetwork::RoadData(void* p) { return static_cast<NativeRoadNetwork*>(p)->Roads().data(); }
const void* NativeRoadNetwork::GridData(void* p) { auto& s=*static_cast<NativeRoadNetwork*>(p); return s.bundle_.Bytes().data()+s.grid_; }
const unsigned char* NativeRoadNetwork::CellData(void* p,const void*,unsigned index) { auto& s=*static_cast<NativeRoadNetwork*>(p); return index<s.cells_.size()&&s.cells_[index] ? s.bundle_.Bytes().data()+s.cells_[index] : nullptr; }
RoadSearchSource NativeRoadNetwork::Search() { return {{this,NodeData,SegmentData},RoadData,LengthScale}; }
RoadNavigationBindings NativeRoadNetwork::Navigation() {
    continuation_={LaneRunMask,False,nullptr,RoadData};
    return {{{{this,NodeData,SegmentData},ProfileData,reinterpret_cast<RoadLaneProfile*>(fallback_.data()),LaneScale,LengthScale},ControlScale},
            LaneMask,{GridData,CellData,[](void* p){return int(static_cast<NativeRoadNetwork*>(p)->segmentsCount_);}},&continuation_,NoTrail,False};
}
}
