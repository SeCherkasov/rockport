#include "game/math/precision_arithmetic.h"
#include "game/world/scenery/native_scenery_sequences.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/car/damage/impact_stimulus_keys.h"
#include "game/message/sequencer/sequencer_timing.h"
#include "game/file/archives/resource_bundle.h"
#include "platform/game_directory.h"
#include "core/hash.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <unordered_map>

namespace nfs::world {
namespace {
using Offset=std::size_t;
constexpr Offset Missing=std::numeric_limits<Offset>::max();
struct Group {
    struct Leaf { Offset payload; unsigned size; };
    std::vector<unsigned char> bytes;
    std::unordered_map<unsigned,Leaf> leaves;
    bool Range(Offset p,Offset n) const { return p<=bytes.size() && n<=bytes.size()-p; }
    unsigned Word(Offset p) const {
        unsigned value=0;
        if(Range(p,4))std::memcpy(&value,bytes.data()+p,4);
        return value;
    }
    Offset Ref(unsigned key) const {
        const auto it=leaves.find(key);
        return it==leaves.end()?Missing:it->second.payload;
    }
    Offset RefAt(Offset p) const { return Ref(Word(p)); }
    std::string Text(Offset p) const {
        if(!Range(p,1))return {};
        const auto end=std::find(bytes.begin()+p,bytes.end(),0);
        return end==bytes.end()?std::string{}:std::string(bytes.begin()+p,end);
    }
    // 648210 -> PackedGroupRelocation -> 5D0DF0. Keep DWORD references as
    // resource keys and resolve them through this group's leaf directory.
    bool Read(std::span<const unsigned char> source,std::string& error) {
        bytes.assign(source.begin(),source.end());
        if(!Range(0,16) || !(Word(4)&2u)) { error="invalid sequence group";return false; }
        const auto children=Word(4)>>5;
        const auto count=Word(8);
        const Offset records=Offset(Word(12))*16;
        if(!Range(records,(Offset(children)+count)*16)) {error="truncated sequence directory";return false;}
        for(unsigned i=0;i<count;++i) {
            const Offset row=records+(Offset(children)+i)*16;
            const auto flags=Word(row+4);
            if(!(flags&2u)) {error="unrelocatable sequence leaf";return false;}
            const Offset payload=row+Word(row+12);
            const auto size=flags>>8;
            if(!Range(payload,size)) {error="truncated sequence leaf";return false;}
            leaves.emplace(Word(row),Leaf{payload,size});
        }
        return true;
    }
    Offset State(Offset definition,unsigned key) const {
        const auto count=Word(definition+8);
        if(!Range(definition+12,Offset(count)*8))return Missing;
        const auto first=definition+12;
        for(unsigned i=0;i<count;++i) {
            if(Word(first+i*4)==key)return RefAt(first+(Offset(count)+i)*4);
        }
        return Missing;
    }
    Offset Enter(Offset definition,unsigned key) const {
        const auto found=State(definition,key);
        return found!=Missing?found:State(definition,Word(definition+4));
    }
    // Only the proven, direct state-key path of FillSlots6341F0. Expression
    // builders and timed event delivery belong to the general sequencer.
    bool Pair(Offset holder,unsigned key,unsigned& next,Offset& span) const {
        if(!Range(holder,8) || Word(holder+4)!=0)return false;
        const auto count=Word(holder);
        if(!Range(holder+8,Offset(count)*12))return false;
        for(unsigned i=0;i<count;++i)if(Word(holder+8+i*4)==key) {
            const auto pair=holder+8+(Offset(count)+i*2)*4;
            next=Word(pair);span=RefAt(pair+4);return span!=Missing;
        }
        return false;
    }
    bool Events(Offset list,std::uintptr_t owner,float time,
                std::vector<NativeScenerySequences::Event>& out,std::string& error) const {
        if(!Range(list,16) || !Range(list+16,Offset(Word(list))*16)) {
            error="truncated sequence event list";
            return false;
        }
        // EventListTraversal633F40 preserves descriptor order. Only the owners
        // connected to native scenery are emitted in this bounded path.
        for(unsigned i=0;i<Word(list);++i) {
            const auto descriptor=list+16+Offset(i)*16;
            const auto kind=Word(descriptor);
            unsigned expected=0;
            switch(kind) {
            case 0x3338efb8u: // EStopObjectEffect
            case 0xc7389f39u:expected=16;break; // EStopObjectEffects
            case 0xc1af4fddu:expected=32;break; // EPlayObjectEffect62F610
            case 0x31bbbae2u:expected=48;break; // ESpawnExplosion6318C0
            case 0x2554c48au:expected=48;break; // ESpawnFragment631A50
            case 0x762442f3u:expected=32;break; // EProcessAreaStimulus62FB90
            case 0x8e60a642u:expected=16;break; // EWakeObject632270
            case 0x0713d2fau:expected=16;break; // EHideObject62CF20
            case 0xdda7829bu:expected=16;break; // EBreakerStopCops62AF90
            case 0x7df7f613u:expected=16;break; // ETriggerMomentNIS632080
            case 0xf07a31acu:expected=16;break; // EMomentStrm62D8A0
            case 0x66666dc8u:expected=32;break; // EPlayRaceNIS641520
            default:continue;
            }
            const auto payload=descriptor+Word(descriptor+8);
            if(Word(descriptor+4)!=expected || !Range(payload,expected) || Word(payload)!=kind) {
                error="invalid authored scenery event payload";
                return false;
            }
            auto& event=out.emplace_back();
            event.owner=owner;
            event.time=time;
            event.bytes=expected;
            std::memcpy(event.words.data(),bytes.data()+payload,expected);
            if(kind==0xc1af4fddu)event.text[0]=Text(Ref(event.words[1]));
            if(kind==0xf07a31acu)event.text[0]=Text(Ref(event.words[1]));
            if(kind==0x66666dc8u) {
                constexpr unsigned fields[]{2,3,6,7};
                for(unsigned n=0;n<4;++n)event.text[n]=Text(Ref(event.words[fields[n]]));
            }
        }
        return true;
    }
    bool PublishStart(Offset span,std::uintptr_t owner,float time,
                      std::vector<NativeScenerySequences::Event>& out,std::string& error) const {
        if(!Range(span,16)) {
            error="invalid sequence span";
            return false;
        }
        const auto count=Word(span+4),timed=Word(span+8);
        if(!Range(span+16,(Offset(count)*2+Offset(timed)*2)*4)) {
            error="truncated sequence span";
            return false;
        }
        for(unsigned i=0;i<count;++i)if(Word(span+16+i*4)==nfs::HashString("start")) {
            const auto list=RefAt(span+16+(Offset(count)+timed+i)*4);
            if(!Events(list,owner,time,out,error))return false;
        }
        return true;
    }
    struct PlaybackSpan {
        message::TimedSpan view{};
        std::vector<float> times;
        std::vector<void*> lists;
    };
    mutable std::unordered_map<Offset,std::unique_ptr<PlaybackSpan>> playbackSpans;
    message::TimedSpan* Playback(Offset span,std::string& error) const {
        if(const auto found=playbackSpans.find(span);found!=playbackSpans.end())
            return &found->second->view;
        if(!Range(span,16)) {
            error="invalid timed scenery span";
            return nullptr;
        }
        const auto named=Word(span+4),timed=Word(span+8);
        if(!Range(span+16,(Offset(named)*2+Offset(timed)*2)*4)) {
            error="truncated timed scenery span";
            return nullptr;
        }
        auto made=std::make_unique<PlaybackSpan>();
        for(unsigned i=0;i<timed;++i) {
            made->times.push_back(std::bit_cast<float>(Word(span+16+(Offset(named)+i)*4)));
            const auto list=RefAt(span+16+(Offset(named)*2+timed+i)*4);
            if(!Range(list,16)) {
                error="missing timed scenery event list";
                return nullptr;
            }
            made->lists.push_back(const_cast<unsigned char*>(bytes.data()+list));
        }
        made->view={made->times.data(),made->lists.data(),timed,std::bit_cast<float>(Word(span+12))};
        auto* result=&made->view;
        playbackSpans.emplace(span,std::move(made));
        return result;
    }

};
struct Resource { unsigned group;Offset definition; };
struct SystemState {
    unsigned state=0,next=0,group=0;
    bool active=false;
    message::SequencerPlayback playback{-1.f,-1.f,1.f,-1.f,nullptr};
};
struct Owner { unsigned collection=0;std::unordered_map<unsigned,SystemState> systems; };
}
struct NativeScenerySequences::State {
    attrib::NativeAttributeAccess attributes;
    std::vector<Group> groups;
    std::unordered_map<unsigned,Resource> resources;
    std::unordered_map<std::uintptr_t,Owner> owners;
    std::vector<std::pair<std::uintptr_t,unsigned>> active;
    bool FindSystem(unsigned collectionKey,unsigned systemKey,unsigned& groupIndex,Offset& definition) const {
        const auto& image=attributes.image;
        const auto* collection=image.Find(nfs::HashString("smackable"),collectionKey);
        if(!collection || !image.Range(collection->base,12))return false;
        const auto resource=resources.find(image.Word(collection->base+8));
        if(resource==resources.end())return false;
        groupIndex=resource->second.group;
        const auto& group=groups[groupIndex];
        const auto root=resource->second.definition;
        const auto count=group.Word(root+4);
        if(!group.Range(root+8,Offset(count)*8))return false;
        for(unsigned i=0;i<count;++i)if(group.Word(root+8+i*4)==systemKey) {
            definition=group.RefAt(root+8+(Offset(count)+i)*4);
            return group.Range(definition,12);
        }
        return false;
    }
    bool AdvanceSystem(std::uintptr_t ownerKey,SystemState& system,float time,
                       std::vector<Event>& out,std::string& error) {
        if(!system.active)return true;
        struct Delivery final:message::SequencerDelivery {
            const Group& group;
            std::uintptr_t owner;
            float time;
            SystemState& system;
            std::vector<Event>& out;
            std::string& error;
            bool okay=true;
            Delivery(const Group& g,std::uintptr_t o,float t,SystemState& s,
                     std::vector<Event>& events,std::string& e):
                group(g),owner(o),time(t),system(s),out(events),error(e) {}
            bool Accept(message::SequencerPlayback&) override {return true;}
            void Fire(void* list) override {
                if(!okay)return;
                const auto offset=static_cast<unsigned char*>(list)-group.bytes.data();
                okay=group.Events(Offset(offset),owner,time,out,error);
            }
            bool Terminate(message::SequencerPlayback&,unsigned,unsigned) override {
                system.state=system.next;
                system.active=false;
                return true;
            }
            bool Resumed(message::SequencerPlayback&,unsigned) override {return false;}
        } delivery(groups[system.group],ownerKey,time,system,out,error);
        // Use the existing 644520/644350 kernel, including the open-left,
        // closed-right interval and binary32 stores of playback progress.
        message::AdvanceSequencer(system.playback,0,std::bit_cast<unsigned>(time),delivery);
        return delivery.okay;
    }

    bool Register(std::span<const unsigned char> bytes,std::string& error) {
        Offset position=0;
        while(position<bytes.size()) {
            if(bytes.size()-position<8) {error="truncated scenery sequence chunk";return false;}
            unsigned kind,length;
            std::memcpy(&kind,bytes.data()+position,4);
            std::memcpy(&length,bytes.data()+position+4,4);
            if(length>bytes.size()-position-8) {error="truncated scenery sequence bundle";return false;}
            if(kind==0x8003b810u) {
                if(!Register(bytes.subspan(position+8,length),error))return false;
            } else if(kind==0x0003b811u) {
                // The group header is aligned after the original bChunk, with
                // its UGroup immediately after the 16-byte load header (648210).
                const auto node=((position+0x17)&~Offset(15))+16;
                if(node>position+8+length) {error="truncated aligned sequence group";return false;}
                Group group;
                if(!group.Read(bytes.subspan(node,position+8+length-node),error))return false;
                const auto index=static_cast<unsigned>(groups.size());
                // File648190 enumerates eE leaves, resolving name and systems
                // through 5D0DF0; no process pointers are retained here.
                for(const auto& [key,leaf]:group.leaves)if((key&0xffff0000u)==0x65450000u) {
                    if(leaf.size<8) {error="truncated sequence resource";return false;}
                    const auto name=group.Text(group.RefAt(leaf.payload));
                    if(name.empty()) {error="missing sequence resource name";return false;}
                    resources[nfs::HashString(name.c_str())]={index,leaf.payload};
                }
                groups.push_back(std::move(group));
            }
            position+=8+length;
        }
        return true;
    }
};
NativeScenerySequences::NativeScenerySequences():state_(std::make_unique<State>()) {}
NativeScenerySequences::~NativeScenerySequences()=default;
void NativeScenerySequences::Forget(std::uintptr_t owner) {state_->owners.erase(owner);}
bool NativeScenerySequences::Init(const std::filesystem::path& root,std::string& error) {
    auto next=std::make_unique<State>();
    if(!next->attributes.image.Load(root/"GLOBAL/attributes.bin","db",error))return false;
    std::ifstream manifest(platform::BundledAssetPath("manifests/race-world.txt"));
    if(!manifest) {error="cannot open scenery sequence track manifest";return false;}
    std::string line;unsigned tracks=0;
    while(std::getline(manifest,line)) {
        const auto first=line.find_first_not_of(" \t\r");
        if(first==std::string::npos || line[first]=='#')continue;
        const auto split=line.find_first_of(" \t",first);
        if(split==std::string::npos || line.substr(first,split-first)!="track")continue;
        const auto path=line.find_first_not_of(" \t",split);
        if(path==std::string::npos) {error="empty scenery sequence track path";return false;}
        auto relative=line.substr(path,line.find_last_not_of(" \t\r")-path+1);
        std::replace(relative.begin(),relative.end(),'\\','/');
        file::ResourceBundle bundle;
        if(!bundle.Read(root/relative,error) || !next->Register(bundle.Bytes(),error))return false;
        ++tracks;
    }
    if(!manifest.eof() || !tracks) {error="invalid scenery sequence track manifest";return false;}
    state_=std::move(next);error.clear();return true;
}
bool NativeScenerySequences::OnImpact(std::uintptr_t ownerKey,unsigned collectionKey,
    unsigned systemKey,float normalizedStrength,float time,std::vector<Event>& out,std::string& error) {
    // SendImpactStimuli669D70 retains its ordered, inclusive impact ladder.
    const float level=normalizedStrength<1.f?std::max(normalizedStrength,0.f):1.f;
    const auto count=math::WithPrecision([&]<class Real> {
        return static_cast<unsigned>(Real(level)*Real(6))+1;
    });
    return ProcessStimuli(ownerKey,collectionKey,systemKey,
        std::span(car::detail::impactStimulusKeys).first(count),time,out,error);
}
bool NativeScenerySequences::OnStimulus(std::uintptr_t ownerKey,unsigned collectionKey,unsigned stimulus,
    float time,std::vector<Event>& out,std::string& error) {
    error.clear();
    const auto& image=state_->attributes.image;
    const auto* collection=image.Find(nfs::HashString("smackable"),collectionKey);
    if(!collection || !image.Range(collection->base,12))return true;
    const auto resource=state_->resources.find(image.Word(collection->base+8));
    if(resource==state_->resources.end())return true;
    const auto& group=state_->groups[resource->second.group];
    const auto root=resource->second.definition;
    const auto count=group.Word(root+4);
    if(!group.Range(root+8,Offset(count)*8)){error="truncated direct-stimulus sequence systems";return false;}
    // EventSequencer::Offer (sink slot34) accepts a direct stimulus, rather
    // than SendImpactStimuli's severity ladder or a particular system key.

    for(unsigned i=0;i<count;++i)
        if(!ProcessStimuli(ownerKey,collectionKey,group.Word(root+8+i*4),
                {&stimulus,1},time,out,error))return false;
    return true;
}
bool NativeScenerySequences::OnDetach(std::uintptr_t owner,unsigned collection,float time,std::vector<Event>& out,std::string& error) {
    return OnStimulus(owner,collection,0xc91b90d9u,time,out,error);
}
bool NativeScenerySequences::HasSystem(unsigned collectionKey,unsigned systemKey) const {
    unsigned group=0;
    Offset definition=Missing;
    return state_->FindSystem(collectionKey,systemKey,group,definition);
}
bool NativeScenerySequences::Offer(std::uintptr_t owner,unsigned collectionKey,unsigned systemKey,
                                  unsigned stimulus,float time,std::vector<Event>& out,std::string& error) {
    return ProcessStimuli(owner,collectionKey,systemKey,{&stimulus,1},time,out,error);
}
bool NativeScenerySequences::Advance(float time,std::vector<Event>& out,std::string& error) {
    error.clear();
    for(const auto& [ownerKey,systemKey]:state_->active) {
        const auto owner=state_->owners.find(ownerKey);
        if(owner==state_->owners.end())continue;
        const auto system=owner->second.systems.find(systemKey);
        if(system!=owner->second.systems.end() &&
           !state_->AdvanceSystem(ownerKey,system->second,time,out,error))return false;
    }
    std::erase_if(state_->active,[&](const auto& key) {
        const auto owner=state_->owners.find(key.first);
        if(owner==state_->owners.end())return true;
        const auto system=owner->second.systems.find(key.second);
        return system==owner->second.systems.end() || !system->second.active;
    });
    return true;
}
bool NativeScenerySequences::ProcessStimuli(std::uintptr_t ownerKey,unsigned collectionKey,
    unsigned systemKey,std::span<const unsigned> stimuli,float time,std::vector<Event>& out,std::string& error) {
    error.clear();
    unsigned groupIndex=0;
    Offset definition=Missing;
    if(!state_->FindSystem(collectionKey,systemKey,groupIndex,definition))return true;
    const auto& group=state_->groups[groupIndex];
    auto& owner=state_->owners[ownerKey];
    if(owner.collection!=collectionKey) {
        owner=Owner{};
        owner.collection=collectionKey;
    }
    auto [it,inserted]=owner.systems.try_emplace(systemKey);
    auto& system=it->second;
    if(inserted)system.state=group.Word(definition);
    if(!state_->AdvanceSystem(ownerKey,system,time,out,error))return false;
    for(const unsigned stimulus:stimuli) {
        if(system.active)continue;
        const auto holder=group.Enter(definition,system.state);
        unsigned nextState=0;
        Offset span=Missing;
        if(!group.Pair(holder,stimulus,nextState,span))continue;
        // Keep the existing direct-state/absorbing-state boundary.
        // These direct resources need timed lists, but no expression interpreter.
        const auto nextHolder=group.Enter(definition,nextState);
        if(!group.Range(nextHolder,8) || group.Word(nextHolder)!=0 || group.Word(nextHolder+4)!=0)
            continue;
        auto* playback=group.Playback(span,error);
        if(!playback)return false;
        if(!group.PublishStart(span,ownerKey,time,out,error))return false;
        system.next=nextState;
        system.group=groupIndex;
        system.active=true;
        // Start644180 sets both cells to -1 before publishing start and the
        // first update. Thus an authored timed0 list is delivered immediately.
        system.playback={-1.f,-1.f,1.f,-1.f,playback};
        state_->active.emplace_back(ownerKey,systemKey);
        if(!state_->AdvanceSystem(ownerKey,system,time,out,error))return false;
    }
    return true;
}
} // namespace nfs::world
