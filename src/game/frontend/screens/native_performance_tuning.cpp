#include "game/frontend/screens/native_performance_tuning.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/car/powertrain/native_engine_controls.h"
#include "game/render/resources/texture_archive.h"
#include <algorithm>
#include <bit>
#include <cstring>
#include <cstdio>
namespace nfs::frontend::native {
namespace {
constexpr unsigned Database=0x10+0x59f9+4+0x20+0xf0+0x84;
unsigned Word(std::span<const std::uint8_t>b,std::size_t p){unsigned v;std::memcpy(&v,b.data()+p,4);return v;}
constexpr unsigned Titles[]{0xc56c5b36u,0xfceebe1au,0x2ee2a74du,0xcf6215d1u,0x7196acb4u,0x934fcfa9u,0xe3a932e0u};
constexpr unsigned Low[]{0x221d7e85u,0x18c12069u,0xc213a6dcu,0xb6d02c60u,0xc6a99483u,0xb8124038u,0xe3f577afu};
constexpr unsigned High[]{0x4a1f18beu,0x81a17ba2u,0x473862d5u,0xd6c24659u,0x64fcee3cu,0xb65cfc31u,0xd70f7468u};
unsigned Hash(std::string_view s){return NativePackageRegistry::NameHash(s);}
std::string Row(const char*s,unsigned i){return std::string(s)+std::to_string(i+1);}
void Label(NativeObject* o,unsigned key){if(o){o->textHash=key;o->text.clear();o->flags&=~2u;}}
void Text(NativeObject* o,std::u16string s){if(o){o->textHash=~0u;o->text=std::move(s);o->flags|=2u;}}
void Slot(void*p,unsigned byte,unsigned v){if(auto*o=static_cast<NativeObject*>(p);o&&o->slots.size()>byte/4){o->slots[byte/4]=v;o->flags|=0x02400000u;}}
void Visible(NativeObject*o,bool yes){if(o)o->flags=(o->flags&~1u)|(yes?0u:1u)|0x02400000u;}
}
bool ReadNativePerformanceSettings(const std::filesystem::path&root,std::span<const std::uint8_t> profile,
        const NativePlayerCarRide&ride,NativePerformanceSettings&out,std::string&error){
    out={};if(profile.empty())return true;
    if(profile.size()<Database+0x8cc8){error="truncated performance customization image";return false;}
    auto db=profile.subspan(Database,0x8cc8);unsigned custom=255;
    for(unsigned i=0;i<200;++i)if(Word(db,i*20)==ride.recordKey){custom=db[i*20+16];break;}
    if(custom>75)return true;
    out.offset=Database+0xfa0+custom*0x198;
    for(unsigned row=0;row<3;++row)for(unsigned col=0;col<7;++col)
        out.presets[row][col]=std::bit_cast<float>(Word(profile,out.offset+0x138+row*28+col*4));
    out.preset=Word(profile,out.offset+0x18c);
    if(out.preset>2){error="invalid saved performance tuning preset";return false;}
    // CurrentCarHasTuning510900 / IsTuningAvailable593F20.
    const auto level=[&](unsigned at){return std::bit_cast<int>(Word(profile,out.offset+at))>0;};
    out.available={level(0x120),level(0x120),level(0x11c),level(0x120),false,level(0x130),level(0x12c)};
    NativeCarPartResolver parts;if(!parts.Load(root,error))return false;
    for(unsigned slot:{23u,44u}){
        int stock=-1;for(int part:parts.Available(ride.modelName,slot))if(parts.AttachmentLevel(part)==0){stock=part;break;}
        const auto at=out.offset+slot*2;const auto fitted=std::int16_t(unsigned(profile[at])|(unsigned(profile[at+1])<<8));
        if(parts.Contains(fitted)&&fitted!=stock)out.available[4]=true;
    }
    attrib::NativeDrivingAttributes attributes;
    if(!attributes.Load(root,ride.physicsKey,error))return false;
    if(attributes.MaximumUpgradeLevels()[5]){
        auto levels=attributes.UpgradeLevels();
        levels[5]=1;
        if(!attributes.ApplyUpgradeLevels(levels,error))return false;
    }
    const auto& induction=attributes.Record(attrib::ReferenceKey::Induction);
    car::PowertrainCollection collection{};collection.base=induction.bytes.data();
    out.supercharger=car::InductionState(&collection)!=1;
    error.clear();return true;
}
bool WriteNativePerformanceSettings(std::span<const std::uint8_t> profile,const NativePerformanceSettings&settings,
        std::vector<std::uint8_t>&out,std::string&error){
    out.clear();if(settings.offset==~std::size_t{}||settings.offset>profile.size()||profile.size()-settings.offset<0x198||settings.preset>2){error="performance tuning has no saved customization row";return false;}
    out.assign(profile.begin(),profile.end());
    // StoreSettings576170 copies all three rows, then the active row index.
    std::memcpy(out.data()+settings.offset+0x138,settings.presets.data(),84);
    std::memcpy(out.data()+settings.offset+0x18c,&settings.preset,4);
    if(!NativeProfileImage::Sign(out)){out.clear();error="cannot sign performance tuning profile";return false;}
    error.clear();return true;
}
NativeObject* NativePerformanceTuning::Find(std::string_view n){return package_.FindHash(Hash(n));}
bool NativePerformanceTuning::Open(NativePackageRegistry&registry,NativeTextResources&text,
        const render::TextureArchive&textures,const NativePerformanceSettings&settings,std::string&error){
    const auto* source=registry.Materialize("Pause_Performance_Tuning.fng",error);if(!source)return false;
    const auto* dialog=registry.Materialize("InGameDialog.fng",error);if(!dialog)return false;
    package_=*source;dialog_=*dialog;text_=&text;textures_=&textures;settings_=original_=settings;
    selected_=helpLine_=0;confirm_=yes_=help_=false;result_.reset();closingResult_.reset();events_.Clear();dialogEvents_.Clear();
    events_.Dispatch(package_,{Hash("INITIALIZE_SCREEN")});
    static const TuningSlider::Table table{[](TuningSlider*,unsigned){},[](TuningSlider*s){s->Refresh();}};
    for(unsigned i=0;i<7;++i){auto&s=sliders_[i];s={};s.table=&table;s.publication=this;
        s.label=Find(Row("OPTION_NAME_",i));s.valueText=Find(Row("OPTION_DATA_",i));s.group=Find(Row("SLIDER_GROUP",i));
        if(!s.label||!s.group){error="performance tuning FNG is missing an authored slider row";return false;}
        s.captionKey=Titles[i]+(i==6&&!settings.supercharger?0xa2eb2241u:0u);s.enabled=settings.available[i];
        for(unsigned side=0;side<2;++side){auto&c=side?s.right:s.left;c={};c.table=&SliderControl::NumericOperations();c.publication=this;
            const auto stem=Row(side?"RIGHT_SLIDER_":"LEFT_SLIDER_",i);
            c.frame=Find("BASE_"+stem);c.bar=Find("FILLBAR_"+stem);c.unkC=Find("HANDLE_"+stem);
            c.firstMarker=Find("LEFT_CAP_"+stem);c.secondMarker=Find("RIGHT_CAP_"+stem);c.label=Find("VALUE_"+stem);
            if(!c.frame||!c.bar){error="performance tuning FNG is missing its authored split slider";return false;}
        }
    }
    Publish();error.clear();return true;
}
void NativePerformanceTuning::Publish(){
    if(auto*p=package_.FindHash(0x05cdded4u))p->SelectScript(0x40230063u+settings_.preset);
    for(unsigned i=0;i<7;++i){auto&s=sliders_[i];s.SetRange(0xbf800000u,0x3f800000u,0x3e4ccccdu,std::bit_cast<unsigned>(settings_.presets[settings_.preset][i]));s.Refresh();
        Script(s.label,s.enabled?(i==selected_?0x249db7b7u:0x7ab5521au):0x00163c76u);}
    // TuningSlider::Focus575D80 attaches the caption. UIWidgetMenu then
    // selects POS%d on its cursor; that authored group owns frame/arrows.
    if(auto*label=static_cast<NativeObject*>(sliders_[selected_].label))events_.SelectAttached(package_,label->guid);
    if(auto*cursor=package_.FindHash(0x06745352u)){
        const auto key=Hash("POS"+std::to_string(selected_+1));
        if(cursor->currentScriptHash!=key)cursor->SelectScript(key);
    }
}
void NativePerformanceTuning::ConfirmDiscard(){confirm_=true;yes_=false;dialogEvents_.Clear();dialogEvents_.Dispatch(dialog_,{Hash("INITIALIZE_SCREEN")});
    const auto label=[&](unsigned hash,unsigned key){auto*o=dialog_.FindHash(hash);if(!o)return;Label(o,key);for(auto i:o->children)Label(&dialog_.Objects()[i],key);};
    label(0x1e2640fau,0xe9cb802fu);label(0x42adb44cu,0x2bd146d3u);label(0xf9363f30u,0x70e01038u);label(0xfb8b67d1u,0x417b25e4u);
    for(unsigned hash:{0x0d4f4069u,0xfac88427u})if(auto*o=dialog_.FindHash(hash))o->resourceHash=0x6948e2b3u;
    for(auto h:{0xb8a7c6ccu,0xb8a7c6cdu,0xf9363f30u,0xfb8b67d1u})dialog_.SetTreeVisible(h,true);
    dialog_.SetTreeVisible(0xb8a7c6ceu,false);if(auto*o=dialog_.FindHash(0xb8a7c6cdu))dialogEvents_.SelectAttached(dialog_,o->guid);
}
void NativePerformanceTuning::Input(MainMenuEvent e){
    if(result_||closingResult_)return;
    if((e.message==0xc98356bau||e.message==0x0c407210u)&&e.first){
        const auto*o=(confirm_?dialog_:package_).FindGuid(ButtonGuid(unsigned(e.first)));
        if(!o)return;
        if(confirm_){yes_=o->hash==0xb8a7c6ccu;if(e.message==0xc98356bau){dialogEvents_.SelectAttached(dialog_,o->guid);return;}}
        else{
            for(unsigned i=0;i<7;++i)for(const auto*name:{"OPTION_NAME_","SLIDER_GROUP","LEFT_ARROW_","RIGHT_ARROW_"})
                if(o->hash==Hash(Row(name,i))){selected_=i;Publish();if(e.message==0x0c407210u&&std::string_view(name)=="LEFT_ARROW_")Input({0x9120409eu});if(e.message==0x0c407210u&&std::string_view(name)=="RIGHT_ARROW_")Input({0xb5971bf1u});return;}
            if(e.message==0xc98356bau)return;
            if(o->hash==0xd9e63061u||o->hash==0x027f7503u){Input({0xc519bfc4u});return;}
            if(o->hash==0x523250e9u||o->hash==0x63857de0u){Input({0x911ab364u});return;}
            if(o->hash==0x9502d148u||o->hash==0xd72f002au){Input({0xb5af2461u});return;}
            return;
        }
    }
    if(confirm_){if(e.message==0x9120409eu||e.message==0xb5971bf1u){yes_=!yes_;if(auto*o=dialog_.FindHash(yes_?0xb8a7c6ccu:0xb8a7c6cdu))dialogEvents_.SelectAttached(dialog_,o->guid);}
        else if(e.message==0x911ab364u)confirm_=false;
        else if(e.message==0x0c407210u){if(yes_)Close(Result{});else confirm_=false;}return;}
    if(help_){if(e.message==0x911ab364u||e.message==0xc519bfc4u){help_=false;events_.Dispatch(package_,{0x950ad1c2u});Publish();}
        else if(e.message==0x911c0a4bu&&helpLine_){--helpLine_;PublishHelp();}
        else if(e.message==0x72619778u&&helpLine_+7<helpLines_.size()){++helpLine_;PublishHelp();}return;}
    if(e.message==0x911c0a4bu||e.message==0x72619778u){if(e.message==0x911c0a4bu){if(selected_)--selected_;}else if(selected_<6)++selected_;Publish();}
    else if(e.message==0x9120409eu||e.message==0xb5971bf1u){auto&s=sliders_[selected_];s.Act(0,e.message);settings_.presets[settings_.preset][selected_]=s.value;}
    else if(e.message==0x5073ef13u||e.message==0xd9feec59u){settings_.preset=(settings_.preset+(e.message==0x5073ef13u?2:1))%3;Publish();}
    else if(e.message==0xc519bfc4u)Help();
    else if(e.message==0x911ab364u){if(settings_.presets==original_.presets&&settings_.preset==original_.preset)Close(Result{});else ConfirmDiscard();}
    else if(e.message==0x406415e3u||e.message==0xb5af2461u||e.message==0x0c407210u)Close(Result{true,e.message==0xb5af2461u,settings_});
}
void NativePerformanceTuning::Close(Result result){
    closingResult_=std::move(result);confirm_=false;
    // CustomTuningScreen5A9910 queues the package's exit request. Its
    // authored hide scripts finish before the managed package pop.
    events_.Dispatch(package_,{0x587c018bu});
}
void NativePerformanceTuning::Advance(std::int32_t ms){
    events_.Advance(package_,ms);if(confirm_)dialogEvents_.Advance(dialog_,ms);
    // The FNG's ADE14EC3 selects controls.DE6EFF34, which emits the
    // CustomTuningScreen5A9910 completion E1FDE1D1 at authored tick500.
    for(const auto&e:events_.TakeNotifications())if(closingResult_&&e.message==0xe1fde1d1u){result_=std::move(closingResult_);closingResult_.reset();}else Input(e);
    events_.TakePackageRequests();
}
std::uint32_t NativePerformanceTuning::ButtonGuid(std::uint32_t hit)const{
    if(confirm_){constexpr unsigned keys[]{0xb8a7c6ccu,0xb8a7c6cdu};return NativeButtonGuid(dialog_,hit,keys);}
    std::vector<unsigned> keys{0xd9e63061u,0x9502d148u,0x523250e9u,0x027f7503u,0x63857de0u,0xd72f002au};
    for(unsigned i=0;i<7;++i)for(const auto*name:{"OPTION_NAME_","SLIDER_GROUP","LEFT_ARROW_","RIGHT_ARROW_"})keys.push_back(Hash(Row(name,i)));
    return NativeButtonGuid(package_,hit,keys);
}
void NativePerformanceTuning::Help(){
    help_=true;helpLine_=0;helpLines_.clear();events_.Dispatch(package_,{0x89d332a9u});
    std::array<unsigned short,4096> wide{};const unsigned key=sliders_[selected_].captionKey;const char* source=text_->Lookup(key);text_->Widen(source,wide);
    // The row's description key is supplied by SliderRowKey576050.
    const unsigned description=settings_.available[selected_]?High[selected_]:Low[selected_];
    source=text_->Lookup(description+(selected_==6&&!settings_.supercharger?
        (settings_.available[selected_]?0xdecd4b41u:0xd3e18001u):0u));text_->Widen(source,wide);
    std::u16string value(wide.begin(),std::find(wide.begin(),wide.end(),0));
    auto* line=Find("HELP_TEXT_LINE1");auto*font=line?text_->BindFont(line->resourceHash,*textures_):nullptr;
    const float width=line?float(line->width)-16:0;
    for(std::size_t start=0;start<value.size();){std::size_t end=start,space=start;for(;end<value.size()&&value[end]!=u'^'&&value[end]!=u'\n';++end){if(value[end]==u' ')space=end;std::vector<unsigned short> run(value.begin()+start,value.begin()+end+1);run.push_back(0);if(font&&font->font.MeasureRun({run.data(),0},line->flags,0,0)>width&&end>start){if(space>start)end=space;break;}}
        helpLines_.push_back(value.substr(start,end-start));start=end;if(start<value.size()&&(value[start]==u' '||value[start]==u'^'||value[start]==u'\n'))++start;}
    PublishHelp();
}
void NativePerformanceTuning::PublishHelp(){for(unsigned i=0;i<7;++i)Text(Find(Row("HELP_TEXT_LINE",i)),helpLine_+i<helpLines_.size()?helpLines_[helpLine_+i]:u"");}
void NativePerformanceTuning::Extent(void*p,float*x,float*y){auto*o=static_cast<NativeObject*>(p);*x=o?o->FloatAt(0x38):0;*y=o?o->FloatAt(0x3c):0;}
void NativePerformanceTuning::Origin(void*p,float*x,float*y){
    auto*o=static_cast<NativeObject*>(p);if(!o)return;
    // ElementOrigin514FD0: slider images expose their top-left corner.
    const bool centred=o->kind==1||o->kind==7||o->kind==9||o->kind==12;
    *x=o->FloatAt(0x1c)-(centred?o->FloatAt(0x38)*.5f:0);
    *y=o->FloatAt(0x20)-(centred?o->FloatAt(0x3c)*.5f:0);
}
void NativePerformanceTuning::SetExtent(void*p,unsigned x,unsigned y){Slot(p,0x38,x);Slot(p,0x3c,y);}
void NativePerformanceTuning::Place(void*p,unsigned x,unsigned y){
    auto*o=static_cast<NativeObject*>(p);if(!o)return;
    // PlaceElementOrigin524CC0 converts the corner back to the centre,
    // using the current extents (SetPair38_5155E0 has already resized bar).
    const bool centred=o->kind==1||o->kind==7||o->kind==9||o->kind==12;
    Slot(p,0x1c,std::bit_cast<unsigned>(std::bit_cast<float>(x)+(centred?o->FloatAt(0x38)*.5f:0)));
    Slot(p,0x20,std::bit_cast<unsigned>(std::bit_cast<float>(y)+(centred?o->FloatAt(0x3c)*.5f:0)));
}
void NativePerformanceTuning::ReadScale(void*p,float*x,float*y){auto*o=static_cast<NativeObject*>(p);auto*t=o?textures_->Find(o->resourceHash):nullptr;*x=t?o->FloatAt(0x4c)*t->width:0;*y=t?o->FloatAt(0x50)*t->height:0;}
void NativePerformanceTuning::WriteScale(void*p,unsigned x,unsigned y){auto*o=static_cast<NativeObject*>(p);auto*t=o?textures_->Find(o->resourceHash):nullptr;if(t&&t->width&&t->height){Slot(p,0x4c,std::bit_cast<unsigned>(std::bit_cast<float>(x)/t->width));Slot(p,0x50,std::bit_cast<unsigned>(std::bit_cast<float>(y)/t->height));}}
void NativePerformanceTuning::Integer(void*p,int n){Number(p,n);}
void NativePerformanceTuning::Number(void*p,double n){char b[32];std::snprintf(b,sizeof b,"%2.1f",n);Text(static_cast<NativeObject*>(p),{b,b+std::strlen(b)});}
void NativePerformanceTuning::Caption(void*p,unsigned key){Label(static_cast<NativeObject*>(p),key);}
void NativePerformanceTuning::Script(void*p,unsigned key){if(auto*o=static_cast<NativeObject*>(p))o->SelectScript(key);}
}
