#include "game/audio/mixer/native_player_mix_output.h"
#include "game/audio/curves/gain_curve.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "game/audio/vehicle/pitch_curve.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <bit>
#include <fstream>
#include <stdexcept>
namespace nfs::audio {
namespace {
using Bytes=std::span<const unsigned char>;
unsigned Word(Bytes b,std::size_t p){
    if(p>b.size()||b.size()-p<4)throw std::runtime_error("truncated player MixMap");
    return unsigned(b[p])|unsigned(b[p+1])<<8|unsigned(b[p+2])<<16|unsigned(b[p+3])<<24;
}
int Signed(unsigned value){return std::bit_cast<int>(value);}
int Add(int a,int b){return Signed(unsigned(a)+unsigned(b));}
}
bool NativePlayerMixOutput::Load(const std::filesystem::path& path,unsigned owner,std::string& error){
    return LoadKinds(path,owner,~0u,error);
}
bool NativePlayerMixOutput::LoadPitch(const std::filesystem::path& path,unsigned owner,std::string& error){
    return LoadKinds(path,owner,1u<<1,error);
}
bool NativePlayerMixOutput::LoadKinds(const std::filesystem::path& path,unsigned owner,unsigned kinds,std::string& error){
    try {
        std::ifstream in(path,std::ios::binary);
        if(!in)throw std::runtime_error("cannot open player MixMap");
        const std::vector<unsigned char> data{std::istreambuf_iterator<char>(in),{}};
        const Bytes bytes=data;const auto w=[&](std::size_t p){return Word(bytes,p);};
        const unsigned group=(owner>>16)&255u;
        if(group>=w(4))throw std::runtime_error("missing player MixMap group");
        const auto directory=std::size_t(w(8));
        const auto base=std::size_t(w(directory+std::size_t(group)*4));
        const auto records=base+w(base+16);
        const auto count=std::size_t(w(records));
        std::size_t cursor=records+16,output=base+w(base+20);
        std::vector<Record> next;
        for(std::size_t i=0;i<count;++i){
            const unsigned header=w(cursor),inputs=(header>>16)&255u,outputHeader=w(output);
            const unsigned outputs=outputHeader&31u,kind=(outputHeader>>24)&15u;
            if(w(cursor+8)==owner&&(kinds&(1u<<kind))){
                if(kind>4)throw std::runtime_error("unsupported player MixMap output kind");
                auto& row=next.emplace_back();row.kind=kind;row.seed=std::int16_t(w(cursor+4)>>16);
                for(unsigned n=0;n<inputs;++n){
                    const unsigned input=w(cursor+12+std::size_t(n)*4);
                    //4E3BE0 splits direct spatial inputs from additive words.
                    if((input&0xe0000000u)==0x80000000u)row.spatial.push_back(input);
                    else row.numeric.push_back(input);
                }
                for(unsigned n=0;n<(outputHeader&15u);++n)row.outputs.push_back(w(output+4+std::size_t(n)*4));
            }
            cursor+=12+std::size_t(inputs)*4;output+=4+std::size_t(outputs)*4;
        }
        if(next.empty())throw std::runtime_error("player sound object has no MixMap outputs");
        records_=std::move(next);packed_={};error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
std::vector<unsigned> NativePlayerMixOutput::NumericInputs() const {
    std::vector<unsigned> result;
    for(const auto& record:records_)for(unsigned key:record.numeric)
        if(std::find(result.begin(),result.end(),key)==result.end())result.push_back(key);
    return result;
}
std::vector<unsigned> NativePlayerMixOutput::SpatialInputs() const {
    std::vector<unsigned> result;
    for(const auto& record:records_)for(unsigned key:record.spatial)
        if(std::find(result.begin(),result.end(),key)==result.end())result.push_back(key);
    return result;
}
bool NativePlayerMixOutput::Update(bool enabled,const NumericQuery& numeric,const SpatialQuery& spatial,std::string& error){
    try {
        auto next=packed_;
        for(const auto& record:records_){
            int total=record.seed;std::vector<Spatial> positions;
            if(enabled){
                for(unsigned key:record.numeric){
                    const auto value=numeric?numeric(key):std::nullopt;
                    if(!value)throw std::runtime_error("missing player MixMap numeric producer "+std::to_string(key));
                    total=Add(total,*value);
                }
                for(unsigned key:record.spatial){
                    const auto value=spatial?spatial(key):std::nullopt;
                    if(!value)throw std::runtime_error("missing player MixMap spatial producer "+std::to_string(key));
                    positions.push_back(*value);
                }
            }
            const auto write=[&](unsigned descriptor,int value){
                const unsigned slot=(descriptor>>26)&31u,shift=(slot&1u)*16;
                next[slot/2]=(next[slot/2]&~(65535u<<shift))|((unsigned(value)&65535u)<<shift);
            };
            if(!enabled){
                if(!record.outputs.empty())write(record.outputs[0],record.kind==1?0:record.kind==2?25000:-10000);
                continue;
            }
            for(unsigned descriptor:record.outputs){
                const unsigned index=(descriptor>>21)&31u;
                const int trim=std::int16_t(descriptor);
                const bool linked=index<positions.size();
                int value;
                if(linked&&(descriptor&0x80000000u))value=int(positions[index].angle&65535u);
                else if(record.kind==0||record.kind==4){
                    int sum=Add(total,trim);if(linked)sum=Add(sum,positions[index].decibels);
                    value=Lookup_4e4120(std::clamp(sum,-10000,0));
                }else if(record.kind==1){
                    int sum=Add(total,trim);if(linked)sum=Add(sum,positions[index].pitch);
                    value=linked&&sum< -4800?0:std::clamp(sum,-4800,2400);
                }else if(record.kind==2){
                    const int sum=std::clamp(Add(total,trim),-10000,0);
                    value=linked?sum:math::WithPrecision([&]<class Real> {
                        const PitchCurveTables tables{gainCurveStorage.tables.semitoneRatio,
                                                      gainCurveStorage.tables.centRatio};
                        const auto ratio=PitchRatio(sum,tables);
                        return math::IntegerConversion::ToInt32(
                            math::RoundCalculation<Real>(ratio*25000.0f));
                    });
                }else value=linked?total:std::clamp(Add(total,trim),0,25000);
                write(descriptor,value);
            }
        }
        packed_=next;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
