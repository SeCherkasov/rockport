#include "game/anim/banks/native_animation_bank.h"
#include "game/anim/channels/channel_numeric.h"
#include "game/anim/blending/value_sampler.h"
#include "game/string/string.h"
#include <algorithm>
#include <bit>
#include <cstring>
#include <map>
#include <string_view>

namespace nfs::anim {
namespace {
using Bytes = std::span<const std::uint8_t>;
bool Range(Bytes b,std::size_t p,std::size_t n) { return p<=b.size()&&n<=b.size()-p; }
unsigned Word(Bytes b,std::size_t p) { unsigned v;std::memcpy(&v,b.data()+p,4);return v; }
unsigned Half(Bytes b,std::size_t p) { unsigned short v;std::memcpy(&v,b.data()+p,2);return v; }
bool Fail(std::string& e,const char* s) {e=s;return false;}
struct Section { unsigned kind,offset,size,link,info,stride; };
struct Child {
    NativeTrackDefinition definition{};
    NativeTrackChannel sampler{};
    std::vector<float> values;
    std::vector<unsigned short> slots;
    bool grouped{};
    unsigned kind{};
    ValueClipView valueClip{};
    DeltaValueSampler valueSampler{};
    std::vector<std::unique_ptr<unsigned char[]>> scratch;
    SamplerAllocator allocator{this, [](void* owner, std::size_t bytes) -> void* {
        auto& child = *static_cast<Child*>(owner);
        child.scratch.push_back(std::make_unique<unsigned char[]>(bytes));
        return child.scratch.back().get();
    }};
};
struct Channel { std::vector<std::unique_ptr<Child>> children; unsigned poseWords = 0; };
}
struct AnimationImage {
    std::vector<Section> sections;
    std::vector<std::uint8_t> image;
    std::map<unsigned,unsigned> pointers;
    bool Load(Bytes elf, std::string& error);
    unsigned Symbol(std::string_view prefix, std::string* suffix, std::string& error) const;
    bool Pointer(unsigned site,unsigned& out,std::string& error) const {
        const auto i=pointers.find(site);
        if(i==pointers.end())return Fail(error,"animation bank reference has no ELF relocation");
        out=i->second;return true;
    }
};
struct NativeAnimationBank::State : AnimationImage {
    std::vector<NativeAnimationChannelInfo> info;
    std::vector<Channel> channels;
};
bool AnimationImage::Load(Bytes elf, std::string& error) {
    auto* next = this; next->image.assign(elf.begin(),elf.end());
    Bytes b=next->image;
    if(!Range(b,0,52)||std::memcmp(b.data(),"\177ELF\1\1\1",7)||Half(b,16)!=1||Half(b,18)!=8||Half(b,46)!=40)
        return Fail(error,"unsupported animation bank ELF header");
    const unsigned sectionBase=Word(b,32),sectionCount=Half(b,48);
    if(!sectionCount||!Range(b,sectionBase,std::size_t(sectionCount)*40))return Fail(error,"invalid animation ELF sections");
    sections.clear();
    for(unsigned i=0;i<sectionCount;++i){const auto p=sectionBase+std::size_t(i)*40;
        Section s{Word(b,p+4),Word(b,p+16),Word(b,p+20),Word(b,p+24),Word(b,p+28),Word(b,p+36)};
        if(!Range(b,s.offset,s.size))return Fail(error,"animation ELF section outside image");
        if(Word(b,p+8)&4)return Fail(error,"executable animation ELF section is unsupported");
        sections.push_back(s);
    }
    // DynamicAnimationLoader::ResolveImports: this data-only path needs only
    // R_MIPS_32. A native target offset replaces the original base+addend.
    for(const auto& s:sections)if(s.kind==9){
        if(s.link>=sections.size()||s.info>=sections.size()||s.size%8)return Fail(error,"invalid animation ELF relocations");
        const auto& symbols=sections[s.link];const auto& target=sections[s.info];
        if(symbols.kind!=2||symbols.stride!=16)return Fail(error,"invalid animation ELF relocation symbols");
        for(unsigned j=0;j<s.size;j+=8){const auto p=s.offset+j,where=Word(b,p),encoded=Word(b,p+4),symbol=encoded>>8;
            if((encoded&255)!=2||where>target.size||target.size-where<4||std::size_t(symbol)*16+16>symbols.size)
                return Fail(error,"unsupported animation ELF relocation");
            const auto sym=symbols.offset+symbol*16,sec=Half(b,sym+14);
            if(!sec||sec>=sections.size())return Fail(error,"external animation ELF symbol is unsupported");
            const std::uint64_t value=std::uint64_t(Word(b,target.offset+where))+Word(b,sym+4);
            if(value>sections[sec].size)return Fail(error,"animation ELF relocation target outside section");
            next->pointers.emplace(target.offset+where,sections[sec].offset+unsigned(value));
        }
    }
    return true;
}
unsigned AnimationImage::Symbol(std::string_view prefix, std::string* suffix, std::string& error) const {
    Bytes b=image;
    unsigned found=0;
    for(const auto& s:sections)if(s.kind==2){
        if(s.stride!=16||s.size%16||s.link>=sections.size())return Fail(error,"invalid animation ELF symbol table");
        const auto& names=sections[s.link];
        for(unsigned j=0;j<s.size;j+=16){const auto p=s.offset+j,name=Word(b,p),sec=Half(b,p+14);
            if(name>=names.size)return Fail(error,"invalid animation ELF symbol name");
            const char* text=reinterpret_cast<const char*>(b.data()+names.offset+name);
            const void* end=std::memchr(text,0,names.size-name);if(!end)return Fail(error,"unterminated animation ELF symbol name");
            if(std::string_view(text).starts_with(prefix)){
                if(!sec||sec>=sections.size()||Word(b,p+4)>sections[sec].size)return Fail(error,"invalid animation bank symbol");
                found=sections[sec].offset+Word(b,p+4);
                if (suffix) *suffix = std::string_view(text).substr(prefix.size());
            }
        }
    }
    return found;
}
bool NativeAnimationSkeleton::Load(Bytes elf, std::string& error) {
    AnimationImage image;
    if (!image.Load(elf, error)) return false;
    std::string name;
    const unsigned skeleton = image.Symbol("__Skeleton:::", &name, error);
    Bytes bytes = image.image;
    if (!skeleton || !Range(bytes, skeleton, 16)) return Fail(error, "missing animation skeleton symbol");
    const unsigned bones = Word(bytes, skeleton + 8);
    if (!bones || !Range(bytes, skeleton + 16, std::size_t(bones) * 0x70))
        return Fail(error, "invalid animation skeleton records");
    for (unsigned index = 0; index < bones; ++index) {
        const int parent = std::bit_cast<int>(Word(bytes, skeleton + 16 + index * 0x70 + 12));
        if (parent >= int(index)) return Fail(error, "animation skeleton parent is not preceding");
    }
    NativeAnimationSkeleton next;
    next.key = str::Hash(name.c_str());
    next.count = bones;
    next.records.assign(bytes.begin() + skeleton + 16, bytes.begin() + skeleton + 16 + bones * 0x70);
    if (image.pointers.contains(skeleton + 12)) {
        unsigned side;
        if (!image.Pointer(skeleton + 12, side, error) || !Range(bytes, side, bones * 4)) return false;
        next.scales.resize(bones);
        std::memcpy(next.scales.data(), bytes.data() + side, bones * 4);
    }
    *this = std::move(next);
    return true;
}
NativeAnimationBank::NativeAnimationBank()=default;
NativeAnimationBank::~NativeAnimationBank()=default;
NativeAnimationBank::NativeAnimationBank(NativeAnimationBank&&) noexcept=default;
NativeAnimationBank& NativeAnimationBank::operator=(NativeAnimationBank&&) noexcept=default;
std::span<const NativeAnimationChannelInfo> NativeAnimationBank::Channels() const {
    return state_?std::span<const NativeAnimationChannelInfo>(state_->info):std::span<const NativeAnimationChannelInfo>{};
}
bool NativeAnimationBank::Load(Bytes elf,std::string& error) {
    auto next=std::make_unique<State>();
    if (!next->Load(elf, error)) return false;
    Bytes b=next->image;
    const unsigned bank = next->Symbol("__AnimationBank:::bank", nullptr, error);
    if(!bank||!Range(b,bank,28))return Fail(error,"missing animation bank symbol");
    const unsigned count=Word(b,bank+4);unsigned records,names;
    if(!next->Pointer(bank+16,records,error)||!next->Pointer(bank+20,names,error))return false;
    if(!Range(b,records,std::size_t(count)*4)||!Range(b,names,std::size_t(count)*4))return Fail(error,"invalid animation bank tables");
    for(unsigned i=0;i<count;++i){unsigned record,name;
        if(!next->Pointer(records+i*4,record,error)||!next->Pointer(names+i*4,name,error))return false;
        if(!Range(b,record,12)||!Range(b,name,1))return Fail(error,"invalid animation bank channel");
        const auto end=std::find(b.begin()+name,b.end(),0);if(end==b.end())return Fail(error,"unterminated animation channel name");
        NativeAnimationChannelInfo info{std::string(b.begin()+name,end),0,Half(b,record+10)};info.key=str::Hash(info.name.c_str());
        // EndingNis03 uses a ChildChannelGroup (48F3F0), whose children are
        // sampled in reverse order with the unchanged incoming frame.
        const unsigned children=Half(b,record+8);
        if(Half(b,record)!=15||!children||!Range(b,record+12,std::size_t(children)*4))return Fail(error,"unsupported animation channel group");
        Channel channel;
        for(unsigned j=0;j<children;++j){unsigned child,quantised;
            if(!next->Pointer(record+12+j*4,child,error)||!Range(b,child,10))return false;
            const unsigned kind=Half(b,child),frames=Half(b,child+8);
            if (kind == 20 || kind == 21) {
                if (!Range(b, child, 20)) return Fail(error, "truncated delta value channel");
                const unsigned components = kind == 20 ? 3u : 1u;
                const unsigned keys = Half(b, child + 12);
                const unsigned count = Half(b, child + 14);
                const unsigned shift = b[child + 16];
                const unsigned trailing = b[child + 17];
                if (!keys || shift >= 16) return Fail(error, "invalid delta value keys");
                const std::size_t stride = ((std::size_t(1u << shift) + 1) * count * components + 1) & ~std::size_t(1);
                std::size_t constants = child + 20 + std::size_t(count) * components * 12 + stride * (keys >> shift);
                const unsigned remainder = keys & ((1u << shift) - 1);
                if (remainder) constants = (constants + std::size_t(remainder + 1) * count * components + 1) & ~std::size_t(1);
                if (!count) constants = (constants + 1) & ~std::size_t(1);
                const std::size_t values = (constants + trailing * 2 + 3) & ~std::size_t(3);
                if (!Range(b, constants, trailing * 2) || !Range(b, values, trailing * components * 4))
                    return Fail(error, "truncated delta value payload");
                unsigned ids = 0, times = 0;
                if (count && (!next->Pointer(child + 4, ids, error) || !Range(b, ids, count * 2))) return false;
                if (next->pointers.contains(child + 8) &&
                    (!next->Pointer(child + 8, times, error) || !Range(b, times, keys * 2))) return false;
                auto c = std::make_unique<Child>();
                c->kind = kind;
                c->valueClip = {b.data() + child,
                    reinterpret_cast<unsigned short*>(next->image.data() + ids),
                    times ? reinterpret_cast<unsigned short*>(next->image.data() + times) : nullptr,
                    next->image.data() + child + 20};
                c->valueSampler.clip = &c->valueClip;
                c->valueSampler.allocator = &c->allocator;
                for (unsigned index = 0; index < count; ++index)
                    channel.poseWords = std::max(channel.poseWords, Half(b, ids + index * 2) + components);
                for (unsigned index = 0; index < trailing; ++index)
                    channel.poseWords = std::max(channel.poseWords, Half(b, constants + index * 2) + components);
                channel.children.push_back(std::move(c));
                continue;
            }

            if((kind!=10&&kind!=11)||!frames||!next->Pointer(child+4,quantised,error)||!Range(b,quantised,4))return Fail(error,("unsupported animation group child kind="+std::to_string(kind)+" frames="+std::to_string(frames)+" channel="+info.name).c_str());
            const unsigned terms=Half(b,quantised),packing=b[quantised+2],width=kind==11?4:1;
            const std::size_t stride=packing==4?(terms+1u)/2:std::size_t(terms)*(packing/8);
            if(!terms||terms%width||(packing!=4&&packing!=8&&packing!=16)||
               !Range(b,quantised,4+std::size_t(terms)*12+stride*frames)||!Range(b,child+10,std::size_t(terms/width)*2))
                return Fail(error,"invalid quantised animation channel");
            auto c=std::make_unique<Child>();c->grouped=kind==11;c->values.resize(terms);
            for(unsigned k=0;k<terms/width;++k){unsigned slot=Half(b,child+10+k*2);channel.poseWords = std::max(channel.poseWords, slot + width);c->slots.push_back(static_cast<unsigned short>(slot));}
            c->definition.quantised=b.data()+quantised;c->definition.count=static_cast<unsigned short>(frames);c->definition.slots=c->slots.data();
            c->sampler.definition=&c->definition;c->sampler.values=c->values.data();
            channel.children.push_back(std::move(c));
        }
        next->info.push_back(std::move(info));next->channels.push_back(std::move(channel));
    }
    state_=std::move(next);return true;
}
unsigned NativeAnimationBank::PoseWords(std::uint32_t key) const {
    if (state_) {
        for (std::size_t i = 0; i < state_->info.size(); ++i) {
            if (state_->info[i].key == key) {
                return state_->channels[i].poseWords;
            }
        }
    }
    return 0;
}
bool NativeAnimationBank::Sample(std::uint32_t key,float frame,std::span<float> pose,std::string& error) {

    if(!state_)return Fail(error,"animation bank is absent");
    for(std::size_t i=0;i<state_->info.size();++i)if(state_->info[i].key==key){
        if(pose.size()<state_->channels[i].poseWords)return Fail(error,"animation channel exceeds supplied pose");
        auto& children=state_->channels[i].children;
        for(auto c=children.rbegin();c!=children.rend();++c){
            if ((*c)->kind == 20) SampleDeltaTriple((*c)->valueSampler, std::bit_cast<unsigned>(frame), pose.data());
            else if ((*c)->kind == 21) SampleDeltaValue((*c)->valueSampler, frame, pose.data());
            else if((*c)->grouped)(*c)->sampler.SampleFourWords(std::bit_cast<unsigned>(frame),pose.data());
            else (*c)->sampler.SampleWords(std::bit_cast<unsigned>(frame),pose.data());
        }
        return true;
    }
    return Fail(error,"animation channel is absent from bank");
}
}
