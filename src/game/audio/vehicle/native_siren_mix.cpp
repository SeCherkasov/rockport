#include "native_siren_mix.h"
#include "game/audio/curves/gain_curve.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <fstream>
#include <stdexcept>
namespace nfs::audio {
namespace {
int Signed(unsigned x){return std::bit_cast<int>(x);}
int Q15(unsigned a,unsigned b){return Signed(a*b)>>15;}
int DbPitch(float ratio){
    return math::WithPrecision([&]<class Real>{
        auto R=[](math::Calculation x){return math::RoundCalculation<Real>(x);};
        const bool above=ratio>1;
        const auto q=above?R(math::Calculation(32767)/ratio):R(math::Calculation(ratio)*32767);
        const int db=LookupPatternDecibels(unsigned(math::IntegerConversion::ToInt32(q)));
        return math::IntegerConversion::ToInt32(R(math::Calculation(db)*(above?-1.993157f:1.993157f)));
    });
}
}
bool NativeSirenMix::Load(const std::filesystem::path& path,std::string& error){
    try{
        std::ifstream in(path,std::ios::binary);std::vector<unsigned char>b{std::istreambuf_iterator<char>(in),{}};
        if(b.size()%4)throw std::runtime_error("unaligned siren MixMap");
        std::vector<unsigned>w;for(unsigned p=0;p<b.size();p+=4)
            w.push_back(unsigned(b[p])|unsigned(b[p+1])<<8|unsigned(b[p+2])<<16|unsigned(b[p+3])<<24);
        const auto at=[&](unsigned p){if(p%4)throw std::runtime_error("unaligned MixMap field");return w.at(p/4);};
        if(w.size()<17||at(4)<=4)throw std::runtime_error("missing CopCar MixMap");
        const unsigned table=at(8),cop=at(table+4*4),main=at(table);
        const unsigned spatial=cop+at(cop+8);if(at(spatial)!=3)throw std::runtime_error("unsupported CopCar spatial layout");
        unsigned p=spatial+16;
        for(unsigned n=0;n<3;++n){
            const unsigned count=(at(p)>>24)&15;curves_[n].clear();
            for(unsigned j=0;j<count;++j){std::array<unsigned,6>c{};for(unsigned k=0;k<6;++k)c[k]=at(p+4+j*24+k*4);curves_[n].push_back(c);}
            p+=4+count*24;
        }
        const auto notes=cop+at(cop+4);if(at(notes)!=2)throw std::runtime_error("unsupported CopCar note layout");
        noteExpansion_=at(notes+20);noteProximity_=at(notes+28);
        const unsigned records=cop+at(cop+16);p=records+16;
        if(at(records)<=9)throw std::runtime_error("missing siren MixMap records");
        for(unsigned n=0;n<at(records);++n){
            const unsigned count=(at(p)>>16)&255;
            if(n==8||n==9){
                if(n==8)seed_=std::int16_t(at(p+4)>>16);
                descriptors_[n-8].clear();
                // Output descriptor runs follow the authored record block.
                unsigned d=cop+at(cop+20);for(unsigned i=0;i<n;++i)d+=4+(at(d)&31)*4;
                const unsigned length=at(d)&31;
                for(unsigned k=0;k<length;++k)descriptors_[n-8].push_back(at(d+4+k*4));
            }
            p+=12+count*4;
        }
        unsigned sub=main+at(main+12)+16;for(unsigned n=0;n<4;++n)sub+=8+((at(sub)>>16)&255)*4;
        groupLow_=Signed(at(sub+4)|0xffff0000u);groupHigh_=(at(sub+4)>>16)&32767;
        unsigned mainNote=main+at(main+4)+16;for(unsigned n=0;n<3;++n)mainNote+=8+((at(mainNote+4)>>16)&31)*4;
        sfxHeader_=at(mainNote);sfxParameters_=at(mainNote+4);
        words_=std::move(w);error.clear();return true;
    }catch(const std::exception&e){error=e.what();return false;}
}
int NativeSirenMix::Note(unsigned header,int attenuation,unsigned parameters)const{
    const int sample=SampleGainCurve((header>>24)&15,attenuation,0);
    const int initial=std::int16_t(parameters);
    const int direct=initial>=0?initial:0;
    const int fall=32767-Lookup_4e4120(initial>=0?-initial:initial);
    const unsigned level=32767u-unsigned(Q15(unsigned(32767-sample),unsigned(fall)));
    return LookupPatternDecibels(level)+direct;
}
void NativeSirenMix::StepSpatial(Voice&v,unsigned index,unsigned mode){
    EvaluateSpatial(v.spatial[index],curves_[index],v.position,mode);
}
void NativeSirenMix::EvaluateSpatial(Spatial& state,std::span<const std::array<unsigned,6>> bank,
    std::array<unsigned,16>& position,unsigned mode){
    if(bank.empty())return;
    const auto found=std::find_if(bank.begin(),bank.end(),[&](const auto&c){return ((c[0]>>24)&15)==mode;});
    const auto&c=found==bank.end()?bank.front():*found;
    math::WithPrecision([&]<class Real>{
        using math::Calculation;const auto R=[](Calculation x){return math::RoundCalculation<Real>(x);};
        const auto F=[](Calculation x){return math::StoreCalculation32(x);};
        const unsigned source=(c[0]>>12)&15,carrier=(c[0]>>8)&15;
        const Calculation placed=source<2?R(Calculation(Signed(position[source==0?1:0]))*.01f):-1;
        const float rounded=F(placed);state.angle=carrier<2?position[carrier==0?3:2]:0;
        const auto quadrant=(state.angle>>14)&3,weight=state.angle-(quadrant<<14);
        const unsigned first=c[2+quadrant],second=c[2+((quadrant+1)&3)];
        const float lowFirst=float(first&32767),highFirst=float((first>>16)&32767),lowSecond=float(second&32767),highSecond=float((second>>16)&32767);
        if(placed>highFirst&&placed>highSecond){state.attenuationDb=-10000;state.attenuation=0;state.pitch=0;return;}
        const auto alongFirst=std::clamp(placed,Calculation(lowFirst),Calculation(highFirst));
        const float alongSecond=std::clamp(rounded,lowSecond,highSecond);
        const auto ratioFirst=R(R(alongFirst-lowFirst)/R(Calculation(highFirst)-lowFirst));
        const float ratioSecond=F(R(R(Calculation(alongSecond)-lowSecond)/R(Calculation(highSecond)-lowSecond)));
        const unsigned shifts[]{28,16,24,20};const unsigned shape=(c[1]>>shifts[quadrant])&15;
        const int a=SampleGainCurve(shape,math::IntegerConversion::ToInt32(R(ratioFirst*32767)),0);
        const int b=weight?SampleGainCurve(shape,math::IntegerConversion::ToInt32(R(Calculation(ratioSecond)*32767)),0):32767;
        state.attenuation=Q15(32767-weight*2,unsigned(a))+Q15(weight*2,unsigned(b));
        state.attenuationDb=LookupPatternDecibels(unsigned(state.attenuation));
        const unsigned duration=c[1]&65535;if(!duration)return;
        const bool firstForm=mode<=2||mode==4;
        const unsigned flag=firstForm?0x80000000u:0x40000000u;
        int travelled=0;
        if(position[15]&flag)position[15]&=~flag;
        else{
            const Calculation sum=R(R(Calculation(Signed(position[firstForm?13:14]))*.01f)+duration);
            const Calculation divisor=sum<=0?Calculation(duration):sum;
            travelled=DbPitch(F(R(Calculation(duration)/divisor)));
        }
        if(state.swing==0)state.swing=1;
        const float held=F(R(Calculation(Signed(position[firstForm?0:1]))*.01f));
        state.swing=F(held>state.previousDistance?R(Calculation(held)-state.previousDistance):R(Calculation(state.previousDistance)-held));state.previousDistance=held;
        state.pitch+=math::IntegerConversion::ToInt32(R(R(Calculation(travelled)-state.pitch)*gainCurveStorage.tables.voiceSmoothing));
    });
}
void NativeSirenMix::Update(std::span<Voice* const> voices,unsigned mode,const Shared&s){
    const int rawSfx=math::WithPrecision([&]<class Real>{
        auto R=[](math::Calculation x){return math::RoundCalculation<Real>(x);};
        const int master=math::IntegerConversion::ToInt32(R(math::Calculation(s.master)*32767));
        const auto factor=R(math::Calculation(SampleGainCurve(1,master,0))*.00003051851f);
        const auto product=R(R(math::Calculation(s.sfx)*s.master)*factor);
        return math::IntegerConversion::ToInt32(R(R(1-product)*32767));
    });
    const int sfxDb=Note(sfxHeader_,rawSfx,sfxParameters_);
    int group=0;
    for(auto*v:voices){for(unsigned i=0;i<3;++i)StepSpatial(*v,i,mode);
        const unsigned cop=words_.at(words_.at(2)/4+4)/4;
        const unsigned notes=cop+words_.at(cop+1)/4;
        v->expansionDb=Note(words_.at(notes+4),v->spatial[2].attenuation,noteExpansion_);
        v->proximityDb=Note(words_.at(notes+6),v->spatial[0].attenuation,noteProximity_);
        group+=v->proximityDb;
    }
    group=std::clamp(group,groupLow_,groupHigh_);
    for(auto*v:voices){
        const int gain=sfxDb+group+s.uvEsBoost+s.igCompression+Q15(unsigned(v->expansionDb),unsigned(s.skidsSideMagnitude));
        const int pitch=s.pursuitBreakPitch;
        for(unsigned kind=0;kind<2;++kind)for(auto d:descriptors_[kind]){
            const unsigned slot=(d>>26)&31,index=(d>>21)&31;const int trim=std::int16_t(d);
            int value;
            if(kind==0){
                value=Signed(d)<0?int(v->spatial[1].angle&65535):Lookup_4e4120(std::clamp(v->spatial[1].attenuationDb+gain+seed_+trim,-10000,0));
                if(index!=0)value=Lookup_4e4120(std::clamp(gain+seed_+trim,-10000,0));
            }else {const int sum=v->spatial[1].pitch+pitch+trim;value=sum< -4800?0:std::min(sum,2400);}
            const unsigned shift=(slot&1)*16,keep=65535u<<(((slot-1)&1)*16);
            v->packed[slot/2]=(v->packed[slot/2]&keep)|((unsigned(value)&65535)<<shift);
        }
    }
}
}
