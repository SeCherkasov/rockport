#include "game/frontend/screens/native_menu_credits.h"
#include "game/frontend/packages/native_package_registry.h"
#include <algorithm>
#include <fstream>
#include <limits>
#include <utility>
namespace nfs::frontend::native {
namespace {
unsigned Hash(std::string_view text){return NativePackageRegistry::NameHash(text);}
void Hide(NativePackage& p,NativeObject& o){o.flags|=0x02400001u;for(auto i:o.children)Hide(p,p.Objects()[i]);}
}
bool NativeMenuCredits::Load(const std::filesystem::path& path,std::string& error){
    std::ifstream input(path,std::ios::binary);std::vector<unsigned char> bytes(std::istreambuf_iterator<char>(input),{});
    if(!input||bytes.size()<4||(bytes.size()&1u)){error="invalid UTF-16 credits file: "+path.string();return false;}
    const bool little=bytes[0]==0xff&&bytes[1]==0xfe;
    if(!little&&!(bytes[0]==0xfe&&bytes[1]==0xff)){error="credits file has no Unicode byte-order marker";return false;}
    std::vector<char16_t> data;
    for(std::size_t i=2;i<bytes.size();i+=2){const auto unit=little?unsigned(bytes[i])|(unsigned(bytes[i+1])<<8):(unsigned(bytes[i])<<8)|bytes[i+1];data.push_back(unit==10||unit==13?0:static_cast<char16_t>(unit));}
    if(data.empty())return false;data.back()=0;
    // UnicodeFile::Wrap(45): break only on a remembered non-leading space,
    // preserving deliberate whitespace rows and the native scan distance.
    for(std::size_t p=0;p<data.size();) {
        while(p<data.size()&&!data[p])++p;if(p==data.size())break;
        int column=0;std::size_t space=std::numeric_limits<std::size_t>::max();
        for(;p<data.size()&&data[p];++p){++column;
            if(column>1&&data[p]==u' '&&p&&data[p-1]!=u' ')space=p;
            if(column>=45&&space!=std::numeric_limits<std::size_t>::max()){
                while(space<data.size()&&data[space]==u' ')data[space++]=0;
                column=static_cast<int>(p)-static_cast<int>(space);space=std::numeric_limits<std::size_t>::max();
            }
        }
    }
    std::vector<std::u16string> lines;
    for(std::size_t p=0;p<data.size();) {while(p<data.size()&&!data[p])++p;const auto start=p;while(p<data.size()&&data[p])++p;if(p>start)lines.emplace_back(data.begin()+start,data.begin()+p);}
    if(lines.empty()){error="empty credits file: "+path.string();return false;}
    lines_=std::move(lines);textPath_=path;return true;
}
bool NativeMenuCredits::BindPackage(NativePackage& p,const std::filesystem::path& root,const NativeLanguageSelection& language,std::string& error,bool northAmerica,bool endGame){
    if(p.Hash()!=Hash("Credits.fng")){error="menu credits requires Credits.fng";return false;}
    auto* area=p.FindHash(Hash("CreditsArea"));
    if(!area||area->kind!=2||!area->children.empty()){error="Credits.fng has no authored text template";return false;}
    const unsigned areaGuid=area->guid;
    std::string name=language.file.stem().string();for(auto& c:name)if(c>='a'&&c<='z')c-=32;
    if(language.key==0)name=northAmerica?"NA_ENGLISH":"UK_ENGLISH";
    if(!Load(root/"CREDITS"/(name+".TXT"),error))return false;
    package_=&p;template_=areaGuid;next_=emitted_=0;parked_=0;rolling_=true;leaving_=false;
    live_.clear();free_.clear();events_.clear();transition_={};error_.clear();
    // CreditsScreen's normal-menu constructor suppresses the end-game plate.
    endGame_=endGame;
    if(auto* plate=p.FindHash(endGame?0x0bf41045u:0xeb4cf244u))Hide(p,*plate);
    area=p.FindGuid(template_);area->flags|=0x02400001u;
    events_.push_back({endGame?0x3111b806u:0x8cb81f09u});error.clear();return true;
}
void NativeMenuCredits::AdvanceLine(){
    if(!rolling_||leaving_||lines_.empty())return;
    const unsigned recycled=free_.empty()?0:free_.back();if(recycled)free_.pop_back();
    const unsigned guid=package_->CloneLeaf(template_,recycled);
    if(!guid){error_="cannot clone CreditsArea text leaf";return;}
    auto* node=package_->FindGuid(guid);node->text=lines_[next_];node->textHash=0;
    node->flags|=0x00400002u;next_=(next_+1)%lines_.size();++emitted_;
    if(!node->SelectScript(Hash(endGame_?"RollCredit_ENDGAME":"RollCredit"))){error_="CreditsArea has no authored roll timeline";package_->RetireLeaf(guid);free_.push_back(guid);return;}
    live_.push_back(guid);
}
void NativeMenuCredits::Retire(unsigned guid){const auto it=std::find(live_.begin(),live_.end(),guid);if(it==live_.end())return;if(package_->RetireLeaf(guid))free_.push_back(guid);live_.erase(it);}
void NativeMenuCredits::Finish(){rolling_=false;for(auto guid:live_)package_->RetireLeaf(guid);live_.clear();lines_.clear();transition_={endGame_?"RapSheetLogin_ENDGAME.fng":"MainMenu_Sub.fng"};}
bool NativeMenuCredits::HandleMessage(MainMenuEvent event){
    if(!package_)return false;
    switch(event.message){
    case 0x35f8620bu:return true; // Load was completed before publishing the constructor event.
    case 0xe6e946b8u:AdvanceLine();return true;
    case 0x29161540u:parked_=static_cast<unsigned>(event.first);Retire(parked_);parked_=0;return true;
    case 0xc98356bau:if(parked_){Retire(parked_);parked_=0;}return true;
    case 0x911ab364u:case 0x406415e3u:case 0x0c407210u:
        if(!leaving_){leaving_=true;events_.push_back({0x587c018bu});}return true;
    case 0xe1fde1d1u:if(leaving_)Finish();return true;
    default:return false;
    }
}
MainMenuTransition NativeMenuCredits::TakeTransition(){return std::exchange(transition_,{});}
}
