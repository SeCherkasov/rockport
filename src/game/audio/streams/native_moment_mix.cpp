#include "game/audio/streams/native_moment_mix.h"
#include "game/audio/controllers/tunnel_sound_native.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/audio/curves/gain_curve.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <bit>
#include <fstream>
#include <stdexcept>
namespace nfs::audio {
void NativeMomentMixParameters::PublishTunnelOutputs(std::span<const int,7> values) {
    std::copy(values.begin(),values.end(),tunnel_.begin());
    tunnelPublished_=true;
}
void NativeMomentMixParameters::PublishTunnel(bool inTunnel,int kind) {
    PublishTunnelKindOutputs(tunnel_.data(),inTunnel,kind);
    tunnelPublished_=true;
}
bool NativeMomentMixParameters::PublishTunnelZones(std::span<const unsigned char> zones,
                                                  const float point[3],std::string& error) {
    const auto word=[](const unsigned char* p) {
        return unsigned(p[0])|unsigned(p[1])<<8|unsigned(p[2])<<16|unsigned(p[3])<<24;
    };
    // 4C5C00's order matters for overlapping authored zones.
    for(unsigned kind:{3u,4u,5u,7u,10u}) {
        auto remaining=zones;
        while(!remaining.empty()) {
            if(remaining.size()<0x44) {error="truncated sound tunnel zone";return false;}
            const auto* p=remaining.data();
            const unsigned size=unsigned(p[0x42])|unsigned(p[0x43])<<8;
            const unsigned count=unsigned(p[0x40])|unsigned(p[0x41])<<8;
            if(size<0x44 || size>remaining.size() || count>32767 || count*8>size-0x44) {
                error="invalid sound tunnel zone";return false;
            }
            if(word(p)==kind && count>=3) {
                const auto number=[&](unsigned at){return std::bit_cast<float>(word(p+at));};
                if(point[0]>=number(0x20)&&point[0]<=number(0x28)&&
                   point[1]>=number(0x24)&&point[1]<=number(0x2c)&&
                   math::PointInsideRingOnStack(point,p+0x44,int(count)) &&
                   (number(0x14)==0 || number(0x14)>=point[2])) {
                    // FindTunnel returns the first height-eligible record;
                    // kind10's visitInfo==1 then rejects that record outright.
                    const unsigned flags=unsigned(p[0x1a])|unsigned(p[0x1b])<<8;
                    PublishTunnel(kind!=10 || flags!=1,int(kind));
                    error.clear();return true;
                }
            }
            remaining=remaining.subspan(size);
        }
    }
    PublishTunnel(false,0);error.clear();return true;
}
void NativeMomentMixParameters::MiscSound(unsigned kind) {
    // 4EBDAD writes before the switch's range test.
    if(kind<common_.size())common_[kind]=32767;
}
void NativeMomentMixParameters::EndCommonUpdate() {
    // 4EC0B0 clears only these five words, not the whole block.
    std::fill_n(common_.begin(),5,0);
}
bool NativeMomentMixParameters::Read(unsigned key,int& value) const {
    const unsigned slot=key&15;
    if((key&~15u)==0x40000040u && slot<common_.size()) {
        value=common_[slot];return true;
    }
    if((key&~15u)==0x60020060u && slot<tunnel_.size() && tunnelPublished_) {
        value=tunnel_[slot];return true;
    }
    return false;
}
bool NativeMomentMix::AdvanceExternal(float seconds,const NativeMomentMixParameters& parameters,
                                     std::string& error) {
    // Do not partially advance the registry when a producer is absent.
    for(const auto& item:external_) {
        int gate;
        if(!parameters.Read(item.record[2],gate)) {
            error="missing published moment MixMap parameter "+std::to_string(item.record[2]);
            return false;
        }
    }
    const float milliseconds=math::WithPrecision([&]<class Real>() {
        return math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(seconds)*1000.f));
    });
    for(auto& item:external_) {
        item.db=LookupPatternDecibels(unsigned(SampleGainCurve((item.input>>24)&15,item.progress,0)));
        int gate=0;parameters.Read(item.record[2],gate);
        item.Advance(milliseconds,gate);
    }
    error.clear();return true;
}

bool NativeMomentMix::Load(const std::filesystem::path& path,unsigned volumeSlot,std::string& error) {
    try {
        std::ifstream file(path,std::ios::binary);
        std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(file),{}};
        const auto word=[&](unsigned at) {
            if(at>bytes.size() || bytes.size()-at<4)throw std::runtime_error("truncated moment MixMap");
            return unsigned(bytes[at])|unsigned(bytes[at+1])<<8|unsigned(bytes[at+2])<<16|unsigned(bytes[at+3])<<24;
        };
        const unsigned directory=word(8),main=word(directory);
        const auto requireExternal=[&](unsigned input) {
            if(std::any_of(external_.begin(),external_.end(),[&](const auto& item){return item.input==input;}))return;
            if(((input>>11)&31)!=6)throw std::runtime_error("unsupported moment MixMap external channel");
            const unsigned bank=(input>>16)&255;
            if(bank>=word(4))throw std::runtime_error("missing moment MixMap external bank");
            const unsigned descriptor=word(directory+bank*4);
            const unsigned events=descriptor+word(descriptor+24);
            const unsigned index=input&0x7ff;
            if(index>=word(events))throw std::runtime_error("missing moment MixMap envelope");
            unsigned cursor=events+16;
            for(unsigned i=0;i<index;++i)cursor+=24+((word(cursor+4)>>16)&15)*4;
            External item;item.input=input;
            for(unsigned i=0;i<6;++i)item.record[i]=word(cursor+i*4);
            const unsigned kind=(item.record[0]>>24)&15;
            if((kind!=1 && kind!=2) || ((item.record[1]>>16)&255))
                throw std::runtime_error("unsupported dependent moment MixMap envelope");
            external_.push_back(item);
        };
        unsigned block=main+word(main+4),cursor=block+16;
        notes_.clear();
        for(unsigned n=0;n<word(block);++n) {
            const unsigned header=word(cursor),parameters=word(cursor+4);
            notes_.push_back({header,parameters});
            cursor+=8+((parameters>>16)&31)*4;
        }
        block=main+word(main+8);cursor=block+16;
        curves_.clear();
        for(unsigned n=0;n<word(block);++n) {
            const unsigned count=(word(cursor)>>24)&15;
            auto& curves=curves_.emplace_back();
            for(unsigned c=0;c<count;++c) {
                auto& curve=curves.emplace_back();
                for(unsigned i=0;i<6;++i)curve[i]=word(cursor+4+c*24+i*4);
            }
            cursor+=4+count*24;
        }
        spatial_.assign(curves_.size(),{});
        const unsigned records=main+word(main+16);
        unsigned output=main+word(main+20);
        cursor=records+16;
        bool found=false;
        for(unsigned n=0;n<word(records);++n) {
            const unsigned count=(word(cursor)>>16)&255;
            const unsigned outputs=word(output)&31;
            bool matches=false,azimuth=false;
            int trim=0;
            for(unsigned i=0;i<outputs;++i) {
                const unsigned descriptor=word(output+4+i*4);
                const unsigned slot=(descriptor>>26)&31;
                if(slot==volumeSlot && !(descriptor&0x80000000u) && ((descriptor>>21)&31)==0) {
                    matches=true;
                    trim=std::int16_t(descriptor);
                }
                if(slot==0 && descriptor==0x80000000u)azimuth=true;
            }
            // InitSFX (4F3FD0) registers the moment stream as sound object
            // type 0, subtype 6. Other objects have their own packed outputs
            // with the same slot numbers in this map.
            constexpr unsigned momentOutputBlock=0x40000000u|(6u<<4);
            // These envelopes are scene-owned, not restarted when another
            // moment selects a different output slot. Discover both dependencies.
            if(word(cursor+8)==momentOutputBlock)
                for(unsigned i=0;i<count;++i) {
                    const unsigned input=word(cursor+12+i*4);
                    if((input&0xe0000000u)==0xa0000000u)requireExternal(input);
                }
            if(matches && word(cursor+8)==momentOutputBlock) {
                if(found)throw std::runtime_error("ambiguous moment MixMap output");
                found=true;
                seed_=std::int16_t(word(cursor+4)>>16);
                trim_=trim;
                hasAzimuth_=azimuth;
                inputs_.clear();
                for(unsigned i=0;i<count;++i) {
                    const unsigned input=word(cursor+12+i*4);
                    const unsigned kind=input>>28,index=input&0x7ff;
                    if(kind!=11 && (((input>>16)&255)!=0 || (kind!=9 && kind!=3)))
                        throw std::runtime_error("unsupported moment MixMap input");
                    if(kind==9) {
                        if(index>=curves_.size())throw std::runtime_error("missing moment spatial input");
                        spatialIndex_=index;
                    } else if(kind==3) {
                        if(index>=notes_.size())throw std::runtime_error("missing moment level input");
                        if((notes_[index].parameters>>16)&31)throw std::runtime_error("unsupported dependent moment level input");
                        if((notes_[index].header&255)>=6)throw std::runtime_error("unsupported moment master-volume channel");
                    }
                    inputs_.push_back(input);
                }
            }
            cursor+=12+count*4;
            output+=4+outputs*4;
        }
        if(!found && volumeSlot!=~0u)throw std::runtime_error("missing authored moment MixMap output");
        error.clear();
        return true;
    } catch(const std::exception& e) {
        error=e.what();
        return false;
    }
}
int NativeMomentMix::Level(std::array<unsigned,16>& position,std::span<const float,7> gains,
                          unsigned listenerMode,unsigned& azimuth) {
    for(const auto input:inputs_)if((input>>28)==9) {
        const unsigned index=input&0x7ff;
        NativeSirenMix::EvaluateSpatial(spatial_[index],curves_[index],position,listenerMode);
    }
    int db=seed_;
    for(const auto input:inputs_) {
        const unsigned index=input&0x7ff;
        if((input&0xe0000000u)==0xa0000000u) {
            const auto item=std::find_if(external_.begin(),external_.end(),[&](const auto& value){return value.input==input;});
            // Interned db comes from the previous envelope progress (4F4270).
            db=std::bit_cast<int>(unsigned(db)+unsigned(item->db));
            continue;
        }
        if((input>>28)==9) {
            db+=spatial_[index].attenuationDb;
            continue;
        }
        const auto note=notes_[index];
        const unsigned channel=note.header&255;
        // MasterVolume4B59F0's six authored controller outputs.
        constexpr unsigned channels[]{2,3,1,4,6,6};
        if(channel>=std::size(channels))continue;
        const int raw=math::WithPrecision([&]<class Real>() {
            const auto round=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
            const int master=math::IntegerConversion::ToInt32(round(math::Calculation(gains[0])*32767));
            const auto factor=round(math::Calculation(SampleGainCurve(1,master,0))*.00003051851f);
            const auto product=round(round(math::Calculation(gains[channels[channel]])*gains[0])*factor);
            return math::IntegerConversion::ToInt32(round(round(1-product)*32767));
        });
        const int sample=SampleGainCurve((note.header>>24)&15,raw,0);
        const int initial=std::int16_t(note.parameters);
        const int direct=std::max(initial,0);
        const int fall=32767-Lookup_4e4120(initial>=0?-initial:initial);
        const unsigned level=32767u-unsigned(std::bit_cast<int>(unsigned(32767-sample)*unsigned(fall))>>15);
        db+=LookupPatternDecibels(level)+direct;
    }
    azimuth=hasAzimuth_?spatial_[spatialIndex_].angle&65535:0;
    return Lookup_4e4120(std::clamp(db+trim_,-10000,0))&32767;
}
}
