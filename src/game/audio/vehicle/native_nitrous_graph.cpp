#include "native_nitrous_graph.h"
#include "platform/fp_environment.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>
namespace nfs::audio {
namespace {
unsigned Word(std::span<const std::uint8_t> b,unsigned p){
    if(p>b.size()||b.size()-p<4)throw std::runtime_error("truncated NOS graph word");
    return unsigned(b[p])|unsigned(b[p+1])<<8|unsigned(b[p+2])<<16|unsigned(b[p+3])<<24;
}
}
bool NativeNitrousGraph::Load(const std::filesystem::path& path,bool purge,std::string& error){
    try{
        std::ifstream input(path,std::ios::binary);std::vector<std::uint8_t> image{std::istreambuf_iterator<char>(input),{}};
        if(image.size()<0x5c||std::memcmp(image.data(),"ABKC",4))throw std::runtime_error("invalid NOS module");
        unsigned section=Word(image,0x1c);const unsigned firstSize=Word(image,section+0x30);
        variant_=firstSize==0x40c;
        if(firstSize!=0x504&&!variant_)throw std::runtime_error("unsupported FX_NITROUS template");
        if(purge)section+=0x3c+(unsigned(image.at(section+0x24))+image.at(section+0x27))*4;
        const unsigned source=Word(image,section+0x2c),bytes=Word(image,section+0x30),players=image.at(section+0x24);
        const unsigned wantedPlayers=purge?(variant_?4:1):(variant_?4:6);
        const unsigned wantedSize=purge?(variant_?0x3fc:0x200):firstSize;
        if(players!=wantedPlayers||bytes!=wantedSize||source>image.size()||bytes>image.size()-source)
            throw std::runtime_error("unsupported NOS template layout");
        core_.image_=std::move(image);core_.data_.assign(core_.image_.begin()+source+24,core_.image_.begin()+source+bytes);
        if(core_.U(0x24)!=(purge?8u:9u))throw std::runtime_error("invalid NOS input count");
        purge_=purge;initial_=core_.data_;players_.resize(players);playerNodes_.resize(players);samples_.clear();
        // Every player directory entry points to its own declarative selector.
        for(unsigned i=0;i<players;++i){
            const unsigned p=Word(core_.image_,section+0x3c+i*4)-24,table=core_.U(p+4),count=Word(core_.image_,table);
            if(!count||count>4096)throw std::runtime_error("invalid NOS selector count");
            for(unsigned n=0;n<count;++n){const unsigned row=table+4+n*12;
                if(Word(core_.image_,row)!=0xff00||Word(core_.image_,row+8))throw std::runtime_error("invalid NOS selector row");
                const unsigned sample=Word(core_.image_,row+4);
                if(std::find(samples_.begin(),samples_.end(),sample)==samples_.end())samples_.push_back(sample);
            }
        }
        Restart();error.clear();return true;
    }catch(const std::exception&e){error=e.what();return false;}
}
void NativeNitrousGraph::Restart(){core_.data_=initial_;std::fill(players_.begin(),players_.end(),Player{});finished_=false;}
unsigned NativeNitrousGraph::Mux(unsigned p){const int i=core_.I(p+4);return i<=0||i>int(core_.B(p))?0:core_.U(p+4+unsigned(i)*4);}
unsigned NativeNitrousGraph::Delay(unsigned p){
    auto&g=core_;const unsigned command=p+g.H(p),length=g.H(p+2);
    if(!length)throw std::runtime_error("empty NOS delay line");
    const auto half=[&](unsigned at,unsigned v){g.Byte(at,v);g.Byte(at+1,v>>8);};
    if(g.I(command+4)!=g.I(p+8)){
        g.W(p+8,g.U(command+4));if(g.I(command+4)<0)g.W(command+4,0);
        const int slots=int(std::nearbyint(float(g.I(command+4))/g.elapsed_));
        half(p+4,g.H(p+6)+unsigned(std::min(slots,int(length)-1)));
    }
    if(g.H(p+4)>=length)half(p+4,g.H(p+4)-length);
    if(g.H(p+6)>=length)half(p+6,0);
    g.W(p+12+g.H(p+4)*4,g.U(command));const unsigned result=g.U(p+12+g.H(p+6)*4);
    half(p+4,g.H(p+4)+1);half(p+6,g.H(p+6)+1);return result;
}
unsigned NativeNitrousGraph::PlayerStep(unsigned p,unsigned index){
    auto&g=core_;auto&out=players_.at(index);playerNodes_.at(index)=p;
    const int wanted=std::clamp(g.I(p+24),0,2),current=std::int8_t(g.B(p+12)),kind=std::int8_t(g.B(p+16));out.restart=false;
    if(wanted!=current){if(wanted==0)g.Byte(p+16,0xff);else if(wanted==1&&kind<0&&!(current==2&&g.B(p+13)==1)){out.restart=true;g.Byte(p+16,0);}g.Byte(p+13,unsigned(current));g.Byte(p+12,unsigned(wanted));}
    out.active=wanted==1&&std::int8_t(g.B(p+16))>=0;
    const unsigned table=g.U(p+4),count=Word(g.image_,table);
    out.selector=Word(g.image_,table+8+unsigned(std::clamp(g.I(p+20),0,int(count)-1))*12);
    out.parameters={4096,0,32767,0,0,0,65535,0,32767};
    for(unsigned n=0;n<g.B(p+14);++n){const unsigned field=p+28+n*12,type=g.B(field);if(type<out.parameters.size())out.parameters[type]=g.I(field+8);if(out.active)g.W(field+4,g.U(field+8));}
    // AdvancePlayback81A52C reports completion independently of wantedState.
    return std::int8_t(g.B(p+16))<0?0:unsigned(wanted);
}
void NativeNitrousGraph::PlayerFinished(unsigned i){if(i<players_.size()&&players_[i].active){core_.Byte(playerNodes_[i]+16,0xff);players_[i].active=false;}}
std::span<const NativeNitrousGraph::Player> NativeNitrousGraph::Update(std::span<const int> input,float ms,const NativeSirenGraph::Random& random){
    if(input.size()!=(purge_?8u:9u)||!std::isfinite(ms)||ms<=0||!random)throw std::runtime_error("invalid NOS graph update");
    const auto previous=platform::NativeFpMode::Capture();platform::NativeFpMode::ApplyDeviceMode();
    try{core_.elapsed_=ms;core_.random_=&random;for(unsigned i=0;i<input.size();++i)core_.W(0x28+i*4,unsigned(input[i]));if(purge_)PurgeStep();else EffectStep();previous.Apply();return players_;}catch(...){previous.Apply();throw;}
}
void NativeNitrousGraph::EffectStep(){
    auto&g=core_;unsigned p=0,player=0;
    const auto out=[&](unsigned v,std::initializer_list<unsigned>d){for(unsigned n:d)g.W(p+n,v);};
    // Fixed connections transcribed from the two FX_NITROUS resource owners.
    out(g.Take(p),{variant_?0x3dcu:0x36cu});p+=20;
    if(variant_){
        out(g.U(p+0x18),{0x50,0x1fc,0x44});out(g.U(p+0x1c),{0xd0,0x18c});out(g.U(p+0x20),{0x13c});out(g.U(p+0x24),{0x80,0x90,0x2a0});
        out(g.U(p+0x28),{0x1a4,0xe8,0x374,0x2f8});out(g.U(p+0x2c),{0xf4,0x380,0x1b0,0x304});out(g.U(p+0x30),{0x100,0x1bc,0x38c,0x310});out(g.U(p+0x34),{0xdc,0x198,0x368,0x2ec});
    }else{
        out(g.U(p+0x18),{0x50,0x208,0x44});out(g.U(p+0x20),{0x148});out(g.U(p+0x24),{0x80,0x90,0x2ac});
        out(g.U(p+0x28),{0xf4,0x1b0,0x3c0,0x304,0x4ac,0x430});out(g.U(p+0x2c),{0x100,0x1bc,0x3cc,0x310,0x4b8,0x43c});out(g.U(p+0x30),{0x10c,0x1c8,0x3d8,0x31c,0x4c4,0x448});out(g.U(p+0x34),{0xe8,0x2f8,0x1a4,0x3b4,0x4a0,0x424});
    }
    p+=56;const unsigned command=g.U(p);g.Byte(p,0);out(command,{0x28});p+=4;
    if(variant_){out(g.Triple(p),{0x88});p+=12;out(g.Triple(p),{0x138});p+=12;}
    else{out(g.Triple(p),{0x94,0x44c});p+=12;out(g.Triple(p),{0x144,0x3c4});p+=12;}
    out(g.Pick(p),{0x1c});p+=16;out(g.Curve(p),{0x18,0x28});p+=16;
    if(variant_){out(g.Sum(p),{0x44});p+=16;out(g.Sum(p),{0xf0});p+=16;}
    else{out(g.Sum(p),{0x50,0x3dc});p+=16;out(g.Sum(p),{0xfc,0x14});p+=16;out(g.Room(p),{0x36c});p+=12;}
    out(PlayerStep(p,player++),{variant_?0x30cu:0x290u});p+=112;
    out(g.Ramp(p),{0x20});p+=28;out(g.U(p)+g.U(p+4),{0x17c});p+=8;
    out(g.Latch(p),{0x24});p+=24;
    if(variant_)out(g.First(p),{0x88,0x28});else out(g.First(p),{0x88,0x28,0x2a8});p+=16;
    out(PlayerStep(p,player++),{variant_?0x24cu:0x1d0u});p+=112;
    out(g.Room(p),{0x10});p+=12;out(Mux(p),{0x24});p+=12;
    out(g.Ramp(p),{0x20});p+=28;out(g.Triple(p),{0xa0,0x18});p+=12;
    out(g.Curve(p),{0x84,0xbc});p+=16;
    out(Delay(p),{variant_?0x128u:0x168u});p+=124;
    if(variant_)out(g.Triple(p),{0xc4,0x48});else out(g.Triple(p),{0x104,0x48});p+=12;
    if(variant_)out(g.Triple(p),{0x80,0x30});else out(g.Triple(p),{0xc0,0x30});p+=12;
    out(PlayerStep(p,player++),{variant_?0xf4u:0x78u});p+=112;
    if(!variant_){out(g.Sum(p),{0x18});p+=20;out(g.U(p)+g.U(p+4),{0x1c});p+=8;out(g.Latch(p),{0x20});p+=24;out(g.Any(p),{0x180});p+=12;out(g.Room(p),{0x30});p+=12;PlayerStep(p,player++);p+=112;PlayerStep(p,player++);p+=112;}
    else{out(g.Room(p),{0x30});p+=12;PlayerStep(p,player++);p+=112;}
    if(!variant_){out(g.Room(p),{0x30});p+=12;PlayerStep(p,player++);p+=112;}
    else{out(g.Sum(p),{0x18});p+=20;out(g.U(p)+g.U(p+4),{0x1c});p+=8;out(g.Latch(p),{0x20});p+=24;out(g.Any(p),{0x18});p+=12;}
    finished_=g.U(p+12)!=0;p+=16;
    if(p!=g.data_.size()||player!=players_.size())throw std::runtime_error("NOS effect node extent mismatch");
}
void NativeNitrousGraph::PurgeStep(){
    auto&g=core_;unsigned p=0,player=0;
    const auto out=[&](unsigned v,std::initializer_list<unsigned>d){for(unsigned n:d)g.W(p+n,v);};
    out(g.Take(p),{variant_?0x3ccu:0x1d0u});p+=20;
    if(variant_){
        out(g.U(p+0x18),{0x1bc,0x34c});out(g.U(p+0x1c),{0x2fc,0x40});out(g.U(p+0x20),{0x17c});
        out(g.U(p+0x24),{0x1d4,0x24c,0x364,0x2cc});out(g.U(p+0x28),{0x1e0,0x258,0x370,0x2d8});out(g.U(p+0x2c),{0x1ec,0x264,0x37c,0x2e4});out(g.U(p+0x30),{0x1c8,0x240,0x358,0x2c0});
        // Input callback publishes its first input as the return value too.
        out(g.U(p+0x14),{0x1b0,0x340,0x138});
    }else{
        out(g.U(p+0x14),{0x80});out(g.U(p+0x18),{0x150});out(g.U(p+0x20),{0xb4});out(g.U(p+0x24),{0x168});out(g.U(p+0x28),{0x174});out(g.U(p+0x2c),{0x180});out(g.U(p+0x30),{0x15c});
    }
    p+=52;const unsigned command=g.U(p);g.Byte(p,0);out(command,{variant_?0x128u:0x60u});p+=4;
    if(variant_){out(g.Sum(p),{0x14});p+=16;out(Mux(p),{0x74,0xe0});p+=20;out(g.Envelope(p),{0xd8});p+=100;out(g.Envelope(p),{0x130});p+=108;out(g.Product(p),{0xfc,0x17c,0x20});p+=20;out(g.Curve(p),{0xd0,0x150});p+=16;}
    else{out(g.Envelope(p),{0x44});p+=60;out(g.Product(p),{0x50,0xd0});p+=20;}
    out(g.Pick(p),{0x1c});p+=16;out(g.Curve(p),{0x18});p+=16;
    if(variant_){out(g.Sum(p),{0x84,0x34,0x1c4});p+=16;out(PlayerStep(p,player++),{0x210});p+=112;out(g.U(p)+g.U(p+4),{0x80,0x2c});p+=8;out(PlayerStep(p,player++),{0x190});p+=112;out(g.Sum(p),{0x34});p+=16;PlayerStep(p,player++);p+=112;out(g.Latch(p),{0x24});p+=24;out(g.First(p),{0x28});p+=16;out(PlayerStep(p,player++),{0x7c});p+=112;}
    else{out(g.Sum(p),{0x68});p+=16;g.Curve(p);p+=16;out(g.Envelope(p),{0x44});p+=68;out(g.U(p)+g.U(p+4),{0x2c});p+=8;out(PlayerStep(p,player++),{0x80});p+=112;}
    out(g.Sum(p),{0x18});p+=20;out(g.U(p)+g.U(p+4),{0x1c});p+=8;out(g.Latch(p),{0x20});p+=24;out(g.Any(p),{0x18});p+=12;
    finished_=g.U(p+12)!=0;p+=16;
    if(p!=g.data_.size()||player!=players_.size())throw std::runtime_error("NOS purge node extent mismatch");
}
}
