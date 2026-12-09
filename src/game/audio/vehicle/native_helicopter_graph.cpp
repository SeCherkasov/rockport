#include "game/audio/vehicle/native_helicopter_graph.h"
#include "game/math/calculation.h"
#include "platform/fp_environment.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>
namespace nfs::audio {
namespace {
unsigned Word(std::span<const unsigned char> bytes,unsigned at){
    if(at>bytes.size()||bytes.size()-at<4)throw std::runtime_error("truncated helicopter graph word");
    return unsigned(bytes[at])|unsigned(bytes[at+1])<<8|unsigned(bytes[at+2])<<16|unsigned(bytes[at+3])<<24;
}
}
bool NativeHelicopterGraph::Load(const std::filesystem::path& path,std::string& error){
    std::ifstream input(path,std::ios::binary);std::vector<unsigned char> image{std::istreambuf_iterator<char>(input),{}};
    try{
        if(image.size()<0x5c||std::memcmp(image.data(),"ABKC",4))throw std::runtime_error("invalid helicopter module");
        const unsigned section=Word(image,0x1c),source=Word(image,section+0x2c),bytes=Word(image,section+0x30);
        if(source>image.size()||bytes>image.size()-source||bytes!=0xac8||image.at(section+0x24)!=13)
            throw std::runtime_error("unsupported FX_Helicopter template layout");
        core_.image_=std::move(image);core_.data_.assign(core_.image_.begin()+source+24,core_.image_.begin()+source+bytes);
        if(core_.U(20+16)!=12)throw std::runtime_error("unsupported helicopter input count");
        // Selector rows are declarative BNKl references. Several players may
        // share a table; retain their real sample ordinals, including nil0.
        const auto reloc=Word(core_.image_,0x34),count=Word(core_.image_,reloc);
        samples_.clear();
        for(unsigned i=0;i<count;++i){const auto fix=Word(core_.image_,reloc+4+i*4),table=Word(core_.image_,fix);
            if(table>core_.image_.size()||core_.image_.size()-table<4)continue;
            const unsigned rows=Word(core_.image_,table);if(!rows||rows>4096||rows>(core_.image_.size()-table-4)/12)continue;
            bool valid=true;for(unsigned n=0;n<rows;++n)valid=valid&&Word(core_.image_,table+4+n*12)==0xff00&&Word(core_.image_,table+12+n*12)==0;
            if(valid)for(unsigned n=0;n<rows;++n){const auto sample=Word(core_.image_,table+8+n*12);if(std::find(samples_.begin(),samples_.end(),sample)==samples_.end())samples_.push_back(sample);}
        }
        if(samples_.empty())throw std::runtime_error("missing helicopter sample selectors");
        players_={};playerNodes_={};error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
unsigned NativeHelicopterGraph::StepRange(unsigned p){auto&g=core_;const int value=g.I(p+20),low=g.I(p),high=g.I(p+4);
    if(value>=low&&value<=high)return unsigned(value);
    if(g.I(p+16)>0){int next=std::bit_cast<int>(g.U(p+8)+unsigned(std::int8_t(g.B(p+12))));if(next>high)next=low;else if(next<low)next=high;g.W(p+8,unsigned(next));}return g.U(p+8);
}
unsigned NativeHelicopterGraph::Shuffle(unsigned p){auto&g=core_;if(!g.U(p+g.H(p)))return g.U(p+12);
    const unsigned position=g.H(p+8),count=g.H(p+10),span=count-unsigned(std::int8_t(g.B(p+3)))-position;
    if(!span)throw std::runtime_error("zero helicopter shuffle span");const unsigned pick=position+(*g.random_)()%span;
    const unsigned width=g.B(p+2)==1?1:2,draw=width==1?g.B(p+16+pick):g.H(p+16+pick*2),replacement=width==1?g.B(p+16+position):g.H(p+16+position*2);
    g.W(p+12,draw);g.Byte(p+16+pick*width,replacement);if(width==2)g.Byte(p+17+pick*2,replacement>>8);
    g.Byte(p+16+position*width,draw);if(width==2)g.Byte(p+17+position*2,draw>>8);g.W(p+12,g.U(p+12)+g.U(p+4));
    const unsigned next=position+1;g.Byte(p+8,next>=count?0:next);g.Byte(p+9,next>=count?0:next>>8);g.Byte(p+3,next>=count?1:0);return g.U(p+12);
}
unsigned NativeHelicopterGraph::Oscillator(unsigned p){auto&g=core_;return math::WithPrecision([&]<class Real>()->unsigned{
    const int period=g.I(p+8);if(period<=0)return 0;const float step=float(Real(g.elapsed_)/period);Real phase=g.F(p+4);
    while(phase>=1)phase-=1;g.V(p+4,float(phase));const int swing=g.I(p+12);float value;
    switch(g.B(p)){case 1:value=phase>=Real(.5f)?float(swing):0;break;case 2:value=float(Real(swing)*phase);break;
    default:throw std::runtime_error("unsupported helicopter oscillator shape");}
    g.V(p+4,float(Real(step)+g.F(p+4)));return unsigned(int(std::nearbyint(value)));
});}
unsigned NativeHelicopterGraph::Mux(unsigned p){const int index=core_.I(p+4);return index<=0||index>int(core_.B(p))?0:core_.U(p+4+unsigned(index)*4);}
unsigned NativeHelicopterGraph::PlayerStep(unsigned p,unsigned index){auto&g=core_;auto&out=players_[index];playerNodes_[index]=p;
    const int wanted=std::clamp(g.I(p+24),0,2),current=std::int8_t(g.B(p+12)),kind=std::int8_t(g.B(p+16));out.restart=false;
    if(wanted!=current){if(wanted==0)g.Byte(p+16,0xff);else if(wanted==1&&kind<0&&!(current==2&&g.B(p+13)==1)){out.restart=true;g.Byte(p+16,0);}g.Byte(p+13,unsigned(current));g.Byte(p+12,unsigned(wanted));}
    out.active=wanted==1&&std::int8_t(g.B(p+16))>=0;const auto table=g.U(p+4),count=Word(g.image_,table);if(!count)throw std::runtime_error("empty helicopter selector");
    const unsigned selected=unsigned(std::clamp(g.I(p+20),0,int(count)-1));out.selector=Word(g.image_,table+8+selected*12);
    out.parameters={};out.parameters[0]=4096;out.parameters[2]=32767;out.parameters[6]=65535;out.parameters[8]=32767;
    for(unsigned n=0;n<g.B(p+14);++n){const unsigned field=p+28+n*12,type=g.B(field);if(type<out.parameters.size())out.parameters[type]=g.I(field+8);if(out.active)g.W(field+4,g.U(field+8));}
    return out.active?1:unsigned(wanted);
}
void NativeHelicopterGraph::PlayerFinished(unsigned index){if(index<players_.size()&&players_[index].active){core_.Byte(playerNodes_[index]+16,0xff);players_[index].active=false;}}
std::span<const NativeHelicopterGraph::Player> NativeHelicopterGraph::Update(std::span<const int,12> input,float ms,const NativeSirenGraph::Random& random){
    if(core_.data_.empty()||!std::isfinite(ms)||ms<=0||!random)throw std::runtime_error("invalid helicopter graph step");
    const auto previous=platform::NativeFpMode::Capture();platform::NativeFpMode::ApplyDeviceMode();
    try{core_.elapsed_=ms;core_.random_=&random;for(unsigned i=0;i<12;++i)core_.W(0x28+i*4,unsigned(input[i]));Step();previous.Apply();return players_;}catch(...){previous.Apply();throw;}
}
void NativeHelicopterGraph::Step(){
    auto&g=core_;unsigned p=0,player=0;
    const auto out=[&](unsigned value,std::initializer_list<int> destinations){for(int offset:destinations)g.W(unsigned(int(p)+offset),value);};
    // Fixed FX_Helicopter signal connections: rotor grains, envelopes and
    // their real player-completion feedback. All tuning stays in the template.
    out(g.Take(p),{0xaac});p+=20;
    out(g.U(p+0x18),{0x30c,0x410,0x828,0x694});
    out(g.U(p+0x20),{0x284,0x29c,0x2ac,0x2d0});
    out(g.U(p+0x24),{0x324,0x468,0x4cc,0x560,0x3c8,0x9f8,0x994,0x930,0x8b4,0x624,0x6ec,0x7cc,0x750});
    out(g.U(p+0x28),{0x68});out(g.U(p+0x2c),{0x1c0,0x1d0,0x250});
    out(g.U(p+0x30),{0x33c,0x4e4,0x480,0x578,0x3e0,0x9ac,0xa10,0x948,0x8cc,0x704,0x63c,0x7e4,0x768});
    out(g.U(p+0x34),{0x348});
    out(g.U(p+0x38),{0x354,0x48c,0x4f0,0x584,0x3ec,0xa1c,0x9b8,0x954,0x8d8,0x648,0x710,0x7f0,0x774});
    out(g.U(p+0x3c),{0x330,0x474,0x4d8,0x56c,0x3d4,0xa04,0x9a0,0x93c,0x8c0,0x630,0x6f8,0x7d8,0x75c});
    out(g.U(p+0x40),{0x5c});p+=68;
    out(g.Ramp(p),{0x214});p+=28;
    out(g.Room(p),{0x40,0x10});p+=12;
    out(g.Triple(p),{0x10});p+=12;
    out(g.Room(p),{0x14});p+=12;
    out(Oscillator(p),{0x34});p+=16;
    out(g.Curve(p),{0x380,0x798,0x604});p+=16;
    out(g.Latch(p),{0x28});p+=24;
    out(StepRange(p),{0x78,0x5c,0x40,0x24,0xe8,0xcc,0xb0,0x94,0x178,0x15c,0x140,0x124});p+=24;
    out(g.Curve(p),{0x14});p+=16;out(g.Triple(p),{0x2c0});p+=12;
    out(g.Curve(p),{0x18});p+=16;out(g.Triple(p),{0x43c});p+=12;
    out(g.Curve(p),{0x18});p+=16;out(g.Triple(p),{0x328});p+=12;
    out(g.Curve(p),{0x18});p+=16;out(g.Triple(p),{0x370});p+=12;
    out(g.Curve(p),{0x14});p+=16;out(g.Triple(p),{0x73c});p+=12;
    out(g.Curve(p),{0x18});p+=16;out(g.Triple(p),{0x79c});p+=12;
    out(g.Curve(p),{0x18});p+=16;out(g.Triple(p),{0x848});p+=12;
    out(g.Curve(p),{0x18});p+=16;out(g.Triple(p),{0x7c8});p+=12;
    out(g.Curve(p),{0xd4});p+=16;out(g.Curve(p),{0xd4,0xf8});p+=16;
    out(g.Curve(p),{0x14});p+=16;out(g.Triple(p),{0x548});p+=12;
    out(g.Curve(p),{0x18});p+=16;out(g.Triple(p),{0x5a8});p+=12;
    out(g.Curve(p),{0x18});p+=16;out(g.Triple(p),{0x3e4});p+=12;
    out(g.Curve(p),{0x18});p+=16;out(g.Triple(p),{0x490});p+=12;
    out(g.Curve(p),{0x6c});p+=16;out(g.Triple(p),{0x14});p+=12;
    out(g.Sum(p),{0x18,0x6c});p+=16;
    out(g.Room(p),{0x30,0x1c,0x44});p+=12;
    out(g.Product(p),{0x770,0x70c,0x6a8,0x62c});p+=20;
    out(g.Product(p),{0x1cc,0x230,0x2c4,0x12c});p+=20;
    out(g.Product(p),{0x374,0x43c,0x51c,0x4a0});p+=20;
    out(g.Triple(p),{0x1c});p+=12;
    out(g.Product(p),{0x54,0x20});p+=20;
    out(g.Curve(p),{0x28});p+=16;
    PlayerStep(p,player++);p+=112;
    out(Shuffle(p),{0x24});p+=32;
    out(g.Triple(p),{0xc});p+=12;
    out(g.U(p)+g.U(p+4),{0x1c,0x1b4,0x120,0xbc});p+=8;
    out(PlayerStep(p,player++),{0x78});p+=100;
    out(g.Latch(p),{0x1c0});p+=24;
    out(g.Sum(p),{0x1c});p+=24;
    out(g.Room(p),{0x94,0x30,0x128,-0x70});p+=12;
    out(PlayerStep(p,player++),{0xf4});p+=100;
    out(PlayerStep(p,player++),{0x78});p+=100;
    out(g.Latch(p),{0xb4});p+=24;
    out(g.Latch(p),{0xa0});p+=24;
    out(PlayerStep(p,player++),{0x78});p+=100;
    out(g.Latch(p),{0x1c});p+=24;
    out(g.Any(p),{-0x22c,0x4e0});p+=20;
    out(Shuffle(p),{0x24});p+=32;
    out(g.Triple(p),{0xc});p+=12;
    out(g.U(p)+g.U(p+4),{0x148,0x1c4,0xe4,0x1c});p+=8;
    out(PlayerStep(p,player++),{0x78});p+=100;
    out(g.Latch(p),{0x1cc});p+=24;
    out(g.Latch(p),{0x1b0});p+=24;
    out(g.Pick(p),{-0x260,0x1b8,0x24});p+=16;
    out(g.Sum(p),{0x1c});p+=24;
    out(g.Room(p),{0x30,-0x98,0x110,0x94});p+=12;
    out(PlayerStep(p,player++),{-0x38});p+=100;
    out(PlayerStep(p,player++),{0x78});p+=100;
    out(g.Latch(p),{0xa4});p+=24;
    out(PlayerStep(p,player++),{0x78});p+=100;
    out(g.Latch(p),{0x1c});p+=24;
    out(g.Any(p),{-0x23c,0x27c});p+=20;
    out(g.Sum(p),{0x1c});p+=24;
    out(g.Room(p),{0x144,0x1a8,0xe0,0x64});p+=12;
    out(Shuffle(p),{0x24});p+=32;
    out(g.Triple(p),{0xc});p+=12;
    out(g.U(p)+g.U(p+4),{0x1c,0x98,0xfc,0x160});p+=8;
    out(PlayerStep(p,player++),{0x78});p+=100;
    out(g.Latch(p),{0x19c});p+=24;
    out(PlayerStep(p,player++),{0x170});p+=100;
    out(PlayerStep(p,player++),{0xf4});p+=100;
    out(PlayerStep(p,player++),{0x78});p+=100;
    out(g.Latch(p),{0x54});p+=24;
    out(g.Latch(p),{0x38});p+=24;
    out(g.Latch(p),{0x1c});p+=24;
    out(g.Any(p),{-0x208,0x1c});p+=20;
    out(g.Any(p),{-0x3f4});p+=16;
    // The final CompiledEventRecord is the graph's destruction request.
    // Its allocation credit belongs to the native presentation owner.
    p+=16;
    if(p!=g.data_.size()||player!=players_.size())throw std::runtime_error("helicopter graph node extent mismatch");
}
}
