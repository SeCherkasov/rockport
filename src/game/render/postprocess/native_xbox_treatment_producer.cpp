#include "game/render/postprocess/native_xbox_treatment_producer.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/attrib/render/visual_look_numeric.h"
#include "game/render/lighting/xbox360_environment_format.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <vector>
namespace nfs::render {
namespace {
using Access=attrib::NativeAttributeAccess;
namespace format=xbox360_environment;
struct Record {
    std::array<float,56> raw{};
    std::array<bool,56> filled{};
    std::map<unsigned,std::vector<float>> keyed;
};
template<unsigned N,unsigned F>
bool BindRecord(Record& out,const Access& access,const Access::Collection& collection,
                const format::PresetRecord<N>& overlay,const format::PresetField(&fields)[F],std::string&error){
    const auto type=std::find_if(access.image.classes.begin(),access.image.classes.end(),[&](const auto&t){return t.key==collection.owner;});
    if(type==access.image.classes.end()){error="visual-treatment class schema is missing";return false;}
    const unsigned count=access.image.Word(type->header+8)&0xffffu;
    if(!access.image.Range(type->fields,std::size_t(count)*16)){error="invalid visual-treatment class fields";return false;}
    for(unsigned i=0;i<F;++i){const auto&field=fields[i];const auto baseline=access.Value(collection,field.key);
        const bool overridden=(overlay.fieldMask&(1u<<i))!=0;
        // A sparse console override can omit additions unused by this role.
        // Required inline ranges and the targets' keyed input are checked below.
        if(!overridden&&!access.image.Range(baseline,field.count*4))continue;
        auto&values=out.keyed[field.key];values.resize(field.count);
        if(overridden)std::copy_n(overlay.values.data()+field.valueIndex,field.count,values.data());
        else std::memcpy(values.data(),access.image.bytes.data()+baseline,field.count*4);
        if(std::any_of(values.begin(),values.end(),[](float v){return !std::isfinite(v);})){error="nonfinite visual-treatment field";return false;}
        bool found=false;
        for(unsigned j=0;j<count;++j){const auto p=type->fields+j*16;if(access.image.Word(p)!=field.key)continue;
            const unsigned flags=access.image.bytes[p+14],packed=access.image.Word(p+8),offset=packed&0xffffu,size=packed>>16;
            if((flags&1u)||size!=field.count*4){error="visual-treatment field schema differs from its binding";return false;}
            if((flags&0xau)==2u){if(offset%4||offset+size>sizeof(out.raw)){error="visual-treatment inline field exceeds producer storage";return false;}
                std::copy(values.begin(),values.end(),out.raw.begin()+offset/4);std::fill_n(out.filled.begin()+offset/4,field.count,true);}
            found=true;break;
        }
        // Console-only keyed additions (radialblur_*) have no PC raw slot.
        // Their real values come from the supplied, masked XEP4 record.
        if(!found&&!overridden){error="visual-treatment field has no class descriptor";return false;}
    }
    return true;
}
bool Covers(const Record&r,unsigned offset,unsigned words){return offset%4==0&&offset/4+words<=r.filled.size()&&std::all_of(r.filled.begin()+offset/4,r.filled.begin()+offset/4+words,[](bool v){return v;});}
}
struct NativeVisualTreatmentProducer::State {
    bool consoleColourCurve=true;
    std::array<Record,9> records;
    std::array<attrib::VisualLookEffect,4> effects{};
    std::array<attrib::VisualLookTarget,2> targets{};
    attrib::VisualTreatment treatment{};
    State(){treatment.stepped=-1;treatment.desaturationOverride=treatment.bloomOverride=-1;treatment.engaged=~0u;treatment.channels[0x174/4]=1;}
    static attrib::EnvironmentAttributes Source(){return {nullptr,
        [](void*,const void* owner,unsigned offset){return static_cast<const Record*>(owner)->raw.data()+offset/4;},
        [](void*,const void* owner,unsigned key,unsigned){return static_cast<const Record*>(owner)->keyed.at(key).data();}};}
    static bool ReadBindings(const std::filesystem::path& manifest,
        std::array<unsigned,9>& owners,std::array<unsigned,9>& keys,std::string& error) {
        constexpr const char* roles[]{"normal","heated","cinematic","lead","spare","gate","trail","recovery","nitrous"};
        std::ifstream bindings(manifest);if(!bindings){error="cannot open visual-treatment bindings";return false;}
        for(std::string line;std::getline(bindings,line);){if(auto at=line.find('#');at!=line.npos)line.resize(at);std::istringstream row(line);std::string kind,role,extra;if(!(row>>kind))continue;unsigned owner,key;if(!(row>>role>>std::hex>>owner>>key)||(row>>extra)){error="invalid visual-treatment binding";return false;}
            unsigned slot=0;while(slot<std::size(roles)&&role!=roles[slot])++slot;
            if(slot==std::size(roles)||keys[slot]||kind!=(slot<3?"look":"effect")||owner!=(slot<3?0x339f7d3du:0x6ab2d241u)){error="unknown or duplicate visual-treatment role";return false;}
            owners[slot]=owner;keys[slot]=key;
        }
        if(bindings.bad()||std::find(keys.begin(),keys.end(),0u)!=keys.end()){error="incomplete visual-treatment bindings";return false;}
        return true;
    }
    void Connect() {
        treatment.firstAttributes=&records[0];treatment.secondAttributes=&records[1];
        for(unsigned i=0;i<4;++i){effects[i].attributes=&records[3+i];effects[i].worldClock=effects[i].clearBeforeBound=1;effects[i].clearAfterSpan=0;treatment.effects[i]=&effects[i];}
        for(unsigned i=0;i<2;++i){targets[i].attributes=&records[7+i];treatment.targets[i]=&targets[i];}
    }
    bool LoadBaseline(const Access& attributes,const std::filesystem::path& manifest,std::string& error){
        std::array<unsigned,9> owners{},keys{};if(!ReadBindings(manifest,owners,keys,error))return false;
        for(unsigned i=0;i<9;++i){
            const auto* collection=attributes.image.Find(owners[i],keys[i]);
            if(!collection){error="missing baseline visual-treatment record";return false;}
            if(i<3){
                const format::PresetRecord<56> noOverride{};
                if(!BindRecord(records[i],attributes,*collection,noOverride,format::kVisualLookFields,error)||
                   !Covers(records[i],0,56)){error="incomplete baseline visual look";return false;}
            }else{
                const format::PresetRecord<22> noOverride{};
                if(!BindRecord(records[i],attributes,*collection,noOverride,format::kVisualEffectFields,error)||
                   !Covers(records[i],0,16)||!Covers(records[i],0x44,3)){error="incomplete baseline visual effect";return false;}
                // ValuePointer/DefaultValuePtr(4) supplies zero when the PC
                // baseline has no optional radialblur_scale keyed addition.
                if(!records[i].keyed.contains(0xd0b003f4u))records[i].keyed[0xd0b003f4u]={0.f};
            }
        }
        consoleColourCurve=false;Connect();return true;
    }
    bool Load(const Access& attributes, const std::filesystem::path& manifest,
              std::span<const format::PresetRecord<56>> looks,
              std::span<const format::PresetRecord<22>> curves, std::string& error) {
        std::array<unsigned,9> owners{},keys{};if(!ReadBindings(manifest,owners,keys,error))return false;
        for(unsigned i=0;i<9;++i){const auto*c=attributes.image.Find(owners[i],keys[i]);if(!c){error="bound Xbox treatment collection is missing";return false;}
            if(i<3){const auto r=std::find_if(looks.begin(),looks.end(),[&](const auto&v){return v.key==keys[i];});if(r==looks.end()){error="bound Xbox look has no XEP4 record";return false;}if(!BindRecord(records[i],attributes,*c,*r,format::kVisualLookFields,error))return false;
                if(!Covers(records[i],0,56)){error="Xbox look does not expose the original raw channel block";return false;}
            }else{const auto r=std::find_if(curves.begin(),curves.end(),[&](const auto&v){return v.key==keys[i];});if(r==curves.end()){error="bound Xbox effect has no XEP4 record";return false;}if(!BindRecord(records[i],attributes,*c,*r,format::kVisualEffectFields,error))return false;
                if(!Covers(records[i],0,16)||!Covers(records[i],0x44,3)){error="Xbox effect does not expose graph/length/magnitude/heat threshold";return false;}
                if(i>=7&&!records[i].keyed.contains(0xd0b003f4u)){error="Xbox target lacks authored radialblur_scale";return false;}
            }
        }
        Connect();
        return true;
    }
    void Fixed(NativeVisualTreatmentKind kind){const auto&record=records[kind==NativeVisualTreatmentKind::Cinematic?2:0];auto*out=treatment.channels;const auto*raw=record.raw.data();
        out[0x174/4]=out[0x178/4]=0;if(kind==NativeVisualTreatmentKind::Frontend)out[0x17c/4]=0;
        std::copy_n(raw+0x40/4,16,out+0x10/4);std::copy_n(raw+(consoleColourCurve?0x40:0x80)/4,16,out+0x50/4);std::copy_n(raw,16,out+0xb0/4);std::copy_n(raw+0xc0/4,4,out+0xa0/4);
        out[0x90/4]=raw[0xdc/4];out[0x94/4]=raw[0xd0/4];out[0x98/4]=raw[0xd4/4];out[0x170/4]=raw[0xd8/4];
    }
};
NativeVisualTreatmentProducer::NativeVisualTreatmentProducer()=default;
NativeVisualTreatmentProducer::~NativeVisualTreatmentProducer()=default;
bool NativeVisualTreatmentProducer::LoadBaseline(const Access& attributes,const std::filesystem::path& manifest,std::string& error) {
    auto next=std::make_unique<State>();if(!next->LoadBaseline(attributes,manifest,error))return false;state_=std::move(next);return true;
}
bool NativeVisualTreatmentProducer::Load(const Access& attributes, const std::filesystem::path& bindings,
        std::span<const format::PresetRecord<56>> looks,
        std::span<const format::PresetRecord<22>> effects, std::string& error) {
    auto next = std::make_unique<State>();
    if (!next->Load(attributes, bindings, looks, effects, error)) return false;
    state_ = std::move(next);
    return true;
}
bool NativeVisualTreatmentProducer::Update(const NativeVisualTreatmentInput&in,std::string&error){if(!state_||!std::isfinite(in.animationSeconds)||(in.perpetrator&&!std::isfinite(in.perpetrator->heat))||unsigned(in.kind)>2){error="invalid visual-treatment producer input";return false;}auto&s=*state_;
    // 74C0A5: time-recovery target precedes UpdateHeat/UpdateVisualLook.
    auto&view=s.targets[0];if(in.cinematicDirector)view.accumulator=view.current=view.target=0;else{const float wanted=in.recoveringTime||in.primaryBlendActive?1.f:0.f;if(std::bit_cast<unsigned>(view.target)!=std::bit_cast<unsigned>(wanted)){view.target=wanted;view.accumulator=in.animationSeconds;}}
    if(in.kind==NativeVisualTreatmentKind::Dynamic){const attrib::VisualLookClock clock{&in.worldTicks,&in.wallTicks,&in.animationSeconds,in.cinematicDirector};attrib::UpdateVisualTreatment(s.treatment,in.perpetrator?in.perpetrator->heat:0.f,in.perpetrator&&in.perpetrator->pursued,clock,State::Source(),s.consoleColourCurve);}else s.Fixed(in.kind);
    // 74C169: real IEngine.slot20 updates AFTER channel publication.
    if(in.engineNitrousActive){auto&target=s.targets[1];const float wanted=*in.engineNitrousActive?1.f:0.f;if(wanted!=0){target.current=target.target=1;target.accumulator=0;}else if(target.target!=wanted){target.target=wanted;target.accumulator=in.animationSeconds;}}
    error.clear();return true;
}
std::span<const float,0x184/4> NativeVisualTreatmentProducer::Channels()const{return state_->treatment.channels;}
}
