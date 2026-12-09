#include "native_siren_graph.h"
#include "game/math/calculation.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>
namespace nfs::audio {
namespace {
unsigned Read(std::span<const std::uint8_t> b,unsigned p){
    if(p>b.size()||b.size()-p<4)throw std::runtime_error("truncated siren graph word");
    return unsigned(b[p])|unsigned(b[p+1])<<8|unsigned(b[p+2])<<16|unsigned(b[p+3])<<24;
}
int Round(float f){return int(std::nearbyint(f));}
}
unsigned NativeSirenGraph::U(unsigned p)const{return Read(data_,p);}
int NativeSirenGraph::I(unsigned p)const{return std::bit_cast<int>(U(p));}
float NativeSirenGraph::F(unsigned p)const{return std::bit_cast<float>(U(p));}
unsigned NativeSirenGraph::B(unsigned p)const{return data_.at(p);}
unsigned NativeSirenGraph::H(unsigned p)const{return B(p)|(B(p+1)<<8);}
void NativeSirenGraph::W(unsigned p,unsigned w){for(unsigned n=0;n<4;++n)data_.at(p+n)=std::uint8_t(w>>(n*8));}
void NativeSirenGraph::V(unsigned p,float f){W(p,std::bit_cast<unsigned>(f));}
void NativeSirenGraph::Byte(unsigned p,unsigned b){data_.at(p)=std::uint8_t(b);}
bool NativeSirenGraph::Load(const std::filesystem::path& path,std::string& error){
    std::ifstream input(path,std::ios::binary);
    std::vector<std::uint8_t> image{std::istreambuf_iterator<char>(input),{}};
    try {
        // SIREN's second section has five registered player records. The
        // instance prefix is the 0x18-byte runtime header built by 81A86B.
        if(image.size()<0x5c||std::memcmp(image.data(),"ABKC",4))throw std::runtime_error("invalid siren module");
        unsigned section=Read(image,0x1c);
        section+=0x3c+(unsigned(image.at(section+0x24))+image.at(section+0x27))*4;
        const auto bytes=Read(image,section+0x30),source=Read(image,section+0x2c);
        if(bytes!=0x688||image.at(section+0x24)!=5||source>image.size()||bytes>image.size()-source)
            throw std::runtime_error("unsupported siren graph layout");
        std::vector<std::uint8_t> data(image.begin()+source+0x18,image.begin()+source+bytes);
        image_=std::move(image);data_=std::move(data);players_={};error.clear();return true;
    } catch(const std::exception& e){error=e.what();return false;}
}
void NativeSirenGraph::Restore(std::span<const std::uint8_t> data){
    if(data.size()!=data_.size())throw std::runtime_error("wrong siren graph snapshot size");
    std::copy(data.begin(),data.end(),data_.begin());
}
unsigned NativeSirenGraph::Take(unsigned p){const auto value=U(p+0x10);W(p+0x10,0);return value;}
unsigned NativeSirenGraph::Pick(unsigned p){
    if(!U(p+12))return U(p+8);
    const auto span=U(p+4);if(!span)throw std::runtime_error("zero siren random span");
    const auto result=U(p)+(*random_)()%span;W(p+8,result);return result;
}
unsigned NativeSirenGraph::Latch(unsigned p){
    const int value=I(p+20);
    if(value>=I(p)&&value<=I(p+4)){
        if(!B(p+16)){Byte(p+16,1);Byte(p+17,1);return 1;}
    } else if(value>=I(p+8)&&value<=I(p+12))Byte(p+16,0);
    Byte(p+17,0);return 0;
}
unsigned NativeSirenGraph::Tick(unsigned p){return math::WithPrecision([&]<class Real>() -> unsigned {
    if(U(p+8))V(p,0);
    const auto clock=F(p);if(!(clock>=0)){Byte(p+4,0);return 0;}
    if(Real(I(p+12))<=clock){V(p,-1);Byte(p+4,1);return 1;}
    V(p,float(Real(elapsed_)+clock));Byte(p+4,0);return 0;

});}
unsigned NativeSirenGraph::First(unsigned p){
    for(unsigned i=0;i<B(p+2);++i)if(U(p+H(p)+i*4)){W(p+4,U(p+8+i*4));break;}
    return U(p+4);
}
unsigned NativeSirenGraph::Any(unsigned p){for(unsigned i=0;i<B(p);++i)if(U(p+4+i*4))return 1;return 0;}
void NativeSirenGraph::Arm(unsigned p){
    const auto at=p+0x18+B(p+3)*8;const float value=F(at),span=F(at+4)-F(p+12);
    V(p+4,value);const float rate=span/value;V(p+8,rate);V(p+8,rate*elapsed_);
}
unsigned NativeSirenGraph::Envelope(unsigned p){return math::WithPrecision([&]<class Real>() -> unsigned {
    const auto command=p+H(p);const int code=I(command);
    if(code==1&&B(p+2)==0){Byte(p+3,0);W(p+12,U(p+20));Arm(p);}
    else if(code==3&&B(p+2)!=3&&int(B(p+3))<std::int16_t(H(p+18))){Byte(p+3,B(p+18));Arm(p);}
    else if(code==1||code==3){
        const auto segment=B(p+3),count=B(p+16);
        if(segment<count){
            const Real left=Real(F(p+4))-elapsed_;V(p+4,float(left));
            if(!(left<=0))V(p+12,float(Real(F(p+8))+F(p+12)));
            else {V(p+12,F(p+0x1c+segment*8));Byte(p+3,segment+1);
                if(B(p+3)>=count)V(p+12,0);else Arm(p);}
        } else V(p+12,0);
    } else if(code!=2)V(p+12,0);
    Byte(p+2,B(command));return unsigned(Round(F(p+12)));

});}
unsigned NativeSirenGraph::Curve(unsigned p){return math::WithPrecision([&]<class Real>() -> unsigned {
    const int key=I(p+12);if(key==I(p+4))return U(p+8);
    const auto table=U(p);const int low=std::bit_cast<int>(Read(image_,table+4));
    const int high=std::bit_cast<int>(Read(image_,table+8));
    const int offset=std::clamp(key,low,high)-low;
    const unsigned kind=image_.at(table),count=unsigned(image_.at(table+2))|(unsigned(image_.at(table+3))<<8);
    const auto element=[&](int i)->int{
        const auto at=table+16+i*(kind==1?1:kind==2?2:4);
        if(kind==1)return std::int8_t(image_.at(at));
        if(kind==2)return std::int16_t(unsigned(image_.at(at))|(unsigned(image_.at(at+1))<<8));
        return std::bit_cast<int>(Read(image_,at));
    };
    const float step=std::bit_cast<float>(Read(image_,table+12));int answer;
    if(step==1)answer=element(offset);
    else {const Real scaled=Real(offset)*step;const float held=float(scaled);
        const int base=Round(float(scaled-Real(.5f)));const int next=base+1<int(count)?base+1:int(count)-1;
        const Real first=element(base),second=element(next);
        answer=Round(float((second-first)*(Real(held)-base)+first));}
    W(p+4,unsigned(key));W(p+8,unsigned(answer));return U(p+8);

});}
unsigned NativeSirenGraph::Room(unsigned p){const int difference=std::bit_cast<int>(U(p+4)-U(p+8));return unsigned(std::max(difference,I(p)));}
unsigned NativeSirenGraph::Product(unsigned p){return math::WithPrecision([&]<class Real>() -> unsigned {
    Real product=I(p+8);for(unsigned i=1;i<B(p);++i)product*=I(p+8+i*4);
    return unsigned(Round(float(product*F(p+4))));

});}
unsigned NativeSirenGraph::Ramp(unsigned p){return math::WithPrecision([&]<class Real>() -> unsigned {
    const int target=I(p+24);const Real wanted=target;
    if(wanted==F(p))return unsigned(target);
    if(target!=I(p+8)||I(p+16)!=I(p+12)){
        const int updates=I(p+16);W(p+8,unsigned(target));W(p+12,unsigned(updates));
        if(updates<=0){V(p,float(wanted));return unsigned(target);}
        const Real distance=wanted-F(p);V(p+4,float(distance));
        V(p+4,float(distance/updates*elapsed_*Real(1.f/4096)));}
    const Real moved=Real(I(p+20))*F(p+4)+F(p);V(p,float(moved));
    if(!(F(p+4)>=0)){if(moved<wanted)V(p,float(wanted));}
    else if(moved>wanted)V(p,float(wanted));
    return unsigned(Round(F(p)));

});}
unsigned NativeSirenGraph::Sum(unsigned p){unsigned total=U(p+8);for(unsigned i=1;i<B(p);++i)total+=U(p+8+i*4);return unsigned(std::min(std::bit_cast<int>(total),I(p+4)));}
unsigned NativeSirenGraph::Triple(unsigned p){return math::WithPrecision([&]<class Real>() -> unsigned {return unsigned(Round(float(Real(I(p+8))*I(p+4)*F(p))));
});}
unsigned NativeSirenGraph::PlayerStep(unsigned p,unsigned index){
    auto& output=players_[index];const int wanted=std::clamp(I(p+24),0,2);
    const int current=std::int8_t(B(p+12));const int kind=std::int8_t(B(p+16));
    output.restart=false;
    if(wanted!=current){
        if(wanted==0)Byte(p+16,0xff);
        else if(wanted==1&&kind<0&&!(current==2&&B(p+13)==1)){
            output.restart=true;Byte(p+16,0);}
        Byte(p+13,unsigned(current));Byte(p+12,unsigned(wanted));
    }
    output.active=wanted==1&&std::int8_t(B(p+16))>=0;
    const auto table=U(p+4),count=Read(image_,table);
    output.selector=unsigned(std::clamp(I(p+20),0,int(count)-1));
    output.parameters={};
    for(unsigned n=0;n<B(p+14);++n){const auto at=p+28+n*12;const auto type=B(at);
        if(type<output.parameters.size())output.parameters[type]=I(at+8);
        if(output.active)W(at+4,U(at+8));}
    return output.active?1:unsigned(wanted);
}
std::span<const NativeSirenGraph::Player> NativeSirenGraph::Update(std::span<const int,9> parameters,float milliseconds,const Random& random){
    if(data_.empty()||!std::isfinite(milliseconds)||milliseconds<=0)throw std::runtime_error("invalid siren graph step");
    elapsed_=milliseconds;random_=&random;
    for(unsigned i=0;i<9;++i)W(0x28+i*4,unsigned(parameters[i]));
    Step();return players_;
}
void NativeSirenGraph::Step(){
    unsigned result=0;
    result=Take(0x0); // 1b2 callback 0
    W(0x1b4,result);
    result=U(0x28); // 1c1 callback 1
    W(0xbc,result);
    W(0xd0,result);
    W(0x5a8,result);
    result=U(0x2c);
    W(0x68,result);
    result=U(0x30);
    W(0x548,result);
    W(0x4d8,result);
    W(0x418,result);
    W(0x3a8,result);
    W(0x62c,result);
    result=U(0x34);
    W(0xb0,result);
    result=U(0x38);
    W(0x88,result);
    W(0xa0,result);
    W(0x124,result);
    W(0x248,result);
    result=U(0x3c);
    W(0x560,result);
    W(0x4f0,result);
    W(0x3c0,result);
    W(0x430,result);
    W(0x644,result);
    result=U(0x40);
    W(0x56c,result);
    W(0x4fc,result);
    W(0x3cc,result);
    W(0x43c,result);
    W(0x650,result);
    result=U(0x44);
    W(0x578,result);
    W(0x508,result);
    W(0x3d8,result);
    W(0x448,result);
    W(0x65c,result);
    result=U(0x48);
    W(0x554,result);
    W(0x4e4,result);
    W(0x424,result);
    W(0x3b4,result);
    W(0x638,result);
    result=U(0x4c);
    Byte(0x4c,0);
    W(0x5c,result);
    result=Pick(0x50); // 2b5 callback 7
    W(0x70,result);
    result=Sum(0x60); // 2c1 callback 30
    W(0x198,result);
    result=Latch(0x74); // 2d0 callback 10
    W(0x268,result);
    W(0x2d0,result);
    W(0x598,result);
    result=Latch(0x8c); // 2eb callback 10
    W(0x264,result);
    W(0x2cc,result);
    W(0x594,result);
    result=Curve(0xa4); // 306 callback 15
    W(0xb8,result);
    W(0xc8,result);
    result=Triple(0xb4); // 315 callback 35
    W(0xf0,result);
    result=Room(0xc0); // 321 callback 31
    W(0xd4,result);
    result=Triple(0xcc); // 32d callback 35
    W(0x10c,result);
    result=Ramp(0xd8); // 339 callback 29
    W(0x2e8,result);
    W(0x280,result);
    result=Ramp(0xf4); // 34e callback 29
    W(0x458,result);
    W(0x328,result);
    result=Latch(0x110); // 363 callback 10
    W(0x134,result);
    W(0x1a8,result);
    W(0x270,result);
    W(0x2d8,result);
    W(0x5a0,result);
    result=First(0x128); // 387 callback 12
    W(0x190,result);
    W(0x1f4,result);
    result=Envelope(0x138); // 399 callback 14
    W(0x19c,result);
    result=Room(0x194); // 3a5 callback 31
    W(0x530,result);
    W(0x4c0,result);
    W(0x400,result);
    W(0x390,result);
    W(0x614,result);
    result=Tick(0x1a0); // 3cc callback 11
    W(0x1b8,result);
    result=Any(0x1b0); // 3d8 callback 13
    W(0x66c,result);
    result=Envelope(0x1bc); // 3e7 callback 14
    W(0x200,result);
    W(0x20c,result);
    W(0x218,result);
    W(0x224,result);
    W(0x230,result);
    result=Room(0x1f8); // 3ff callback 31
    W(0x45c,result);
    result=Room(0x204); // 40e callback 31
    W(0x2ec,result);
    result=Room(0x210); // 41d callback 31
    W(0x284,result);
    result=Room(0x21c); // 429 callback 31
    W(0x32c,result);
    result=Room(0x228); // 438 callback 31
    W(0x5c0,result);
    result=Latch(0x234); // 447 callback 10
    W(0x26c,result);
    W(0x2d4,result);
    W(0x59c,result);
    result=First(0x24c); // 45f callback 12
    W(0x27c,result);
    W(0x324,result);
    result=Product(0x274); // 471 callback 21
    W(0x2a0,result);
    result=Ramp(0x288); // 47d callback 29
    W(0x2b0,result);
    W(0x40c,result);
    result=Curve(0x2a4); // 48f callback 15
    W(0x368,result);
    result=First(0x2b4); // 49e callback 12
    W(0x454,result);
    W(0x2e4,result);
    result=Product(0x2dc); // 4b0 callback 21
    W(0x308,result);
    result=Ramp(0x2f0); // 4bf callback 29
    W(0x318,result);
    W(0x4cc,result);
    result=Curve(0x30c); // 4d1 callback 15
    W(0x498,result);
    result=Product(0x31c); // 4e0 callback 21
    W(0x348,result);
    result=Ramp(0x330); // 4ec callback 29
    W(0x358,result);
    W(0x39c,result);
    result=Curve(0x34c); // 4fb callback 15
    W(0x364,result);
    result=Sum(0x35c); // 507 callback 30
    W(0x3f4,result);
    W(0x384,result);
    result=PlayerStep(0x36c,0); // 519 callback 27
    result=PlayerStep(0x3dc,1); // 522 callback 27
    result=Product(0x44c); // 52b callback 21
    W(0x478,result);
    result=Ramp(0x460); // 537 callback 29
    W(0x488,result);
    W(0x53c,result);
    result=Curve(0x47c); // 549 callback 15
    W(0x494,result);
    result=Sum(0x48c); // 555 callback 30
    W(0x524,result);
    W(0x4b4,result);
    result=PlayerStep(0x49c,2); // 567 callback 27
    result=PlayerStep(0x50c,3); // 570 callback 27
    result=First(0x57c); // 579 callback 12
    W(0x5b8,result);
    result=Triple(0x5a4); // 585 callback 35
    W(0x5bc,result);
    result=Product(0x5b0); // 591 callback 21
    W(0x5dc,result);
    result=Ramp(0x5c4); // 59d callback 29
    W(0x5ec,result);
    W(0x620,result);
    result=Curve(0x5e0); // 5ac callback 15
    result=PlayerStep(0x5f0,4); // 5b5 callback 27
    result=0; // 5be callback 4
}
}
