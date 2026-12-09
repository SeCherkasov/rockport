#include "game/audio/mixer/native_player_mix_inputs.h"
#include "game/audio/curves/gain_curve.h"
#include "game/math/precision_arithmetic.h"
#include <algorithm>
#include <bit>
#include <fstream>
#include <functional>
#include <stdexcept>
namespace nfs::audio {
namespace {
unsigned Identity(unsigned key){return key&0x00ff00ffu;}
int Q15(int a,int b){return std::bit_cast<int>(unsigned(a)*unsigned(b))>>15;}
class Image {
public:
    explicit Image(const std::filesystem::path& path) {
        std::ifstream in(path,std::ios::binary);
        if(!in)throw std::runtime_error("cannot open player MixMap inputs");
        data_={std::istreambuf_iterator<char>(in),{}};
    }
    unsigned Word(std::size_t p) const {
        if(p>data_.size()||data_.size()-p<4)throw std::runtime_error("truncated player MixMap inputs");
        return unsigned(data_[p])|unsigned(data_[p+1])<<8|unsigned(data_[p+2])<<16|unsigned(data_[p+3])<<24;
    }
    std::size_t Record(unsigned key,unsigned offset) const {
        const unsigned group=(key>>16)&255u,index=key&255u;
        if(group>=Word(4))throw std::runtime_error("missing player MixMap group");
        const auto base=std::size_t(Word(std::size_t(Word(8))+std::size_t(group)*4));
        const auto records=base+Word(base+offset);
        if(index>=Word(records))throw std::runtime_error("missing player MixMap input record");
        auto p=records+16;
        for(unsigned n=0;n<index;++n) {
            if(offset==4)p+=8+std::size_t((Word(p+4)>>16)&31u)*4;
            else if(offset==8)p+=4+std::size_t((Word(p)>>24)&15u)*24;
            else if(offset==12)p+=8+std::size_t((Word(p)>>16)&255u)*4;
            else p+=24+std::size_t((Word(p+4)>>16)&15u)*4;
        }
        return p;
    }
private:
    std::vector<unsigned char> data_;
};
int Require(std::optional<int> value,unsigned key) {
    if(!value)throw std::runtime_error("missing live player MixMap publisher "+std::to_string(key));
    return *value;
}
}
bool NativePlayerMixInputs::Load(const std::filesystem::path& path,std::span<const unsigned> roots,
                                 std::span<const unsigned> spatialRoots,std::string& error) {
    try {
        NativePlayerMixInputs next;Image image(path);
        std::function<void(unsigned)> add=[&](unsigned key) {
            const unsigned kind=key&0xe0000000u,id=Identity(key);
            if(kind==0x40000000u||kind==0x60000000u) {
                if(std::find(next.publishers_.begin(),next.publishers_.end(),key)==next.publishers_.end())next.publishers_.push_back(key);
            } else if(kind==0) {
                if(next.notes_.contains(id))return;
                const auto p=image.Record(key,4);auto& note=next.notes_[id];
                note.header=image.Word(p);note.parameters=image.Word(p+4);
                const unsigned count=(note.parameters>>16)&31u;
                for(unsigned n=0;n<count;++n)note.modifiers.push_back(image.Word(p+8+std::size_t(n)*4));
                add(note.header);for(unsigned input:note.modifiers)add(input);
            } else if(kind==0xa0000000u) {
                if(next.envelopes_.contains(id))return;
                const auto p=image.Record(key,24);auto& envelope=next.envelopes_[id];
                envelope.state.input=key;
                for(unsigned n=0;n<6;++n)envelope.state.record[n]=image.Word(p+std::size_t(n)*4);
                if(((envelope.state.record[0]>>24)&15u)>2)throw std::runtime_error("unsupported player MixMap envelope kind");
                const unsigned count=(envelope.state.record[1]>>16)&15u;
                for(unsigned n=0;n<count;++n)envelope.modifiers.push_back(image.Word(p+24+std::size_t(n)*4));
                add(envelope.state.record[2]);for(unsigned input:envelope.modifiers)add(input);
            } else if(kind==0x20000000u&&(key&0x10000000u)) {
                if(next.bounded_.contains(id))return;
                const auto p=image.Record(key,12);auto& bounded=next.bounded_[id];bounded.bounds=image.Word(p+4);
                const unsigned count=(image.Word(p)>>16)&255u;
                for(unsigned n=0;n<count;++n)bounded.inputs.push_back(image.Word(p+8+std::size_t(n)*4));
                for(unsigned input:bounded.inputs)add(input);
            } else throw std::runtime_error("unsupported player MixMap input class "+std::to_string(key));
        };
        for(unsigned key:roots)add(key);
        for(unsigned key:spatialRoots) {
            if((key&0xe0000000u)!=0x80000000u)throw std::runtime_error("invalid player MixMap spatial key");
            const auto p=image.Record(key,8);auto& spatial=next.spatial_[Identity(key)];
            const unsigned count=(image.Word(p)>>24)&15u;
            for(unsigned n=0;n<count;++n) {
                auto& curve=spatial.curves.emplace_back();
                for(unsigned i=0;i<6;++i)curve[i]=image.Word(p+4+std::size_t(n)*24+i*4);
            }
        }
        *this=std::move(next);error.clear();return true;
    } catch(const std::exception& e){error=e.what();return false;}
}
std::optional<int> NativePlayerMixInputs::Value(unsigned key,bool numeric,const Query& raw) const {
    const unsigned kind=key&0xe0000000u,id=Identity(key);
    if(kind==0) {
        const auto found=notes_.find(id);if(found==notes_.end())return {};
        return numeric?found->second.level:found->second.sample;
    }
    if(kind==0xa0000000u) {
        const auto found=envelopes_.find(id);if(found==envelopes_.end())return {};
        return numeric?found->second.state.level:found->second.state.progress;
    }
    if(kind==0x20000000u) {
        const auto found=bounded_.find(id);if(found==bounded_.end())return {};
        return found->second.total;
    }
    return raw?raw(key):std::nullopt;
}
void NativePlayerMixInputs::Step(float milliseconds,const Query& raw,std::optional<std::array<unsigned,16>>& position,unsigned mode,
                                  std::optional<std::array<unsigned,16>>& rearPosition) {
    for(auto& [id,note]:notes_) {
        (void)id;
        note.sample=SampleGainCurve((note.header>>24)&15u,Require(Value(note.header,false,raw),note.header),0);
    }
    for(auto& [id,note]:notes_) {
        (void)id;
        const int initial=std::int16_t(note.parameters);
        const int fall=32767-Lookup_4e4120(initial<0?initial:-initial);
        int scale=32767;
        for(unsigned key:note.modifiers)scale=Q15(Require(Value(key,false,raw),key),scale);
        const auto level=32767u-unsigned(Q15(32767-note.sample,fall));
        note.level=Q15(scale,std::bit_cast<int>(unsigned(LookupPatternDecibels(level))+unsigned(std::max(initial,0))));
    }
    for(auto& [id,spatial]:spatial_) {
        auto& source=id==0x00020007u?rearPosition:position;
        if(source)NativeSirenMix::EvaluateSpatial(spatial.state,spatial.curves,*source,mode);
    }
    for(auto& [id,envelope]:envelopes_) {
        (void)id;const auto gate=envelope.state.record[2];
        envelope.state.Advance(milliseconds,Require(Value(gate,false,raw),gate));
        std::vector<int> modifiers;modifiers.reserve(envelope.modifiers.size());
        for(unsigned key:envelope.modifiers)modifiers.push_back(Require(Value(key,false,raw),key));
        envelope.state.ApplyModifiers(modifiers);
    }
    // CreateSubMixChannels registers group/layer/record order. A parent at
    // index2 sees index13's preceding pass, even though index0 is already new.
    for(auto& [id,bounded]:bounded_) {
        (void)id;unsigned total=0;
        for(unsigned key:bounded.inputs)total+=unsigned(Require(Value(key,true,raw),key));
        const int upper=int((bounded.bounds>>16)&32767u),lower=std::bit_cast<int>(bounded.bounds|0xffff0000u);
        bounded.total=std::bit_cast<int>(total);
        if(bounded.total>upper)bounded.total=upper;
        if(bounded.total<lower)bounded.total=lower;
    }
}
bool NativePlayerMixInputs::Advance(float seconds,const Query& raw,std::optional<std::array<unsigned,16>> position,
                                    unsigned mode,std::string& error,std::optional<std::array<unsigned,16>> rearPosition) {
    try {
        // Missing owners leave all histories untouched, including envelope clocks.
        for(unsigned key:publishers_)Require(raw?raw(key):std::nullopt,key);
        auto next=*this;
        const float milliseconds=math::WithPrecision([&]<class Real>{return math::StoreCalculation32(
            math::RoundCalculation<Real>(math::Calculation(seconds)*1000.f));});
        next.Step(milliseconds,raw,position,mode,rearPosition);*this=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
std::optional<int> NativePlayerMixInputs::Read(unsigned key)const{return Value(key,true,{});}
std::optional<NativePlayerMixOutput::Spatial> NativePlayerMixInputs::Position(unsigned key)const {
    const auto found=spatial_.find(Identity(key));if(found==spatial_.end())return {};
    const auto& value=found->second.state;
    return NativePlayerMixOutput::Spatial{value.angle,value.attenuationDb,value.pitch};
}
}
