#include "native_siren_playback.h"
#include <algorithm>
#include "game/math/precision_arithmetic.h"
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>

// Call the CRT binary64 ABI: GCC may otherwise inline fmod as x87 FPREM.
extern "C" double SirenScalarRemainder(double, double) asm("fmod");
namespace nfs::audio {
namespace {
using Bytes=std::span<const unsigned char>;
unsigned Word(Bytes bytes,std::size_t offset) {
    return unsigned(bytes[offset])|unsigned(bytes[offset+1])<<8|
        unsigned(bytes[offset+2])<<16|unsigned(bytes[offset+3])<<24;
}
}
bool NativeSirenPlayback::Load(const std::filesystem::path& path,std::string& error) {
    std::ifstream input(path,std::ios::binary);
    const std::vector<unsigned char> storage{std::istreambuf_iterator<char>(input),{}};
    const Bytes bytes=storage;
    const auto range=[&](std::size_t offset,std::size_t count) {
        return offset<=bytes.size() && count<=bytes.size()-offset;
    };
    if(!range(0,0x5c)||std::memcmp(bytes.data(),"ABKC",4)!=0) {
        error="invalid siren ABKC bank";return false;
    }
    const auto relocations=Word(bytes,0x34),bank=Word(bytes,0x20);
    if(!range(bank,0x14)||std::memcmp(bytes.data()+bank,"BNKl",4)!=0||
       !range(relocations,4)||Word(bytes,relocations)>(bytes.size()-relocations-4)/4) {
        error="invalid siren bank directory";return false;
    }
    const unsigned samples=unsigned(bytes[bank+6])|unsigned(bytes[bank+7])<<8;
    std::size_t selected=std::numeric_limits<std::size_t>::max();
    std::vector<unsigned> mapping;
    for(unsigned i=0;i<Word(bytes,relocations);++i) {
        const auto fixup=Word(bytes,relocations+4+i*4);
        if(!range(fixup,4))continue;
        const auto table=Word(bytes,fixup);
        if(!range(table,4))continue;
        const unsigned count=Word(bytes,table);
        if(!count||count>samples||!range(std::size_t(table)+4,std::size_t(count)*12))continue;
        std::vector<unsigned> rows;bool valid=true;
        for(unsigned row=0;row<count;++row) {
            const std::size_t at=std::size_t(table)+4+row*12;
            if(Word(bytes,at)!=0xff00||Word(bytes,at+4)>=samples||Word(bytes,at+8)!=0) {
                valid=false;break;
            }
            rows.push_back(Word(bytes,at+4));
        }
        if(!valid)continue;
        if(selected!=std::numeric_limits<std::size_t>::max() && selected!=table) {
            error="ambiguous siren sample selector";return false;
        }
        selected=table;mapping=std::move(rows);
    }
    if(mapping.empty()){error="missing siren sample selector";return false;}
    NativeAbkBank decoded;
    if(!decoded.Load(path,error,mapping))return false;
    for(const auto sample:mapping)if(decoded.Samples()[sample].pcm.empty()) {
        error="empty siren sample";return false;
    }
    Stop();bank_=std::move(decoded);selector_=std::move(mapping);error.clear();return true;
}
bool NativeSirenPlayback::LoadSamples(const std::filesystem::path& path,
        std::span<const unsigned> requested,std::string& error) {
    NativeAbkBank bank;
    if(requested.empty()||!bank.Load(path,error,requested))return false;
    for(unsigned sample:requested)if(sample>=bank.Samples().size()) {
        error="invalid resolved AEMS engine sample";return false;
    }
    Stop();bank_=std::move(bank);selector_.resize(bank_.Samples().size());
    for(unsigned i=0;i<selector_.size();++i)selector_[i]=i;
    error.clear();return true;
}
bool NativeSirenPlayback::PlayerFinished(unsigned index) const {
    return index<players_.size()&&!players_[index].active;
}
std::array<int,2> NativeSirenPlayback::PlayerPosition(unsigned index) const {
    if(index>=players_.size()||!players_[index].active)return {};
    const auto& player=players_[index];const auto& sample=bank_.Samples()[player.sample];
    if(!sample.rate||!sample.channels)return {};
    const auto frames=sample.pcm.size()/sample.channels;
    const auto position=std::min(std::size_t(player.cursor),frames);
    // 81A451: round the 1000/rate factor to binary32 before multiplying,
    // then FST32 and FISTP under the device's rounding mode.
    return math::WithPrecision([&]<class Real> {
        const auto factor=math::StoreCalculation32(math::RoundCalculation<Real>(
            math::Calculation(1000.f)/sample.rate));
        const auto milliseconds=[&](std::size_t count){
            const auto value=math::StoreCalculation32(math::IntegerFloatProduct<Real>(int(count),factor));
            return int(std::nearbyint(value));
        };
        return std::array<int,2>{player.looping?0:milliseconds(frames-position),milliseconds(position)};
    });
}
bool NativeSirenPlayback::SampleLoops(unsigned selector) const {
    if(selector>=selector_.size())return false;
    const auto& sample=bank_.Samples()[selector_[selector]];
    return sample.loopEnd>sample.loopBegin;
}
bool NativeSirenPlayback::SetPlayer(unsigned index,unsigned selector,float rate,
        float left,float right,bool looping,bool restart,std::string& error) {
    if(selector>=selector_.size()||!std::isfinite(rate)||rate<0||
       !std::isfinite(left)||!std::isfinite(right)) {
        error="invalid resolved siren player";return false;
    }
    if(index>=players_.size())players_.resize(std::size_t(index)+1);
    auto& player=players_[index];const auto sample=selector_[selector];
    if(restart||sample!=player.sample)player.cursor=0;
    player.sample=sample;player.rate=rate;player.left=left;player.right=right;
    // A zero BNKl directory slot is an authored absent voice, not PCM frame0.
    player.looping=looping;player.active=!bank_.Samples()[sample].pcm.empty();error.clear();return true;
}
void NativeSirenPlayback::StopPlayer(unsigned index) {
    if(index<players_.size())players_[index].active=false;
}
void NativeSirenPlayback::Stop(){players_.clear();}
void NativeSirenPlayback::Render(std::span<std::int16_t> stereo,unsigned sampleRate) {
    if(!sampleRate)return;
    for(std::size_t frame=0;frame<stereo.size()/2;++frame) {
        double mixed[2]{double(stereo[frame*2]),double(stereo[frame*2+1])};
        for(auto& player:players_) {
            if(!player.active)continue;
            const auto& sample=bank_.Samples()[player.sample];
            const auto frames=sample.pcm.size()/sample.channels;
            const bool loop=player.looping&&sample.loopEnd>=sample.loopBegin;
            const std::size_t end=loop?std::size_t(sample.loopEnd)+1:frames;
            if(player.cursor>=double(end)) {
                if(!loop){player.active=false;continue;}
                player.cursor=sample.loopBegin+SirenScalarRemainder(player.cursor-end,double(end-sample.loopBegin));
            }
            const auto at=std::size_t(player.cursor);
            const auto next=at+1<end?at+1:(loop?sample.loopBegin:at);
            const double fraction=player.cursor-double(at);
            for(unsigned channel=0;channel<2;++channel) {
                const auto source=std::min(channel,sample.channels-1);
                const double first=sample.pcm[at*sample.channels+source];
                const double second=sample.pcm[next*sample.channels+source];
                mixed[channel]+=(first+(second-first)*fraction)*(channel?player.right:player.left);
            }
            player.cursor+=double(sample.rate)*player.rate/sampleRate;
        }
        for(unsigned channel=0;channel<2;++channel)
            stereo[frame*2+channel]=std::int16_t(std::clamp(std::nearbyint(mixed[channel]),-32768.0,32767.0));
    }
}
}
