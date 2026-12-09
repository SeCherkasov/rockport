#include "game/anim/channels/channel_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstddef>
#include <cstring>

namespace nfs::anim {
namespace {
using Byte = unsigned char;
using RawWord = unsigned __attribute__((may_alias, aligned(1)));
unsigned Word(const void* p) { unsigned v; std::memcpy(&v,p,4); return v; }
unsigned Half(const void* p) { unsigned short v; std::memcpy(&v,p,2); return v; }
void Store(void* p,unsigned value) { std::memcpy(p,&value,4); }
float Number(const void* p) { return std::bit_cast<float>(Word(p)); }
float F32(math::Calculation v) { return math::StoreCalculation32(v); }
unsigned Terms(const void* p) { return Half(p); }
const Byte* Term(const void* p,unsigned i) { return static_cast<const Byte*>(p)+4+i*12; }
const Byte* Packed(const void* p) { return Term(p,Terms(p)); }
unsigned Kind(const void* p) { return static_cast<const Byte*>(p)[2]; }
unsigned Expand(unsigned word) { return ((word&0x8000u)<<16)|((word&0x7fffu)<<15); }
bool Selected(const unsigned* mask,unsigned i) { return !mask || (mask[i>>5]&(1u<<(i&31u)))!=0; }
}
void AdvanceDoorFades(DoorFadeState& state,float* output,const volatile unsigned& step) {
    math::WithPrecision([&]<class F> {
        auto R=[](math::Calculation x){return math::RoundCalculation<F>(x);};
        auto& fields=*static_cast<volatile DoorFadeState*>(&state);
        for(unsigned i=0;i<4;++i) {
            if(fields.duration[i]==0.0f) continue;
            const auto elapsed=R(math::Calculation(fields.elapsed[i])+std::bit_cast<float>(unsigned(step)));
            fields.elapsed[i]=F32(elapsed);
            if(elapsed<=0) Store(output+i,
                *reinterpret_cast<const volatile RawWord*>(&fields.start[i]));
            else if(fields.elapsed[i]<fields.duration[i]) {
                const auto ratio=R(math::Calculation(fields.elapsed[i])/fields.duration[i]);
                const auto scaled=R(ratio*fields.delta[i]);
                output[i]=F32(R(scaled+fields.start[i]));
            } else {
                const math::Calculation delta=fields.delta[i];
                fields.duration[i]=0;
                output[i]=F32(R(delta+fields.start[i]));
            }
        }
    });
}
int FindChannelKey(const NativeTrackDefinition& definition,int cached,unsigned timeWord) {
    const float time=std::bit_cast<float>(timeWord);
    const int wanted=math::IntegerConversion::ToInt32FromFloatBits(timeWord);
    const auto* times=definition.times;
    const unsigned count=definition.count;
    const unsigned first=times[0];
    if(math::Calculation(first)>math::Calculation(time)) return 0;
    unsigned index=cached>=1?unsigned(cached)-1u:0u;
    if(int(times[index])>wanted) {
        while(int(index)>0) { if(int(times[index])<=wanted) break; --index; }
    } else {
        while(int(index)<int(count-2u)) { if(int(times[index+1])>wanted) break; ++index; }
    }
    return int(index+1u);
}

namespace {
template<class F>
void AddSample(unsigned sample,const Byte* term,float* output,bool floorFirst,
               const volatile float* weight=nullptr) {
    using W=math::Calculation;
    auto R=[](W x){return math::RoundCalculation<F>(x);};
    W value=math::IntegerFloatProduct<F>(int(sample),Number(term+4));
    if(weight) {
        value=R(value+W(Number(term)));
        value=R(value*W(*weight));
        value=R(value+W(*output));
    } else if(floorFirst) value=R(R(value+W(Number(term)))+W(*output));
    else value=R(R(value+W(*output))+W(Number(term)));
    *output=F32(value);
}
unsigned SampleAt(const Byte* packed,unsigned kind,unsigned index) {
    if(kind==16) return Half(packed+index*2u);
    if(kind==8) return packed[index];
    return (packed[index>>1]>>((index&1u)*4))&15u;
}
}
void AccumulateQuantisedRange(const void* descriptor,unsigned first,int width,
    int applied,int wanted,const float* seed,float* output) {
    if(applied==wanted) return;
    math::WithPrecision([&]<class F> {
        if(wanted>applied&&wanted!=0&&applied!=-1) {
            if(seed!=output) for(int i=0;i<width;++i) Store(output+i,Word(seed+i));
        } else {
            for(int i=0;i<width;++i) Store(output+i,Word(Term(descriptor,first+unsigned(i))+8));
            applied=0;
        }
        if(wanted==0) return;
        const unsigned terms=Terms(descriptor),kind=Kind(descriptor);
        if(kind!=4&&kind!=8&&kind!=16) return;
        const Byte* source=Packed(descriptor);
        if(kind==4) source+=((terms+1u)>>1)*unsigned(applied)+first;
        else source+=(terms*unsigned(applied)+first)*(kind==16?2u:1u);
        for(int row=applied;row<wanted;++row) {
            if(kind==4) {
                const bool highFirst=(first&1u)!=0;
                const unsigned limit=unsigned(width)-1u;
                const unsigned trailing=(highFirst?limit:unsigned(width))&1u;
                unsigned index=0;
                if(int(limit)>0) {
                    if(highFirst) {
                        const unsigned sample=*source++>>4;
                        AddSample<F>(sample,Term(descriptor,first),output,false);
                        index=1;
                    }
                    while(int(index)<int(limit)) {
                        const unsigned byte=*source++;
                        AddSample<F>(byte&15u,Term(descriptor,first+index),output+index,false);
                        AddSample<F>(byte>>4,Term(descriptor,first+index+1u),output+index+1u,false);
                        index+=2;
                    }
                }
                if(trailing) {
                    const unsigned byte=*source++;
                    AddSample<F>(byte&15u,Term(descriptor,first+index),output+index,false);
                }
            } else {
                for(int i=0;i<width;++i) {
                    const unsigned sample=kind==16?Half(source+i*2):source[i];
                    const bool floorFirst=(i<width/4*4)&&(i%4!=0);
                    AddSample<F>(sample,Term(descriptor,first+unsigned(i)),output+i,floorFirst);
                }
                source+=unsigned(width)*(kind==16?2u:1u);
            }
        }
    });
}
void AccumulateQuantisedGroups(const void* descriptor,int width,int applied,int wanted,
    const float* seed,float* output,int count,const unsigned short* selected) {
    if(applied==wanted) return;
    math::WithPrecision([&]<class F> {
        if(wanted>applied&&wanted!=0&&applied!=-1) {
            if(seed!=output) for(int i=0;i<count;++i) {
                const unsigned base=selected[i]*unsigned(width);
                for(int j=0;j<width;++j) Store(output+base+j,Word(seed+base+j));
            }
        } else {
            for(int i=0;i<count;++i) {
                const unsigned base=selected[i]*unsigned(width);
                for(int j=0;j<width;++j) Store(output+base+j,Word(Term(descriptor,base+j)+8));
            }
            applied=0;
        }
        const unsigned kind=Kind(descriptor);
        if(kind!=8&&kind!=16) return;
        const unsigned terms=Terms(descriptor);
        const Byte* packed=Packed(descriptor);
        for(int row=applied;row<wanted;++row) for(int i=0;i<count;++i) {
            const unsigned base=selected[i]*unsigned(width);
            for(int j=0;j<width;++j) {
                const unsigned sample=SampleAt(packed,kind,terms*unsigned(row)+base+unsigned(j));
                const bool floorFirst=kind==16||j<width/4*4;
                AddSample<F>(sample,Term(descriptor,base+unsigned(j)),output+base+j,floorFirst);
            }
        }
    });
}
void BlendQuantisedChannels(const void* descriptor,unsigned first,int total,
    int applied,int wanted,const float* seed,float* output,int width,
    const unsigned short* slots,const volatile float& weight) {
    if(applied==wanted) return;
    math::WithPrecision([&]<class F> {
        const int count=total/width;
        const bool forward=wanted!=0&&applied!=-1&&wanted>applied;
        unsigned term=first;
        for(int i=0;i<count;++i) {
            const unsigned offset=slots[i];
            for(int j=0;j<width;++j,++term)
                Store(output+offset+j,forward?Word(seed+term-first):Word(Term(descriptor,term)+8));
        }
        if(!forward) applied=0;
        const unsigned kind=Kind(descriptor),terms=Terms(descriptor);
        if(kind!=4&&kind!=8&&kind!=16) return;
        const Byte* source=Packed(descriptor)+(kind==4?
            ((terms+1u)>>1)*unsigned(applied):terms*unsigned(applied)*(kind==16?2u:1u));
        bool high=(first&~1u)!=0;
        for(int row=applied;row<wanted;++row) {
            term=0;
            for(int i=0;i<count;++i) {
                const unsigned offset=slots[i];
                for(int j=0;j<width;++j,++term) {
                    unsigned sample;
                    if(kind==16) { sample=Half(source);source+=2; }
                    else if(kind==8) sample=*source++;
                    else {
                        sample=high?*source>>4:*source&15u;
                        if(high) ++source;
                        high=!high;
                    }
                    AddSample<F>(sample,Term(descriptor,first+term),output+offset+j,false,&weight);
                }
            }
            if(kind==4&&high) { ++source;high=false; }
        }
    });
}
void BlendQuantisedGroups(const void* descriptor,int width,int applied,int wanted,
    const float* seed,float* output,int count,const unsigned short* selected,
    const unsigned short* slots,const volatile float& weight) {
    if(applied==wanted) return;
    math::WithPrecision([&]<class F> {
        const bool forward=wanted!=0&&applied!=-1&&wanted>applied;
        for(int i=0;i<count;++i) {
            const unsigned id=selected[i],offset=slots[id];
            for(int j=0;j<width;++j)
                Store(output+offset+j,forward?Word(seed+unsigned(selected[i])*unsigned(width)+j):Word(Term(descriptor,id*unsigned(width)+j)+8));
        }
        if(!forward) applied=0;
        const unsigned kind=Kind(descriptor),terms=Terms(descriptor);
        const Byte* packed=Packed(descriptor);
        if(kind!=8&&kind!=16) return;
        for(int row=applied;row<wanted;++row) for(int i=0;i<count;++i) {
            const unsigned id=selected[i],offset=slots[id];
            for(int j=0;j<width;++j) {
                const unsigned term=id*unsigned(width)+unsigned(j);
                AddSample<F>(SampleAt(packed,kind,terms*unsigned(row)+term),Term(descriptor,term),output+offset+j,false,&weight);
            }
        }
    });
}
} // namespace nfs::anim

namespace nfs::anim {
namespace {
void Scatter(NativeTrackChannel& channel,float* output,bool grouped) {
    const auto* definition=channel.definition;
    const unsigned width=Terms(definition->quantised);
    const auto* slots=definition->slots;
    if(!grouped) for(unsigned i=0;i<width;++i) Store(output+slots[i],Word(channel.values+i));
    else for(unsigned i=0;i<width;i+=4) {
        const unsigned id=slots[i/4];
        const auto* source=channel.values+i;
        for(unsigned k=0;k<4;++k) Store(output+id+k,Word(source+k));
    }
}
float Fraction(unsigned word,int integer) {
    return math::WithPrecision([&]<class F> {
        const float rounded=F32(math::Calculation(integer));
        return F32(math::RoundCalculation<F>(math::Calculation(std::bit_cast<float>(word))-rounded));
    });
}
}
void NativeTrackChannel::EvaluateWords(unsigned timeWord,float* output,bool grouped) {
    const float time=std::bit_cast<float>(timeWord);
    const int frame=math::IntegerConversion::ToInt32FromFloatBits(timeWord);
    auto* data=definition;
    int placed=frame;
    if(frame>=data->count) placed=int(data->count)-1;
    else if(frame<0) placed=0;
    const void* descriptor=data->quantised;
    AccumulateQuantisedRange(descriptor,0,int(Terms(descriptor)),cachedKey,placed,values,values);
    cachedKey=placed;
    data=definition;
    descriptor=data->quantised;
    if(math::Calculation(time)!=math::Calculation(frame)&&frame+1<data->count) {
        const float weight=Fraction(timeWord,frame);
        BlendQuantisedChannels(descriptor,0,int(Terms(descriptor)),frame,frame+1,values,output,grouped?4:1,data->slots,weight);
    } else Scatter(*this,output,grouped);
}
void NativeTrackChannel::BuildSelection(const unsigned* selection,bool grouped) {
    if(selection!=selectionIdentity) { cachedKey=-1; selectionIdentity=selection; }
    const auto* data=definition;
    const unsigned count=Terms(data->quantised);
    const unsigned turns=grouped?(count+3u)/4u:count;
    // Storage is supplied by the actual native owner, never a fake address.
    if(selectionReady) return;
    selectionReady=true;
    for(unsigned i=0;i<turns;++i) {
        const unsigned group=static_cast<unsigned char>(data->slots[i]/12u);
        if((selection[group>>5]&(1u<<(group&31)))!=0) {
            selectedIndices[selectedCount]=static_cast<unsigned short>(i);
            selectedCount=selectedCount+1;
        }
    }
}
void NativeTrackChannel::EvaluateSelected(unsigned timeWord,float* output,
    const unsigned* selection,bool grouped) {
    BuildSelection(selection,grouped);
    const auto* data=definition;
    const unsigned count=data->count;
    const void* descriptor=data->quantised;
    const auto* slots=data->slots;
    const int frame=math::IntegerConversion::ToInt32FromFloatBits(timeWord);
    data=definition;
    int placed=frame;
    if(frame>=data->count) placed=int(data->count)-1;
    else if(frame<0) placed=0;
    const int width=grouped?4:1;
    AccumulateQuantisedGroups(descriptor,width,cachedKey,placed,values,values,selectedCount,selectedIndices);
    cachedKey=placed;
    if(math::Calculation(std::bit_cast<float>(timeWord))!=math::Calculation(frame)&&frame+1<int(count)) {
        const float weight=Fraction(timeWord,frame);
        BlendQuantisedGroups(descriptor,width,frame,frame+1,values,output,selectedCount,selectedIndices,slots,weight);
    } else for(int i=0;i<selectedCount;++i) {
        const unsigned id=selectedIndices[i],offset=slots[id];
        for(int j=0;j<width;++j) Store(output+offset+j,Word(values+id*unsigned(width)+unsigned(j)));
    }
}
void NativeTrackChannel::SampleWords(unsigned timeWord,float* output) {
    if(resetPending) { cachedKey=-1; resetPending=false; }
    EvaluateWords(timeWord,output,false);
}
void NativeTrackChannel::SampleFourWords(unsigned timeWord,float* output) {
    if(resetPending) { cachedKey=-1; resetPending=false; }
    EvaluateWords(timeWord,output,true);
}
void SamplePackedRotation(const NativePackedRotation& clip,void* output,
    const unsigned* selection,bool interpolate,int frame,float blend) {
    math::WithPrecision([&]<class F> {
        auto R=[](math::Calculation value){return math::RoundCalculation<F>(value);};
        const unsigned animated=clip.animated;
        const auto* values=clip.values;
        const auto* names=clip.names;
        const auto* current=values+animated*unsigned(frame)*4u;
        if(interpolate&&frame<int(unsigned(clip.count)-1u)) {
            const auto* next=values+animated*(unsigned(frame)+1u)*4u;
            for(unsigned i=0;i<animated;++i) {
                const unsigned name=names[i];
                if(!Selected(selection,name)) continue;
                unsigned here[4],there[4];
                for(unsigned j=0;j<4;++j) { here[j]=Expand(current[i*4+j]);there[j]=Expand(next[i*4+j]); }
                auto* out=reinterpret_cast<float*>(static_cast<Byte*>(output)+name*48u+16u);
                for(unsigned j=0;j<4;++j) {
                    const math::Calculation a=std::bit_cast<float>(here[j]),b=std::bit_cast<float>(there[j]);
                    out[j]=F32(R(R(R(b-a)*blend)+a));
                }
            }
        } else for(unsigned i=0;i<animated;++i) {
            const unsigned name=names[i];
            if(!Selected(selection,name)) continue;
            auto* out=static_cast<Byte*>(output)+name*48u+16u;
            for(unsigned j=0;j<4;++j) Store(out+j*4u,Expand(current[i*4+j]));
        }
        const unsigned constant=clip.constant;
        const auto* source=clip.values+unsigned(clip.animated)*unsigned(clip.count)*4u;
        names=clip.names+clip.animated;
        for(unsigned i=0;i<constant;++i) {
            const unsigned name=names[i];
            if(!Selected(selection,name)) continue;
            auto* out=static_cast<Byte*>(output)+name*48u+16u;
            for(unsigned j=0;j<4;++j) { Store(out+j*4u,Expand(*source)); ++source; }
        }
    });
}
void NativeRotationChannel::Sample(unsigned timeWord,void* output,const unsigned* selection) {
    math::WithPrecision([&]<class F> {
        auto R=[](math::Calculation value){return math::RoundCalculation<F>(value);};
        if(scaleTime) timeWord=std::bit_cast<unsigned>(F32(math::IntegerFloatProduct<F>(timeScale,std::bit_cast<float>(timeWord))));
        auto* data=clip;
        const int wanted=math::IntegerConversion::ToInt32FromFloatBits(timeWord);
        const auto* times=data->times;
        int index;
        bool interpolate;
        float blend=0;
        const math::Calculation time=std::bit_cast<float>(timeWord);
        if(times==nullptr) {
            index=wanted<0?0:wanted<int(data->count)?wanted:int(data->count)-1;
            interpolate=time!=math::Calculation(wanted);
            blend=F32(R(time-math::Calculation(wanted)));
        } else {
            NativeTrackDefinition definition{nullptr,times,data->count,nullptr};
            // This selector uses the truncated time for its first-key guard.
            index=wanted<int(times[0])?0:FindChannelKey(definition,cachedKey,
                std::bit_cast<unsigned>(F32(math::Calculation(wanted))));
            if(index==0) {
                interpolate=time!=0;
                if(interpolate) blend=F32(R(time/math::Calculation(times[0])));
            } else {
                const math::Calculation lower=times[unsigned(index)-1u];
                interpolate=time!=lower;
                if(interpolate) blend=F32(R(R(time-lower)/R(math::Calculation(times[unsigned(index)])-lower)));
            }
        }
        if(index>=int(unsigned(data->count)-1u)) interpolate=false;
        cachedKey=static_cast<unsigned short>(index);
        SamplePackedRotation(*data,output,selection,interpolate,index,blend);
        if(listener) listener(listenerOwner,timeWord,output,selection,interpolate,index,blend);
    });
}
} // namespace nfs::anim

#include "game/anim/controllers/controller_pose.h"
namespace nfs::math {
void* BlendFourAndNormalize(float, const void*, const void*, void*);
}
namespace nfs::anim {
void NativeTrackChannel::SampleTimed(unsigned timeWord,float* output,
    const unsigned* selection,bool grouped) {
    if(selection) BuildSelection(selection,grouped);
    else if(selectionIdentity) { cachedKey=-1;selectionIdentity=nullptr; }
    const unsigned index=unsigned(FindChannelKey(*definition,cachedKey,timeWord));
    const void* descriptor=definition->quantised;
    if(selection) AccumulateQuantisedGroups(descriptor,grouped?4:1,cachedKey,int(index),values,values,selectedCount,selectedIndices);
    else AccumulateQuantisedRange(descriptor,0,int(Terms(descriptor)),cachedKey,int(index),values,values);
    cachedKey=int(index);
    const auto* data=definition;
    const auto* times=data->times;
    const unsigned count=data->count;
    const auto* slots=data->slots;
    const unsigned width=Terms(data->quantised);
    const unsigned lower=index==0?0u:times[index-1u];
    const float time=std::bit_cast<float>(timeWord);
    bool copy=time==F32(math::Calculation(lower));
    if(!copy&&index==count-1u) copy=math::Calculation(times[count-2u])<math::Calculation(time);
    if(!copy&&index==0) copy=time<0;
    if(copy) {
        if(!selection) Scatter(*this,output,grouped);
        else for(int i=0;i<selectedCount;++i) {
            const unsigned id=selectedIndices[i],offset=slots[id];
            const unsigned span=grouped?4:1;
            for(unsigned j=0;j<span;++j) Store(output+offset+j,Word(values+id*span+j));
        }
        return;
    }
    const float blend=math::WithPrecision([&]<class F> {
        using W=math::Calculation;
        const float low=F32(W(lower));
        const W numerator=math::RoundCalculation<F>(W(time)-low);
        const int span=std::bit_cast<int>(unsigned(times[index])-lower);
        return F32(math::RoundCalculation<F>(numerator/W(span)));
    });
    if(!grouped) {
        if(selection) BlendQuantisedGroups(descriptor,1,int(index),int(index+1u),values,output,selectedCount,selectedIndices,slots,blend);
        else BlendQuantisedChannels(descriptor,0,int(width),int(index),int(index+1u),values,output,1,slots,blend);
    } else {
        const int groups=selection?selectedCount:int((width+3u)/4u);
        for(int i=0;i<groups;++i) {
            const unsigned id=selection?selectedIndices[i]:unsigned(i);
            float endpoint[4];
            AccumulateQuantisedRange(descriptor,id*4u,4,int(index),int(index+1u),values+id*4u,endpoint);
            math::BlendFourAndNormalize(blend,values+id*4u,endpoint,output+slots[id]);
        }
    }
}
namespace {
template<bool Timed,bool Grouped>
void SampleTrack(void* owner,unsigned word,void* output,const unsigned* selection) {
    auto& channel=*static_cast<NativeTrackChannel*>(owner);
    if constexpr(Timed) channel.SampleTimed(word,static_cast<float*>(output),selection,Grouped);
    else if(selection) channel.EvaluateSelected(word,static_cast<float*>(output),selection,Grouped);
    else if constexpr(Grouped) channel.SampleFourWords(word,static_cast<float*>(output));
    else channel.SampleWords(word,static_cast<float*>(output));
}
void SampleRotation(void* owner,unsigned word,void* output,const unsigned* selection) {
    static_cast<NativeRotationChannel*>(owner)->Sample(word,output,selection);
}
}
NativePoseChannel BindTrackPoseChannel(NativeTrackChannel& channel,TrackSamplingMode mode) {
    switch(mode) {
    case TrackSamplingMode::Words:return {&channel,&SampleTrack<false,false>};
    case TrackSamplingMode::FourWords:return {&channel,&SampleTrack<false,true>};
    case TrackSamplingMode::TimedWords:return {&channel,&SampleTrack<true,false>};
    case TrackSamplingMode::TimedFourWords:return {&channel,&SampleTrack<true,true>};
    }
    __builtin_unreachable();
}
NativePoseChannel BindRotationPoseChannel(NativeRotationChannel& channel) {
    return {&channel,&SampleRotation};
}
} // namespace nfs::anim

namespace nfs::anim {
void NativeEventChannel::Evaluate(unsigned whereWord,unsigned markWord,int* cursor,
    float* played,void* first,void* second) {
    const math::Calculation where=std::bit_cast<float>(whereWord);
    const volatile math::Calculation loadedMark=std::bit_cast<float>(markWord);
    const math::Calculation mark=loadedMark;
    const int heldCount=count;
    auto time=[&](int i)->math::Calculation{return records[i].time;};
    if(where<math::Calculation(*played)) {
        int index=*cursor;
        while(index>=0&&!(time(index)<=where)) --index;
        *cursor=index+1;
    }
    {
        int index=*cursor;
        while(index<heldCount&&!(time(index)>where)) ++index;
        *cursor=index;
    }
    if(where==mark) {
        if(*cursor>=heldCount) *cursor=heldCount-1;
        int index=*cursor;
        while(index>=0&&!(mark>time(index))) --index;
        *cursor=index+1;
    } else if(mark<where) {
        const int index=*cursor;
        if(index<heldCount) for(int i=index;i<heldCount;++i)
            fire(owner,markWord,first,second,records+i);
        *cursor=0;
    }
    int index=*cursor;
    while(index<heldCount&&mark>=time(index)) {
        fire(owner,markWord,first,second,records+index);
        ++index;
    }
    *cursor=index<heldCount?index:heldCount-1;
    *played=F32(mark);
}
} // namespace nfs::anim
