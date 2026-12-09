#include "game/audio/voices/native_collision_stitch_graph.h"
#include "platform/fp_environment.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>
namespace nfs::audio {
namespace {
unsigned Word(std::span<const std::uint8_t> b,std::size_t p){
    if(p>b.size()||b.size()-p<4)throw std::runtime_error("truncated collision stitch graph");
    return unsigned(b[p])|unsigned(b[p+1])<<8|unsigned(b[p+2])<<16|unsigned(b[p+3])<<24;
}
}
bool NativeCollisionStitchGraph::Load(const std::filesystem::path& path,std::string& error){
    try {
        std::ifstream in(path,std::ios::binary);
        std::vector<std::uint8_t> image{std::istreambuf_iterator<char>(in),{}};
        if(image.size()<0x5c||std::memcmp(image.data(),"ABKC",4))
            throw std::runtime_error("invalid collision stitch module");
        const auto section=std::size_t(Word(image,0x1c));
        if(section>image.size()||image.size()-section<0x40)
            throw std::runtime_error("truncated collision stitch section");
        const auto source=std::size_t(Word(image,section+0x2c)),bytes=std::size_t(Word(image,section+0x30));
        if(image[section+0x24]!=1||bytes!=0x2b4||source>image.size()||bytes>image.size()-source)
            throw std::runtime_error("unsupported collision stitch template");
        const auto player=Word(image,section+0x3c);
        if(player!=0x194)throw std::runtime_error("unsupported collision stitch player placement");
        core_.image_=std::move(image);
        core_.data_.assign(core_.image_.begin()+source+24,core_.image_.begin()+source+bytes);
        if(core_.U(0x24)!=10||core_.B(0x17c+14)!=7)
            throw std::runtime_error("invalid collision stitch parameter directory");
        const auto selector=std::size_t(core_.U(0x180));
        const unsigned count=Word(core_.image_,selector);
        if(!count||count>(core_.image_.size()-selector-4)/12)
            throw std::runtime_error("invalid collision stitch selector");
        samples_.clear();selectors_.clear();
        for(unsigned i=0;i<count;++i){
            const std::size_t row=selector+4+std::size_t(i)*12;
            if(Word(core_.image_,row)!=0xff00u||Word(core_.image_,row+8))
                throw std::runtime_error("unsupported collision stitch sample row");
            const unsigned sample=Word(core_.image_,row+4);
            selectors_.push_back(sample);
            if(std::find(samples_.begin(),samples_.end(),sample)==samples_.end())samples_.push_back(sample);
        }
        core_.image_.clear();core_.image_.shrink_to_fit();
        initial_=core_.data_;Restart();error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
void NativeCollisionStitchGraph::Restart(){core_.data_=initial_;player_={};finished_=false;}
void NativeCollisionStitchGraph::RequestRelease(){core_.W(0x10,1);}
unsigned NativeCollisionStitchGraph::Mux(unsigned p){
    const int index=core_.I(p+4);
    return index<=0||index>int(core_.B(p))?0:core_.U(p+4+unsigned(index)*4);
}
unsigned NativeCollisionStitchGraph::PlayerStep(unsigned p){
    auto& g=core_;const int wanted=std::clamp(g.I(p+24),0,2);
    const int current=std::int8_t(g.B(p+12)),kind=std::int8_t(g.B(p+16));
    player_.restart=false;
    if(wanted!=current){
        if(wanted==0)g.Byte(p+16,0xff);
        else if(wanted==1&&kind<0&&!(current==2&&g.B(p+13)==1)){
            player_.restart=true;g.Byte(p+16,0);
        }
        g.Byte(p+13,unsigned(current));g.Byte(p+12,unsigned(wanted));
    }
    player_.active=wanted==1&&std::int8_t(g.B(p+16))>=0;
    const auto row=std::size_t(std::clamp(g.I(p+20),0,int(selectors_.size())-1));
    player_.selector=selectors_.at(row);
    player_.parameters={4096,0,32767,0,0,0,65535,0,32767};
    for(unsigned i=0;i<g.B(p+14);++i){
        const unsigned at=p+28+i*12,type=g.B(at);
        if(type<player_.parameters.size())player_.parameters[type]=g.I(at+8);
        if(player_.active)g.W(at+4,g.U(at+8));
    }
    const auto position=(*playback_)(player_);
    g.W(p+112,unsigned(position[0]));g.W(p+116,unsigned(position[1]));
    return std::int8_t(g.B(p+16))<0?0:unsigned(wanted);
}
void NativeCollisionStitchGraph::PlayerFinished(){
    if(player_.active){core_.Byte(0x17c+16,0xff);core_.W(0x17c+112,0);core_.W(0x17c+116,0);player_.active=false;}
}
const NativeCollisionStitchGraph::Player& NativeCollisionStitchGraph::Update(std::span<const int,10> inputs,float milliseconds,const Playback& playback){
    if(!playback||!std::isfinite(milliseconds)||milliseconds<=0)throw std::runtime_error("invalid collision stitch time step");
    const auto previous=platform::NativeFpMode::Capture();platform::NativeFpMode::ApplyDeviceMode();
    try {
        if(!finished_){
            core_.elapsed_=milliseconds;playback_=&playback;
            for(unsigned i=0;i<inputs.size();++i)core_.W(0x28+i*4,unsigned(inputs[i]));
            Step();
        }
        playback_=nullptr;previous.Apply();return player_;
    }catch(...){playback_=nullptr;previous.Apply();throw;}
}
void NativeCollisionStitchGraph::Step(){
    auto& g=core_;unsigned p=0;
    const auto out=[&](unsigned value,std::initializer_list<unsigned> destinations){
        for(unsigned offset:destinations)g.W(p+offset,value);
    };
    // These are the module's actual calls/connections at bank offsets9C..298.
    // Node order and scalar publication points match the original graph.
    out(g.Take(p),{0x278});p+=20;
    out(g.U(p+0x14),{0x4c,0x134});out(g.U(p+0x18),{0x17c});out(g.U(p+0x1c),{0x198});out(g.U(p+0x20),{0x18c});
    out(g.U(p+0x24),{0x1a4});out(g.U(p+0x28),{0x3c});out(g.U(p+0x2c),{0x1d4});
    out(g.U(p+0x30),{0x1b0});out(g.U(p+0x34),{0x1bc});out(g.U(p+0x38),{0x1c8});p+=60;
    out(g.U(p)+g.U(p+4),{0x5c,0xb4});p+=8;
    out(g.Room(p),{0x20,0x38});p+=12;
    out(g.Latch(p),{0x38});p+=24;
    out(g.Latch(p),{0x1c});p+=24;
    out(g.Any(p),{0x1e8});p+=12;
    out(g.Sum(p),{0x14});p+=16;
    out(Mux(p),{0x18,0x44,0x180});p+=16;
    out(g.Sum(p),{0x14});p+=16;
    out(Mux(p),{0x54,0x188});p+=16;
    out(g.Latch(p),{0x20});p+=24;
    out(g.Tick(p),{0x1c});p+=16;
    out(g.First(p),{0x18});p+=16;
    out(g.Sum(p),{0x10});p+=16;
    out(g.U(p)+g.U(p+4),{0x0c});p+=8;
    out(Mux(p),{0x48,0xfc});p+=16;
    out(g.Room(p),{0x14});p+=12;
    out(g.Sum(p),{0x14});p+=16;
    out(Mux(p),{0x18});p+=20;
    out(g.Triple(p),{0x24});p+=12;
    PlayerStep(p);out(g.U(p+0x70),{0x80});p+=120;
    out(g.Room(p),{0x14});p+=12;
    out(g.Sum(p),{0x14});p+=16;
    out(Mux(p),{0x24,0x44});p+=20;
    out(g.Product(p),{0x28});p+=20;
    out(g.Latch(p),{0x48});p+=24;
    out(g.Triple(p),{0x20});p+=12;
    out(g.Latch(p),{0x28});p+=24;
    out(g.Any(p),{0x24});p+=24;
    if(g.U(p+12)!=0){finished_=true;player_.active=false;}
}
}
