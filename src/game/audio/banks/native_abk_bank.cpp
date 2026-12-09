#include "game/audio/banks/native_abk_bank.h"
#include "game/audio/codec/native_eaxa_predictor.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>

namespace nfs::audio {
namespace {
using Bytes=std::span<const std::uint8_t>;
unsigned W(Bytes b,std::size_t p){return unsigned(b[p])|(unsigned(b[p+1])<<8)|(unsigned(b[p+2])<<16)|(unsigned(b[p+3])<<24);}
unsigned H(Bytes b,std::size_t p){return unsigned(b[p])|(unsigned(b[p+1])<<8);}
short Q(float x){return short(std::clamp(std::nearbyint(x),-32768.0f,32767.0f));}
bool DecodeChannel(Bytes b,std::size_t data,std::size_t end,unsigned revision,unsigned sampleCount,
                   unsigned channel,unsigned channels,std::vector<std::int16_t>& pcm,std::string& error){
    auto fail=[&](const char* why){error=why;return false;};
    const auto blocks=(std::size_t(sampleCount)+27)/28;
    if(blocks>(end-data)/15)return fail("truncated engine BNKl sample data");
    float current=0,previous=0;
    if(revision==1){
        if(end-data<4)return fail("truncated engine BNKl history");
        current=float(std::int16_t(H(b,data)));previous=float(std::int16_t(H(b,data+2)));data+=4;
    }
    std::size_t emitted = 0;
    constexpr float coefficients[]{0,.9375f,1.796875f,1.53125f,0,0,-.8125f,-.859375f,
         0,4096,8192,12288,16384,20480,24576,28672,-32768,-28672,-24576,-20480};
    // EA-XA recurrence, matching WordBlockTransform::DecodeWideBlock:
    // each published F32 sample becomes the next predictor's history.
    return math::WithPrecision([&]<class Real> {
    for(std::size_t block=0;block<blocks;++block){
        if(data==end)return fail("truncated engine BNKl block");
        if(b[data]==0xee){
            if(end-data<61)return fail("truncated engine BNKl literal block");
            auto be=[&](std::size_t p){return float(std::int16_t((unsigned(b[p])<<8)|b[p+1]));};
            current=be(data+1);previous=be(data+3);
            for(unsigned i=0;i<28&&emitted<sampleCount;++i)pcm[(emitted++)*channels+channel]=Q(be(data+5+i*2));
            data+=61;continue;
        }
        if(end-data<15)return fail("truncated engine BNKl packed block");
        const unsigned header=b[data++],predictor=header>>4,scale=header&15;
        const float first=coefficients[predictor],second=coefficients[predictor+4];
        for(unsigned i=0;i<28;++i){
            const unsigned packed=b[data+i/2],nibble=i%2?packed&15:packed>>4;
            const float residual=scale<=12?math::NativeLdexp(float(nibble<8?int(nibble):int(nibble)-16),12-int(scale)):0;
            const float next=detail::EaXaSample<Real>(previous,current,first,second,residual);
            if(!std::isfinite(next))return fail("invalid engine BNKl predictor");
            previous=current;current=next;
            if(emitted<sampleCount)pcm[(emitted++)*channels+channel]=Q(next);
        }
        data+=14;
    }
    return true;
    });
}
}
bool NativeAbkBank::Load(const std::filesystem::path& path,std::string& error,
        std::span<const unsigned> requested){
    samples_.clear();std::ifstream input(path,std::ios::binary);
    if(!input){error="cannot open engine ABK bank: "+path.string();return false;}
    std::vector<std::uint8_t> storage{std::istreambuf_iterator<char>(input),{}};Bytes b=storage;
    auto fail=[&](const char* why){samples_.clear();error=why;return false;};
    if(b.size()<0x5c||std::memcmp(b.data(),"ABKC",4)!=0||b[4]!=1||W(b,0x14)!=b.size())return fail("invalid engine ABKC image");
    const auto base=W(b,0x20),size=W(b,0x24);
    if(base>b.size()||size>b.size()-base||size<0x14||std::memcmp(b.data()+base,"BNKl",4)!=0||H(b,base+4)!=5)return fail("invalid engine BNKl image");
    const auto count=H(b,base+6);
    if(count>(size-0x14)/4)return fail("invalid engine BNKl entry table");
    samples_.resize(count);
    // MessageBankLayout::RelativeEntry823E2D: each pointer is relative to its
    // own DWORD at bank+14+index*4. A zero slot is an intentionally absent voice.
    for(unsigned index=0;index<count;++index){
        if(!requested.empty()&&std::find(requested.begin(),requested.end(),index)==requested.end())continue;
        const std::size_t slot=base+0x14+index*4,offset=W(b,slot);
        if(!offset)continue;
        if(offset>size-(slot-base)||slot+offset+4>base+size)return fail("invalid engine BNKl entry");
        std::size_t cursor=slot+offset;
        if(std::memcmp(b.data()+cursor,"PT",2)!=0)return fail("invalid engine BNKl patch header");
        cursor+=4;
        Sample& sample=samples_[index];unsigned revision=0,sampleCount=0;
        std::size_t data=0,secondData=0;bool finished=false;
        // StreamHeaderParser823E83 / SoundHeaderDecoder825069 share these
        // bounded patch tags. Memory banks use EA-XA revision one or two.
        while(cursor<base+size){
            const unsigned tag=b[cursor++];if(tag==0xff){finished=true;break;}
            if(tag==0xfd)continue;
            if(cursor==base+size)return fail("truncated engine BNKl tag");
            const unsigned length=b[cursor++];
            if(length>base+size-cursor)return fail("truncated engine BNKl value");
            unsigned value=0;if(length<=4)for(unsigned i=0;i<length;++i)value=(value<<8)|b[cursor+i];
            cursor+=length;
            switch(tag){
            case 0x80:revision=value;break;
            case 0x82:sample.channels=value;break;
            case 0x84:sample.rate=value;break;
            case 0x85:sampleCount=value;break;
            case 0x86:sample.loopBegin=value;break;
            case 0x87:sample.loopEnd=value;break;
            case 0x88:data=std::size_t(base)+value;break;
            case 0x89:secondData=std::size_t(base)+value;break;
            default:break;
            }
        }
        if(!finished||(revision!=1&&revision!=2)||(sample.channels!=1 && sample.channels!=2)||!sampleCount||sample.rate<1000||sample.rate>192000||
           data<base||data>base+size||sampleCount>std::numeric_limits<int>::max()){
            error="unsupported engine BNKl sample format at slot "+std::to_string(index)+
                " (revision="+std::to_string(revision)+", channels="+std::to_string(sample.channels)+
                ", samples="+std::to_string(sampleCount)+", data="+std::to_string(data)+")";
            samples_.clear();return false;
        }
        if(sample.channels==2 && (secondData<=data || secondData>=base+size))
            return fail("invalid second BNKl channel offset");
        const auto end=base+size;
        const auto firstEnd=sample.channels==2?secondData:end;
        const auto blocks=(std::size_t(sampleCount)+27)/28;
        if(blocks>(firstEnd-data)/15 || (sample.channels==2 && blocks>(end-secondData)/15))
            return fail("truncated engine BNKl channel data");
        sample.pcm.resize(std::size_t(sampleCount)*sample.channels);
        if(!DecodeChannel(b,data,firstEnd,revision,sampleCount,0,sample.channels,sample.pcm,error) ||
           (sample.channels==2 && !DecodeChannel(b,secondData,end,revision,sampleCount,1,2,sample.pcm,error))){
            samples_.clear();return false;
        }
        if(sample.loopBegin>sampleCount||sample.loopEnd>=sampleCount||sample.loopBegin>sample.loopEnd)return fail("invalid engine BNKl loop");
    }
    error.clear();return true;
}
}
