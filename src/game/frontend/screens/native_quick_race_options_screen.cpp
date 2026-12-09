#include "game/frontend/screens/native_quick_race_options_screen.h"

#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/screens/native_quit_dialog.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <utility>

namespace nfs::frontend::native {
namespace {
using Setting=NativeQuickRaceOptionsScreen::Setting;
unsigned Hash(std::string_view name){return NativePackageRegistry::NameHash(name);}
NativeObject* Field(NativePackage& package,const char* stem,unsigned row) {
    return package.FindHash(Hash(std::string(stem)+std::to_string(row+1)));
}
void Visible(NativeObject& object,bool visible) {
    object.flags|=0x02400000u;
    if(visible)object.flags&=~1u;else object.flags|=1u;
}
void TextHash(NativeObject& object,unsigned key) {
    object.text.clear();object.textHash=key;object.flags&=~2u;
}
void Number(NativeObject& object,unsigned value,const NativeTextResources& resources) {
    const auto source=std::to_string(value);
    std::vector<unsigned short> buffer(source.size()+1);
    resources.Widen(source.c_str(),buffer);
    object.text.clear();
    for(auto unit:buffer){if(!unit)break;object.text.push_back(unit);}
    object.textHash=0;object.flags|=0x00400002u;
}
void PlaceCentre(NativeObject& object,float x,float y,const NativeTextResources& resources) {
    // 525050 text centre placement; retain the authored Z and scale.
    const NativeFont* font=nullptr;
    for(const auto& candidate:resources.Fonts())if(candidate.key==object.resourceHash){font=&candidate;break;}
    if(!font)return;
    std::vector<unsigned short> units{0}; // MeasureBlock reads text[-1].
    if((object.flags&2u)==0) {
        std::array<unsigned short,2048> decoded{};
        resources.Widen(resources.Lookup(object.textHash),decoded);
        for(auto unit:decoded){if(!unit)break;units.push_back(unit);}
    } else for(auto unit:object.text)units.push_back(unit);
    units.push_back(0);
    FEngFont metrics=font->font;metrics.glyphResource=font->resource.data();
    const auto* string=units.data()+1;
    const float width=float(metrics.MeasureRun({string,0},0,0,0))*object.FloatAt(0x38,1);
    const float height=FEngFont::MeasureBlock(&metrics,string,
        std::bit_cast<int>(object.lineAdvance),0,0,0)*object.FloatAt(0x3c,1);
    const unsigned flags=object.justification;
    const float across=flags&1u?-width*.5f:flags&2u?-width:0;
    const float down=flags&4u?-height*.5f:flags&8u?-height:0;
    object.slots[0x1c/4]=std::bit_cast<unsigned>(x-across-width*.5f);
    object.slots[0x20/4]=std::bit_cast<unsigned>(y-down-height*.5f);
    object.flags|=0x02400000u;
}
void LayoutRow(NativeObject& name,NativeObject& data,unsigned index,
               const NativeTextResources& resources,const std::array<float,8>& anchors) {
    // UIWidgetMenu::SetInitialPositions (573DD0), Reposition (59BFF0),
    // UIWidgetMenuItem::Layout (589200): rows start at the FNG's anchor boxes.
    const float nameWidth=anchors[2],height=anchors[3];
    const float origin=anchors[0]-nameWidth*.5f;
    const float top=anchors[1]-height*.5f;
    const float y=top+(float(index)+.5f)*height;
    const float nameX=(name.justification&1u)?origin:
        origin+nameWidth*((name.justification&2u)?1.f:.5f);
    const float dataWidth=anchors[6];
    const float dataOrigin=anchors[4]-dataWidth*.5f;
    const float dataX=(data.justification&1u)?dataOrigin+dataWidth*.5f:
        (data.justification&2u)?dataOrigin+dataWidth:dataOrigin;
    PlaceCentre(name,nameX,y,resources);PlaceCentre(data,dataX,y,resources);
}
unsigned Label(Setting setting) {
    switch(setting){
    case Setting::Laps:return 0x48494e83u;
    case Setting::Traffic:return 0xeb9dfc09u;
    case Setting::Opponents:return 0x3384a679u;
    case Setting::Difficulty:return 0x4d156786u;
    case Setting::CatchUp:return 0x8b8e913au;
    }
    return 0;
}
unsigned Wrap(unsigned value,int direction,unsigned low,unsigned high) {
    return direction<0?(value<=low?high:value-1):(value>=high?low:value+1);
}
}

bool NativeQuickRaceOptionsScreen::BindPackage(NativePackage& package,
        race::native::NativeRaceLaunch& launch,std::uint32_t flags,
        const NativeTextResources& text,std::string& error) {
    if(package.Hash()!=Hash("Track_Options.fng") || launch.event.type<0 || launch.event.type>5 ||
       !Field(package,"OPTION_NAME_",0) || !Field(package,"OPTION_DATA_",0)) {
        error="invalid Quick Race options package or selected event";return false;
    }
    if(flags&0x48u) {error="network race options require their session owner";return false;}
    package_=&package;launch_=&launch;text_=&text;selectionFlags_=flags;
    // SetInitialPositions (573DD0) captures the authored boxes before their
    // entry scripts animate. Subsequent row edits reuse that fixed layout.
    for(unsigned i=0;i<2;++i) {
        const auto* anchor=package.FindHash(i?0xc128b184u:0xa753c46cu);
        if(!anchor){error="Quick Race options anchor box is missing";return false;}
        anchors_[i*4]=anchor->FloatAt(0x1c);anchors_[i*4+1]=anchor->FloatAt(0x20);
        anchors_[i*4+2]=anchor->FloatAt(0x38);anchors_[i*4+3]=anchor->FloatAt(0x3c);
    }
    rows_.clear();events_.clear();transition_={};accepting_=false;selected_=0;
    const int type=launch.event.type;
    // Announce_7AC8B0/7ACAD0/7ACCB0/7ACE50/7AD0F0/7AD310.
    if(type==1) rows_.push_back({Setting::Laps});
    if(type==3) {
        rows_.push_back({Setting::Opponents});
        rows_.push_back({Setting::Laps,false}); // knockout count follows opponents.
    }
    if(type!=2) rows_.push_back({Setting::Traffic});
    if(type!=3 && type!=4) rows_.push_back({Setting::Opponents});
    if(type!=4) {
        rows_.push_back({Setting::Difficulty});
        rows_.push_back({Setting::CatchUp});
    }
    if(!launch.optionsInitialized) Defaults();
    launch.laps=std::clamp(launch.laps,1u,8u);
    launch.opponents=std::clamp(launch.opponents,1u,3u);
    launch.difficulty=std::min(launch.difficulty,2u);launch.traffic=std::min(launch.traffic,3u);
    if(type==3)launch.laps=launch.opponents;
    if(type==4)launch.opponents=0;
    launch.cops=false; // RaceModeScreen::CreateSelectedCustomRace.
    Publish();error.clear();return true;
}
void NativeQuickRaceOptionsScreen::Defaults() {
    auto& launch=*launch_;
    launch.laps=launch.event.type==1?2:launch.event.type==3?3:1;
    launch.opponents=launch.event.type==4?0:3;
    launch.difficulty=1;launch.traffic=1;launch.catchUp=true;launch.reverse=false;launch.cops=false;
    launch.optionsInitialized=true;
}
void NativeQuickRaceOptionsScreen::UpdateControls() {
    if(!package_)return;
    for(unsigned key:{0xc0a32823u,0x73dcb662u,0xd6463100u})package_->SetTreeVisible(key,true);
    package_->SetTreeVisible(0x84bcf2b5u,false);
    const float y=anchors_[1]+float(selected_)*anchors_[3];
    for(unsigned i=0;i<9;++i) {
        for(const auto* stem:{"LEFT_ARROW_","RIGHT_ARROW_"}) {
            auto* arrow=Field(*package_,stem,i);
            if(!arrow)continue;
            const bool active=i==selected_ && i<rows_.size() && rows_[i].enabled;
            Visible(*arrow,active);
            if(!active)continue;
            if(arrow->currentScriptHash!=0x4f90cf9bu)arrow->SelectScript(0x4f90cf9bu);
            const float side=stem==std::string_view("LEFT_ARROW_")?-.5f:.5f;
            arrow->slots[7]=std::bit_cast<unsigned>(anchors_[4]+side*anchors_[6]);
            arrow->slots[8]=std::bit_cast<unsigned>(y);
        }
    }
    if(auto* cursor=package_->FindHash(0x06745352u)) {
        const auto script=Hash("POS"+std::to_string(selected_+1));
        if(cursor->currentScriptHash!=script)cursor->SelectScript(script);
        Visible(*cursor,true);
    }
    if(auto* outline=package_->FindHash(0x557feaddu)) {
        if(outline->currentScriptHash!=0x001ca7c0u)outline->SelectScript(0x001ca7c0u);
        package_->SetTreeVisible(outline->hash,true);
    }
}
void NativeQuickRaceOptionsScreen::Publish() {
    constexpr unsigned titles[]{0xb80bfc8au,0xa6ed015du,0xec86e188u,0x0cc959b8u,0x141edfe1u,0xf2745852u};
    if(auto* title=package_->FindHash(0x42adb44cu)) TextHash(*title,titles[launch_->event.type]);
    // Real serialized rows OPTION_NAME_1..9 / OPTION_DATA_1..9 are shared
    // by every mode. Unused rows retain their FNG geometry and stay hidden.
    for(unsigned index=0;index<9;++index) {
        auto* name=Field(*package_,"OPTION_NAME_",index);
        auto* value=Field(*package_,"OPTION_DATA_",index);
        const bool used=index<rows_.size();
        if(name)Visible(*name,used);if(value)Visible(*value,used);
        if(!used||!name||!value)continue;
        const auto row=rows_[index];TextHash(*name,Label(row.setting));
        name->SelectScript(0x001744b3u);value->SelectScript(0x001744b3u);
        name->SelectScript(index==selected_?0x249db7b7u:0x7ab5521au);
        value->SelectScript(index==selected_?0x249db7b7u:0x7ab5521au);
        switch(row.setting) {
        case Setting::Laps:Number(*value,launch_->laps,*text_);break;
        case Setting::Opponents:Number(*value,launch_->opponents,*text_);break;
        case Setting::Traffic:{constexpr unsigned labels[]{0x8cdc3937u,0x73c615a3u,0xa2cca838u,0x61d1c5a5u};TextHash(*value,labels[launch_->traffic]);break;}
        case Setting::Difficulty:{constexpr unsigned labels[]{0x61973e01u,0x3747f6d0u,0x6198e2eeu};TextHash(*value,labels[launch_->difficulty]);break;}
        case Setting::CatchUp:TextHash(*value,launch_->catchUp?0x417b2604u:0x70dfe5c2u);break;
        }
        LayoutRow(*name,*value,index,*text_,anchors_);
        // Right-justified PC toggle labels end one chevron width before the
        // left arrow centre, as on the shared frontend options page.
        if((name->justification&2u)!=0)
            if(const auto* arrow=Field(*package_,"LEFT_ARROW_",index))
                name->slots[7]=std::bit_cast<unsigned>(anchors_[4]-anchors_[6]*.5f-std::abs(arrow->FloatAt(0x38)));
        if(!row.enabled){name->SelectScript(0x163c76u);value->SelectScript(0x163c76u);}
    }
}
void NativeQuickRaceOptionsScreen::Change(int direction) {
    if(rows_.empty()||!rows_[selected_].enabled)return;
    auto& launch=*launch_;
    switch(rows_[selected_].setting) {
    case Setting::Laps:launch.laps=Wrap(launch.laps,direction,1,8);break;
    case Setting::Traffic:launch.traffic=Wrap(launch.traffic,direction,0,3);break;
    case Setting::Opponents:launch.opponents=Wrap(launch.opponents,direction,1,3);if(launch.event.type==3)launch.laps=launch.opponents;break;
    case Setting::Difficulty:launch.difficulty=Wrap(launch.difficulty,direction,0,2);break;
    case Setting::CatchUp:launch.catchUp=!launch.catchUp;break;
    }
    Publish();
}
void NativeQuickRaceOptionsScreen::Select(int direction) {
    if(rows_.empty())return;
    for(unsigned count=0;count<rows_.size();++count) {
        selected_=Wrap(unsigned(selected_),direction,0,unsigned(rows_.size()-1));
        if(rows_[selected_].enabled)break;
    }
    Publish();
}
bool NativeQuickRaceOptionsScreen::HandleMessage(MainMenuEvent event) {
    if(!package_)return false;
    if(accepting_) {
        if(event.message!=0xe1fde1d1u)return false;
        accepting_=false;transition_={"Car_Select.fng",selectionFlags_,1,launch_->event.type};return true;
    }
    switch(event.message) {
    case 0x406415e3u:
        // RaceModeScreen::AcceptRaceMode switches packages synchronously.
        transition_={"Car_Select.fng",selectionFlags_,1,launch_->event.type};return true;
    case 0x911ab364u:transition_={"Track_Select.fng",selectionFlags_,1,launch_->event.type};return true;
    // Track_Options.fng supplies one common sound after the selected
    // control consumes its direction. Broadcasting here would repeat the
    // action for every serialized row. UIWidgetMenu::FilterInputResult
    // suppresses the horizontal sound when the selected row is disabled.
    case 0x72619778u:Select(-1);events_.push_back({0xb205316cu});return true;
    case 0x911c0a4bu:Select(1);events_.push_back({0x480df13fu});return true;
    case 0x9120409eu:
    case 0xb5971bf1u:
        if(!rows_.empty() && rows_[selected_].enabled) {
            Change(event.message==0x9120409eu?-1:1);
            if(!event.first)events_.push_back({event.message==0x9120409eu?0x48122792u:0x4ac5e165u});
        }
        return true;
    case 0xd05fc3a3u:Defaults();Publish();return true;
    case 0x9803f6e2u: {
        const auto guid=ButtonGuid(std::uint32_t(event.first));
        for(unsigned i=0;i<rows_.size();++i)if(auto* name=Field(*package_,"OPTION_NAME_",i);name&&name->guid==guid&&rows_[i].enabled){selected_=i;Publish();return true;}
        return false;
    }
    default:return false;
    }
}
std::uint32_t NativeQuickRaceOptionsScreen::ButtonGuid(std::uint32_t hit) const {
    if(!package_)return 0;
    for(unsigned i=0;i<rows_.size();++i) {
        auto* name=Field(*package_,"OPTION_NAME_",i);auto* value=Field(*package_,"OPTION_DATA_",i);
        if(!name || !rows_[i].enabled)continue;
        if(name->guid==hit || (value&&value->guid==hit))return name->guid;
        const unsigned arrows[]{Hash("LEFT_ARROW_"+std::to_string(i+1)),Hash("RIGHT_ARROW_"+std::to_string(i+1))};
        if(NativeButtonGuid(*package_,hit,arrows))return name->guid;
    }
    return 0;
}
NativeQuickRaceTransition NativeQuickRaceOptionsScreen::TakeTransition(){return std::exchange(transition_,{});}
}
