#include "game/frontend/screens/native_menu_jukebox.h"
#include "game/audio/effects/native_frontend_sound.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstring>
#include <utility>
namespace nfs::frontend::native {
namespace {
constexpr unsigned Slots=0x10+0x59f9+4+32;
constexpr unsigned Order=Slots+0xf0+0x7c-0x24;
constexpr unsigned Captions[]{0x9cce9f86u,0x5278c50bu,0x5c1b351cu,0x9cce64c4u};
constexpr unsigned Columns[]{0xe454e9a5u,0x66646fc4u,0x2890c8afu,0x77bd189eu,0xf3ebdc4eu};
unsigned Hash(std::string_view name){return NativePackageRegistry::NameHash(name);}
unsigned Word(const void* p){unsigned value;std::memcpy(&value,p,4);return value;}
void Store(void* p,unsigned value){std::memcpy(p,&value,4);}
std::string NumberName(std::string_view prefix,unsigned n){return std::string(prefix)+std::to_string(n);}
void Visible(NativeObject& o,bool visible){o.flags=(o.flags&~1u)|(visible?0u:1u)|0x02400000u;}
void FloatSlot(NativeObject& o,unsigned offset,float value){if(o.slots.size()<=offset/4)o.slots.resize(offset/4+1);o.slots[offset/4]=std::bit_cast<unsigned>(value);o.flags|=0x02400000u;}
}
bool NativeMenuJukebox::Matches(std::string_view name){return Hash(name)==Hash("EA_Trax_Jukebox.fng");}
bool NativeMenuJukebox::BindPackage(NativePackage& p,const NativeTextResources& text,
        std::span<const audio::MenuMusicTrack> roster,std::span<const std::uint8_t> profile,std::string& error){
    if(!Matches(p.Name())||roster.empty()||roster.size()>30){error="EA Trax requires its authored package and licensed roster";return false;}
    if(!p.FindHash(0xca74a2fau)){error="EA Trax is missing its playback order field";return false;}
    for(unsigned row=0;row<4;++row)for(unsigned column:Columns)if(!p.FindHash(column+row)){
        error="EA Trax is missing an authored song column";return false;
    }
    if(!profile.empty()&&profile.size()<Order+4){error="truncated EA Trax profile";return false;}
    package_=&p;text_=&text;roster_=roster;
    edited_.assign(profile.begin(),profile.end());
    if(edited_.empty()){
        edited_.resize(Order+4);
        for(unsigned i=0;i<roster.size();++i){Store(edited_.data()+Slots+i*8,i);edited_[Slots+i*8+4]=roster[i].defaultContexts;}
    }
    original_=edited_;rows_.clear();
    std::vector<bool> seen(roster.size());
    for(unsigned i=0;i<roster.size();++i){
        std::array<std::uint8_t,8> row;std::copy_n(edited_.data()+Slots+i*8,8,row.begin());
        const auto track=Word(row.data());
        if(track>=roster.size()||seen[track]||row[4]>3){error="invalid saved EA Trax playlist";return false;}
        seen[track]=true;rows_.push_back(row);
    }
    if(Word(edited_.data()+Order)>1){error="invalid saved EA Trax playback order";return false;}
    selected_=first_=0;reordering_=discardPrompt_=closing_=false;events_.clear();transition_={};preview_.reset();cursor_=0;
    // The authored POS1..POS4 scripts move the selection outline and arrows.
    for(const auto& o:p.Objects())if(std::any_of(o.scripts.begin(),o.scripts.end(),[](const auto& s){return s.hash==Hash("POS1");})){
        cursor_=o.guid;break;
    }
    Publish();return true;
}
void NativeMenuJukebox::Label(unsigned hash,std::string_view value,unsigned language){
    auto* o=package_->FindHash(hash);if(!o)return;
    std::u16string wide;
    if(language==0xffffffffu){std::vector<unsigned short> encoded(value.size()*2+1);text_->Widen(std::string(value).c_str(),encoded);wide.assign(encoded.begin(),std::find(encoded.begin(),encoded.end(),0));}
    o->textHash=language;o->text=std::move(wide);o->flags=(o->flags&~2u)|0x00400000u;
}
void NativeMenuJukebox::Publish(){
    if(!package_)return;
    Label(0xca74a2fau,{},Word(edited_.data()+Order)==0?0x4ca36b89u:0xa9c9c8f7u);
    for(unsigned row=0;row<4;++row){
        const auto index=first_+row;const bool visible=index<rows_.size(),selected=index==selected_;
        for(unsigned column:Columns){auto* o=package_->FindHash(column+row);Visible(*o,visible);o->SelectScript(selected?0x249db7b7u:0x7ab5521au);}
        if(auto* mouse=package_->FindHash(Hash(NumberName("MOUSE_REGION_",row+1))))Visible(*mouse,visible);
        if(!visible)continue;
        const auto& record=rows_[index];const auto& track=roster_[Word(record.data())];
        char number[16];std::snprintf(number,sizeof number,"%02u",unsigned(index+1));
        Label(Columns[0]+row,number);
        // The FNG's second text widget sits below the first title line:
        // retain the authored y coordinates rather than swapping the labels.
        Label(Columns[1]+row,track.artist);Label(Columns[2]+row,track.title);
        Label(Columns[3]+row,track.album);Label(Columns[4]+row,{},Captions[record[4]]);
    }
    if(auto* cursor=package_->FindGuid(cursor_))cursor->SelectScript(Hash(NumberName("POS",unsigned(selected_-first_+1))));
    auto* backing=package_->FindHash(Hash("ScrollBar_Backing"));
    auto* handle=package_->FindHash(Hash("ScrollBar_Handle"));
    const bool scroll=rows_.size()>4;
    if(backing&&handle){
        Visible(*backing,scroll);Visible(*handle,scroll);
        if(scroll){
            const float height=backing->FloatAt(0x3c),thumb=height*4.f/float(rows_.size());
            FloatSlot(*handle,0x3c,thumb);
            FloatSlot(*handle,0x20,backing->FloatAt(0x20)-height*.5f+thumb*.5f+
                (height-thumb)*float(first_)/float(rows_.size()-4));
        }
    }
    for(unsigned arrow=1;arrow<=2;++arrow)if(auto* o=package_->FindHash(Hash(NumberName("ScrollBar_Arrow_",arrow)))){
        Visible(*o,scroll);o->SelectScript(!scroll||((arrow==1&&selected_==0)||(arrow==2&&selected_+1==rows_.size()))?0x9e99u:0x001ca7c0u);
    }
}
void NativeMenuJukebox::Update(float){
    if(!package_ || closing_)return;
    for(auto key:{0xc0a32823u,0x73dcb662u,0x01bcfc29u,0xd6463100u}){
        if(auto* button=package_->FindHash(key)){
            if(button->currentScriptHash==0x0016a259u || button->currentScriptHash==0x001744b3u)
                button->SelectScript(0x5079c8f8u);
            package_->SetTreeVisible(key,true);
        }
    }
}
void NativeMenuJukebox::CommitRows(){for(unsigned i=0;i<rows_.size();++i)std::copy(rows_[i].begin(),rows_[i].end(),edited_.begin()+Slots+i*8);}
void NativeMenuJukebox::Select(std::size_t index){
    if(index>=rows_.size()||index==selected_)return;
    selected_=index;if(selected_<first_)first_=selected_;else if(selected_>=first_+4)first_=selected_-3;
    Publish();
}
void NativeMenuJukebox::Move(int direction){
    const bool blocked=(direction<0&&selected_==0)||(direction>0&&selected_+1>=rows_.size());
    // UIEATraxScreen::ScrollTracks suppresses an ordinary edge request, whereas
    // MoveSelectedDatum plays the blocked sound during playlist reordering.
    if(navigationSound_ && (reordering_ || !blocked))navigationSound_->Play(blocked?7:0);
    if(blocked)return;
    const auto next=std::size_t(int(selected_)+direction);
    if(reordering_){
        // CommitRowOrder writes track and playability; slot padding stays put.
        for(unsigned byte=0;byte<5;++byte)std::swap(rows_[selected_][byte],rows_[next][byte]);
        CommitRows();
    }
    Select(next);
}
bool NativeMenuJukebox::Dirty()const{
    if(edited_.empty())return false;
    return Word(edited_.data()+Order)!=Word(original_.data()+Order)||
        !std::equal(edited_.begin()+Slots,edited_.begin()+Slots+rows_.size()*8,original_.begin()+Slots);
}
void NativeMenuJukebox::Close(){if(!closing_){events_.push_back({0x587c018bu});closing_=true;}}
void NativeMenuJukebox::ConfirmDiscard(){
    edited_=original_;for(unsigned i=0;i<rows_.size();++i)std::copy_n(edited_.data()+Slots+i*8,8,rows_[i].begin());
    discardPrompt_=false;Publish();Close();
}
bool NativeMenuJukebox::HandleMessage(MainMenuEvent event){
    if(!package_||rows_.empty())return false;
    switch(event.message){
    case 0x5073ef13u:case 0xd9feec59u:Store(edited_.data()+Order,Word(edited_.data()+Order)==0?1u:0u);Publish();return true;
    case 0x911c0a4bu:Move(-1);return true;
    case 0x72619778u:Move(1);return true;
    case 0x9120409eu:case 0xb5971bf1u:{
        auto& kind=rows_[selected_][4];kind=std::uint8_t((unsigned(kind)+(event.message==0x9120409eu?3u:1u))%4);
        CommitRows();Publish();return true;
    }
    case 0x9803f6e2u:if(!reordering_)Move(1);return true;
    case 0xc519bfc3u:preview_=Word(rows_[selected_].data());return true;
    case 0xc519bfc4u:reordering_=!reordering_;return true;
    case 0x406415e3u:Close();return true;
    case 0x0c407210u:if(!event.first)Close();return true;
    case 0x911ab364u:if(Dirty())discardPrompt_=true;else Close();return true;
    case 0x775dba97u:ConfirmDiscard();return true;
    case 0xe1fde1d1u:transition_={"MainMenu.fng"};return true;
    case 0xc98356bau:
        for(unsigned row=0;row<4&&first_+row<rows_.size();++row){auto* o=package_->FindHash(Hash(NumberName("MOUSE_REGION_",row+1)));if(o&&o->guid==event.first){Select(first_+row);return true;}}
        return false;
    default:return false;
    }
}
std::uint32_t NativeMenuJukebox::ButtonGuid(std::uint32_t hit)const{
    if(!package_)return 0;
    auto* o=package_->FindGuid(hit);
    while(o){
        for(unsigned row=0;row<4;++row)if(o->hash==Hash(NumberName("MOUSE_REGION_",row+1)))return o->guid;
        for(unsigned hash:{0xc0a32823u,0x73dcb662u,0xd6463100u,0x01bcfc29u})if(o->hash==hash)return o->guid;
        o=o->parent<package_->Objects().size()?&package_->Objects()[o->parent]:nullptr;
    }
    return 0;
}
std::optional<unsigned> NativeMenuJukebox::TakePreviewRequest(){return std::exchange(preview_,{});}
bool NativeMenuJukebox::DiscardPromptRequested(){return std::exchange(discardPrompt_,false);}
MainMenuTransition NativeMenuJukebox::TakeTransition(){return std::exchange(transition_,{});}
bool NativeMenuJukebox::WriteProfile(std::span<std::uint8_t> profile,std::string& error)const{
    if(profile.size()<Order+4||edited_.empty()){error="cannot write EA Trax to a truncated profile";return false;}
    if(std::equal(edited_.data()+Slots,edited_.data()+Slots+rows_.size()*8,profile.data()+Slots) &&
       Word(profile.data()+Order)==Word(edited_.data()+Order))return true;
    std::copy_n(edited_.data()+Slots,rows_.size()*8,profile.data()+Slots);
    std::copy_n(edited_.data()+Order,4,profile.data()+Order);
    if(profile.size()==NativeProfileImage::SerializedBytes && !NativeProfileImage::Sign(profile)){error="cannot sign updated EA Trax playlist";return false;}
    return true;
}
}
