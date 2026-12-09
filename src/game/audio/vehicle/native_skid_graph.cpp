#include "game/audio/vehicle/native_skid_graph.h"
#include "game/audio/vehicle/native_aems_graph_player.h"
#include "platform/fp_environment.h"
#include "game/math/calculation.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>
namespace nfs::audio {
namespace {
unsigned Word(std::span<const std::uint8_t> data,std::size_t at){
    if(at>data.size()||data.size()-at<4)throw std::runtime_error("truncated SKID module");
    return unsigned(data[at])|unsigned(data[at+1])<<8|unsigned(data[at+2])<<16|unsigned(data[at+3])<<24;
}
int WaveAt(int angle){
    static constexpr unsigned short quarter[]{
#include "game/audio/voices/audio_quarter_wave.inc"
    };
    const unsigned quadrant=(unsigned(angle)>>8)&3,step=unsigned(angle)&255;
    const int value=quarter[(quadrant&1)?256-step:step];
    return quadrant>=2?-value:value;
}
}
bool NativeSkidGraph::Load(const std::filesystem::path& path,std::string& error){
    try{
        std::ifstream in(path,std::ios::binary);
        std::vector<std::uint8_t> image{std::istreambuf_iterator<char>(in),{}};
        if(image.size()<0x5c||std::memcmp(image.data(),"ABKC",4))throw std::runtime_error("invalid SKID module");
        const auto section=std::size_t(Word(image,0x1c));
        if(section>image.size()||image.size()-section<0x3c+7*4)throw std::runtime_error("truncated SKID section");
        const auto source=std::size_t(Word(image,section+0x2c)),bytes=std::size_t(Word(image,section+0x30));
        if(image[section+0x24]!=7||bytes!=0xea0||source>image.size()||bytes>image.size()-source)
            throw std::runtime_error("unsupported FX_SKID template");
        core_.image_=std::move(image);
        core_.data_.assign(core_.image_.begin()+source+24,core_.image_.begin()+source+bytes);
        if(core_.U(0x24)!=22)throw std::runtime_error("invalid SKID parameter count");
        samples_.clear();
        for(unsigned i=0;i<players_.size();++i){
            const unsigned relative=Word(core_.image_,section+0x3c+i*4);
            if(relative<24)throw std::runtime_error("invalid SKID player address");
            const auto p=relative-24;playerNodes_[i]=p;
            const auto table=std::size_t(core_.U(p+4));
            const unsigned count=NativeAemsGraphPlayer::Validate(core_,p);
            for(unsigned n=0;n<count;++n){
                const auto row=table+4+std::size_t(n)*12;
                const unsigned sample=Word(core_.image_,row+4);
                if(std::find(samples_.begin(),samples_.end(),sample)==samples_.end())samples_.push_back(sample);
            }
        }
        initial_=core_.data_;Restart();error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
void NativeSkidGraph::Restart(){core_.data_=initial_;players_={};finished_=false;}
unsigned NativeSkidGraph::Mux(unsigned p){
    const int index=core_.I(p+4);
    return index<=0||index>int(core_.B(p))?0:core_.U(p+4+unsigned(index)*4);
}
unsigned NativeSkidGraph::Maximum(unsigned p){
    int answer=core_.I(p+4);
    for(unsigned i=1;i<core_.B(p);++i)answer=std::max(answer,core_.I(p+4+i*4));
    return std::bit_cast<unsigned>(answer);
}
unsigned NativeSkidGraph::AddCounted(unsigned p){
    unsigned answer=core_.U(p+4);
    for(unsigned i=1;i<core_.B(p);++i)answer+=core_.U(p+4+i*4);
    return answer;
}
unsigned NativeSkidGraph::Divide(unsigned p){
    const int divisor=core_.I(p+4);
    return divisor?std::bit_cast<unsigned>(core_.I(p)/divisor):0;
}
unsigned NativeSkidGraph::Shuffle(unsigned p){
    auto& g=core_;
    if(!g.U(p+g.H(p)))return g.U(p+12);
    const unsigned position=g.H(p+8),count=g.H(p+10);
    const unsigned range=count-unsigned(std::int8_t(g.B(p+3)))-position;
    if(!range)throw std::runtime_error("zero SKID shuffle range");
    const unsigned selected=position+(*g.random_)()%range;
    const auto get=[&](unsigned i){return g.B(p+2)==1?g.B(p+16+i):g.H(p+16+i*2);};
    const auto put=[&](unsigned i,unsigned value){
        const unsigned at=p+16+i*(g.B(p+2)==1?1u:2u);
        g.Byte(at,value);if(g.B(p+2)!=1)g.Byte(at+1,value>>8);
    };
    g.W(p+12,get(selected));put(selected,get(position));put(g.H(p+8),g.U(p+12));
    g.W(p+12,g.U(p+12)+g.U(p+4));
    const unsigned next=(g.H(p+8)+1)&65535u;
    g.Byte(p+8,next);g.Byte(p+9,next>>8);
    if(next>=g.H(p+10)){
        g.Byte(p+8,0);g.Byte(p+9,0);g.Byte(p+3,1);
    }else{
        g.Byte(p+3,0);
    }
    return g.U(p+12);
}
unsigned NativeSkidGraph::Delay(unsigned p){
    auto& g=core_;const unsigned command=p+g.H(p),length=g.H(p+2);
    if(!length)throw std::runtime_error("empty SKID delay");
    const auto half=[&](unsigned at,unsigned value){g.Byte(at,value);g.Byte(at+1,value>>8);};
    if(g.I(command+4)!=g.I(p+8)){
        g.W(p+8,g.U(command+4));if(g.I(command+4)<0)g.W(command+4,0);
        const int slots=int(std::nearbyint(float(g.I(command+4))/g.elapsed_));
        half(p+4,g.H(p+6)+unsigned(std::min(slots,int(length)-1)));
    }
    if(g.H(p+4)>=length)half(p+4,g.H(p+4)-length);
    if(g.H(p+6)>=length)half(p+6,0);
    g.W(p+12+g.H(p+4)*4,g.U(command));
    const unsigned answer=g.U(p+12+g.H(p+6)*4);
    half(p+4,g.H(p+4)+1);half(p+6,g.H(p+6)+1);return answer;
}
unsigned NativeSkidGraph::Oscillator(unsigned p){
    return math::WithPrecision([&]<class Real>() -> unsigned {
        auto& g=core_;const int period=g.I(p+8);if(period<=0)return 0;
        const float step=float(Real(g.elapsed_)/period);const int swing=g.I(p+12);
        if(g.F(p+4)>=1){Real phase=g.F(p+4);do{phase-=1;}while(phase>=1);g.V(p+4,float(phase));}
        const Real phase=g.F(p+4);float shaped=0;
        switch(g.B(p)){
        case 0:shaped=float(Real(WaveAt(int(std::nearbyint(float(phase*1024)))))*float(swing)*Real(1.f/65536));break;
        case 1:shaped=phase>=Real(.5f)?float(swing):0;break;
        case 2:shaped=float(Real(swing)*phase);break;
        default:shaped=float(phase<Real(.5f)?Real(swing)*phase*2:(Real(1)-phase)*swing*2);break;
        }
        g.V(p+4,float(Real(step)+g.F(p+4)));return std::bit_cast<unsigned>(int(std::nearbyint(shaped)));
    });
}
unsigned NativeSkidGraph::PlayerStep(unsigned node,unsigned index) {
    if(node!=playerNodes_.at(index))throw std::runtime_error("SKID player placement mismatch");
    return NativeAemsGraphPlayer::Step(core_,node,players_.at(index));
}
void NativeSkidGraph::PlayerFinished(unsigned index){
    if(index>=players_.size()||!players_[index].active)return;
    core_.Byte(playerNodes_[index]+16,0xff);players_[index].active=false;
}
unsigned NativeSkidGraph::Destroy(unsigned p){if(core_.U(p+12)){finished_=true;for(auto& player:players_)player.active=false;}return 0;}
std::span<const NativeSkidGraph::Player> NativeSkidGraph::Update(std::span<const int,22> inputs,float milliseconds,const NativeSirenGraph::Random& random){
    if(initial_.empty()||!std::isfinite(milliseconds)||milliseconds<=0||!random)throw std::runtime_error("invalid SKID update");
    const auto previous=platform::NativeFpMode::Capture();platform::NativeFpMode::ApplyDeviceMode();
    try{
        if(!finished_){
            core_.elapsed_=milliseconds;core_.random_=&random;
            for(unsigned i=0;i<inputs.size();++i)core_.W(0x28+i*4,std::bit_cast<unsigned>(inputs[i]));
            Step();
        }
        core_.random_=nullptr;previous.Apply();return players_;
    }catch(...){core_.random_=nullptr;previous.Apply();throw;}
}
void NativeSkidGraph::Step(){
    auto& g=core_;unsigned p=0,player=0;
    const auto out=[&](unsigned value,std::initializer_list<unsigned> destinations){
        for(unsigned offset:destinations)g.W(p+offset,value);
    };
    out(g.Take(p),{0x244});
    p+=0x14;
    out(g.U(p+0x14),{0x3e8});
    out(g.U(p+0x18),{0xa40,0x2e8});
    out(g.U(p+0x1c),{0x2f8});
    out(g.U(p+0x20),{0x53c,0xd94,0xe30,0xc38,0xb68,0xcd0,0x490,0x624,0x110});
    out(g.U(p+0x24),{0x1e8});
    out(g.U(p+0x28),{0x760,0x974,0x2b4,0xc8c});
    out(g.U(p+0x30),{0x17c,0x120,0x78});
    out(g.U(p+0x34),{0x734});
    out(g.U(p+0x40),{0x45c});
    out(g.U(p+0x44),{0x8c,0x7c});
    out(g.U(p+0x50),{0xbc,0xac});
    out(g.U(p+0x54),{0x698,0x688});
    out(g.U(p+0x5c),{0xb80,0xe48,0xc50,0x63c,0x554,0xce8,0xdac});
    out(g.U(p+0x60),{0xb8c,0xc5c,0xe54,0x648,0x560,0xcf4,0xdb8});
    out(g.U(p+0x64),{0xc68,0xe60,0x654,0x56c,0xd00,0xdc4,0xb98});
    out(g.U(p+0x68),{0xb74,0xc44,0xe3c,0x630,0x548,0xcdc,0xda0});
    p+=0x6c;
    p+=0x0;
    out(g.Curve(p),{0xcdc});
    p+=0x10;
    out(unsigned(std::min(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x8});
    p+=0x8;
    out((g.U(p+0)*g.U(p+0x4)),{0x70});
    p+=0x8;
    out(unsigned(std::max(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x54});
    p+=0x8;
    out(unsigned(std::min(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x8});
    p+=0x8;
    out((g.U(p+0)*g.U(p+0x4)),{0x5c});
    p+=0x8;
    out(unsigned(std::max(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x40});
    p+=0x8;
    out(unsigned(std::min(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x8});
    p+=0x8;
    out((g.U(p+0)*g.U(p+0x4)),{0x48});
    p+=0x8;
    out(unsigned(std::max(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x2c});
    p+=0x8;
    out(unsigned(std::min(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x8});
    p+=0x8;
    out((g.U(p+0)*g.U(p+0x4)),{0x34});
    p+=0x8;
    out(unsigned(std::max(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x18});
    p+=0x8;
    out(Maximum(p),{0x338,0x364,0x90,0xc28});
    p+=0x14;
    out(Maximum(p),{0x3c});
    p+=0x14;
    out(g.Curve(p),{0x2e0,0x784});
    p+=0x10;
    out(g.Curve(p),{0x14});
    p+=0x10;
    out(g.Triple(p),{0x24});
    p+=0xc;
    out(g.Ramp(p),{0x28,0x38});
    p+=0x1c;
    out(g.Curve(p),{0x160});
    p+=0x10;
    out(g.Curve(p),{0x1a8});
    p+=0x10;
    out(Divide(p),{0x14});
    p+=0x8;
    out(g.Sum(p),{0x1c});
    p+=0x10;
    out(g.Curve(p),{0x8c0,0x81c});
    p+=0x10;
    out(Oscillator(p),{0xc4c});
    p+=0x10;
    out(Oscillator(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x24});
    p+=0x1c;
    out(g.Sum(p),{0xb74});
    p+=0x10;
    out(g.Room(p),{0x20,0x38});
    p+=0xc;
    out(g.Latch(p),{0x38});
    p+=0x18;
    out(g.Latch(p),{0x1c});
    p+=0x18;
    out(g.Any(p),{0x10});
    p+=0xc;
    out(g.Any(p),{0xc48});
    p+=0xc;
    out(Oscillator(p),{0x24});
    p+=0x10;
    out(g.Latch(p),{0x30});
    p+=0x18;
    out(Shuffle(p),{0x28,0x68});
    p+=0x1c;
    out(g.Curve(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x20,0x9e4});
    p+=0x1c;
    out(g.Triple(p),{0xc});
    p+=0xc;
    out((g.U(p+0)+g.U(p+0x4)),{0x274,0x35c});
    p+=0x8;
    out(g.Curve(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x124,0x1c,0x34});
    p+=0x1c;
    out((g.U(p+0)+g.U(p+0x4)),{0xc});
    p+=0x8;
    out(g.Room(p),{0x6b0});
    p+=0xc;
    out((g.U(p+0)+g.U(p+0x4)),{0x10});
    p+=0x8;
    out(g.Triple(p),{0x18,0x64});
    p+=0xc;
    out(g.Curve(p),{0x10});
    p+=0x10;
    out((g.U(p+0)+g.U(p+0x4)),{0xc});
    p+=0x8;
    out(Mux(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x28,0x34});
    p+=0x1c;
    out(g.Curve(p),{0x90});
    p+=0x10;
    out(g.Triple(p),{0x188,0x264});
    p+=0xc;
    out(Delay(p),{0x130,0x20c});
    p+=0x7c;
    out((g.U(p+0)+g.U(p+0x4)),{0xc});
    p+=0x8;
    out(g.Room(p),{0x3b8});
    p+=0xc;
    out(g.Ramp(p),{0x28});
    p+=0x1c;
    out(g.Curve(p),{0x864});
    p+=0x10;
    out(g.Ramp(p),{0x28});
    p+=0x1c;
    out(g.Curve(p),{0x360});
    p+=0x10;
    out(g.Sum(p),{0x14,0x24});
    p+=0x10;
    out(Mux(p),{0x648,0x498,0x34});
    p+=0x10;
    out(Mux(p),{0x644,0x41c,0x100});
    p+=0x10;
    out(g.Curve(p),{0x804});
    p+=0x10;
    out(g.Triple(p),{0x14});
    p+=0xc;
    out(g.Sum(p),{0x14});
    p+=0x10;
    out(Mux(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x24});
    p+=0x1c;
    out(g.Product(p),{0x20,0x54});
    p+=0x14;
    out(g.Curve(p),{0x28});
    p+=0x10;
    PlayerStep(p,player++);
    p+=0x70;
    out(g.Triple(p),{0x14});
    p+=0xc;
    out(g.Sum(p),{0x14});
    p+=0x10;
    out(Mux(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x24});
    p+=0x1c;
    out(g.Product(p),{0x20,0x28});
    p+=0x14;
    out(g.Curve(p),{0x34});
    p+=0x10;
    out(g.Triple(p),{0x3c});
    p+=0xc;
    PlayerStep(p,player++);
    p+=0x70;
    out(unsigned(std::min(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x8});
    p+=0x8;
    out((g.U(p+0)*g.U(p+0x4)),{0x70});
    p+=0x8;
    out(unsigned(std::max(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x54});
    p+=0x8;
    out(unsigned(std::min(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x8});
    p+=0x8;
    out((g.U(p+0)*g.U(p+0x4)),{0x5c});
    p+=0x8;
    out(unsigned(std::max(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x40});
    p+=0x8;
    out(unsigned(std::min(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x8});
    p+=0x8;
    out((g.U(p+0)*g.U(p+0x4)),{0x48});
    p+=0x8;
    out(unsigned(std::max(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x2c});
    p+=0x8;
    out(unsigned(std::min(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x8});
    p+=0x8;
    out((g.U(p+0)*g.U(p+0x4)),{0x34});
    p+=0x8;
    out(unsigned(std::max(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x18});
    p+=0x8;
    out(Maximum(p),{0x28});
    p+=0x14;
    out(Maximum(p),{0x18});
    p+=0x14;
    out(unsigned(std::max(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x20});
    p+=0x8;
    out(g.Ramp(p),{0x28,0x70,0x38,0x48,0x94,0x50});
    p+=0x1c;
    out(g.Curve(p),{0x294});
    p+=0x10;
    out(g.Curve(p),{0x78});
    p+=0x10;
    out(g.Curve(p),{0x318});
    p+=0x10;
    out(unsigned(std::max(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x14});
    p+=0x8;
    out(g.Curve(p),{0x70});
    p+=0x10;
    out(g.Curve(p),{0x10});
    p+=0x10;
    out((g.U(p+0)+g.U(p+0x4)),{0xc});
    p+=0x8;
    out(g.Room(p),{0x678});
    p+=0xc;
    out(g.Curve(p),{0x1fc});
    p+=0x10;
    out(g.Curve(p),{0x22c,0x18});
    p+=0x10;
    out(g.Room(p),{0x2c0});
    p+=0xc;
    out(g.Product(p),{0x20,0x5c});
    p+=0x14;
    out(g.Curve(p),{0x10});
    p+=0x10;
    out((g.U(p+0)+g.U(p+0x4)),{0xc});
    p+=0x8;
    out(Mux(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x34,0x24});
    p+=0x1c;
    out(g.Triple(p),{0xec,0x158});
    p+=0xc;
    out(g.Curve(p),{0x84});
    p+=0x10;
    out(Delay(p),{0x84,0xf0});
    p+=0x7c;
    out(g.Triple(p),{0x14});
    p+=0xc;
    out(g.Sum(p),{0x14});
    p+=0x10;
    out(Mux(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x24});
    p+=0x1c;
    out(g.Product(p),{0x20,0x3f0});
    p+=0x14;
    out(g.Curve(p),{0x3c4});
    p+=0x10;
    out(g.Triple(p),{0x14});
    p+=0xc;
    out(g.Sum(p),{0x14});
    p+=0x10;
    out(Mux(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x24});
    p+=0x1c;
    out(g.Product(p),{0x20,0x410});
    p+=0x14;
    out(g.Curve(p),{0x41c});
    p+=0x10;
    out(g.Triple(p),{0xc});
    p+=0xc;
    out((g.U(p+0)+g.U(p+0x4)),{0xc});
    p+=0x8;
    out(g.Room(p),{0x10});
    p+=0xc;
    out(g.Room(p),{0x29c,0x1cc});
    p+=0xc;
    out(g.Product(p),{0x18});
    p+=0x14;
    out(g.Triple(p),{0x18,0x64});
    p+=0xc;
    out(g.Curve(p),{0x10});
    p+=0x10;
    out((g.U(p+0)+g.U(p+0x4)),{0xc});
    p+=0x8;
    out(Mux(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x28,0x34});
    p+=0x1c;
    out(g.Curve(p),{0x418,0x3c});
    p+=0x10;
    out(g.Triple(p),{0x10});
    p+=0xc;
    out(g.Triple(p),{0x414});
    p+=0xc;
    out(g.Latch(p),{0x3b8});
    p+=0x18;
    out(g.Product(p),{0x18});
    p+=0x14;
    out(g.Triple(p),{0x18,0xb8});
    p+=0xc;
    out(g.Curve(p),{0x10});
    p+=0x10;
    out((g.U(p+0)+g.U(p+0x4)),{0xc});
    p+=0x8;
    out(Mux(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x28,0x88});
    p+=0x1c;
    out(g.Curve(p),{0x24,0x18});
    p+=0x10;
    out(g.Triple(p),{0xfc});
    p+=0xc;
    out(g.Triple(p),{0x14});
    p+=0xc;
    out(g.Sum(p),{0x14});
    p+=0x10;
    out(Mux(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x30});
    p+=0x1c;
    out(g.Triple(p),{0x18,0xe8});
    p+=0xc;
    out(g.Product(p),{0x20,0x54});
    p+=0x14;
    out(g.Curve(p),{0x28});
    p+=0x10;
    PlayerStep(p,player++);
    p+=0x70;
    out(g.Sum(p),{0x14});
    p+=0x10;
    out(Mux(p),{0x28});
    p+=0x10;
    out(g.Ramp(p),{0x24});
    p+=0x1c;
    out(g.Product(p),{0x20,0x54});
    p+=0x14;
    out(g.Curve(p),{0x28});
    p+=0x10;
    PlayerStep(p,player++);
    p+=0x70;
    out((g.U(p+0)+g.U(p+0x4)),{0xc});
    p+=0x8;
    out(g.Triple(p),{0x10});
    p+=0xc;
    out(AddCounted(p),{0xfc,0x38});
    p+=0x14;
    PlayerStep(p,player++);
    p+=0x70;
    out(unsigned(std::max(std::bit_cast<int>(g.U(p+0)),g.I(p+0x4))),{0x8});
    p+=0x8;
    out((g.U(p+0)-g.U(p+0x4)),{0xc});
    p+=0x8;
    out(g.Triple(p),{0x14});
    p+=0xc;
    out(g.Room(p),{0x10});
    p+=0xc;
    out(g.Triple(p),{0x14});
    p+=0xc;
    out(g.Sum(p),{0x1c});
    p+=0x14;
    out(g.Triple(p),{0x3c});
    p+=0xc;
    PlayerStep(p,player++);
    p+=0x70;
    out(g.Pick(p),{0x1c});
    p+=0x10;
    out(AddCounted(p),{0x14});
    p+=0x10;
    out(g.Room(p),{0x30});
    p+=0xc;
    PlayerStep(p,player++);
    p+=0x70;
    Destroy(p);
    p+=0x10;
    if(p!=g.data_.size()||player!=players_.size())throw std::runtime_error("SKID node extent mismatch");
}
}
