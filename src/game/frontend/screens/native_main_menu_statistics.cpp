#include "game/frontend/screens/native_main_menu_screen.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/attrib/vaults/gameplay_saved_block.h"
#include "game/race/database/native_quick_race_catalog.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hash.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <utility>

namespace nfs::frontend::native {
namespace {
using Bytes=std::span<const std::uint8_t>;
using Attributes=attrib::NativeAttributeAccess;
constexpr unsigned Gameplay=0x5cea9d46u;
constexpr unsigned CarOffset=0x10+0x59f9+4+0x20+0xf0+0x84;
unsigned Word(Bytes b,std::size_t at){unsigned v;std::memcpy(&v,b.data()+at,4);return v;}
unsigned Half(Bytes b,std::size_t at){return b[at]|unsigned(b[at+1])<<8;}
unsigned char Truncate(double value){return static_cast<unsigned char>(math::IntegerConversion::ToInt32(value));}

bool LoadGameplay(const std::filesystem::path& root,Attributes& a,std::string& error){
    if(!a.image.Load(root/"GLOBAL/gameplay.bin","gpcore",error))return false;
    std::vector<std::string> vaults;
    for(const auto& c:a.image.collections)if(c.owner==Gameplay){
        const unsigned bin=a.Number(c,0x6ce23062u);
        const auto name=a.Text(c,0x93fd9fdau);
        if(bin>=1&&bin<=21&&!name.empty()&&name!="gpcore"&&
           std::find(vaults.begin(),vaults.end(),name)==vaults.end())vaults.push_back(name);
    }
    for(const auto& vault:vaults){attrib::NativeAttributeImage image;
        if(!image.Load(root/"GLOBAL/gameplay.bin",vault,error))return false;
        a.Append(std::move(image));}
    return true;
}

unsigned Infractions(Bytes profile){
    const auto cars=profile.subspan(CarOffset,0x8cc8);
    unsigned total=0;
    // 5999F0 -> 590430 -> 580E60: two WORD-wrapped banks, including
    // the history of sold vehicles, and the admitted live career rows.
    for(unsigned bank=0;bank<2;++bank){
        unsigned short saved=0;
        for(unsigned i=0;i<8;++i)saved=static_cast<unsigned short>(saved+Half(cars,0x8ca8+bank*16+i*2));
        total+=saved;
        for(unsigned i=0;i<200;++i){
            const unsigned slot=i*20,flags=Word(cars,slot+12)&0x000f0002u;
            const unsigned index=cars[slot+17];
            if(Word(cars,slot)==0xffffffffu||!(flags&0xffff0000u)||!(flags&0xffffu)||index>25)continue;
            const unsigned row=0x8728+index*0x38;
            if(cars[row]==0xff)continue;
            unsigned short value=0;
            for(unsigned j=0;j<8;++j)value=static_cast<unsigned short>(value+Half(cars,row+0x18+bank*16+j*2));
            total+=value;
        }
    }
    return total;
}

struct Completion {unsigned char game=0,career=0,rapSheet=0,challenges=0,total=0,complete=0;};
struct StatisticsTemplates {
    std::filesystem::path root;
    std::vector<unsigned> career,challenge;
    std::array<std::vector<float>,10> thresholds;
    bool ready=false;
};
bool LoadTemplates(const std::filesystem::path& root,StatisticsTemplates& result,std::string& error){
    Attributes a;if(!LoadGameplay(root,a,error))return false;
    StatisticsTemplates next;next.root=root;
    // MeasureCompletion 5A87E0: both authored lists, including bin 16.
    for(unsigned tier=1;tier<=16;++tier){
        const auto bin=std::find_if(a.image.collections.begin(),a.image.collections.end(),[&](const auto& c){return c.owner==Gameplay&&a.Number(c,0x6ce23062u)==tier;});
        if(bin==a.image.collections.end()){error="missing statistics career bin";return false;}
        for(unsigned list:{0xd5a174aau,0xa7ef40efu}){
            unsigned count=0;a.Value(*bin,list,0,&count);
            for(unsigned i=0;i<count;++i){
                const auto* event=a.image.Find(Gameplay,a.Number(*bin,list,i));
                if(!event){error="missing statistics career event";return false;}
                next.career.push_back(HashString(a.Text(*event,0xa78403ecu).c_str()));
            }
        }
    }
    // 5A88A3 counts ChallengeSeries races, rather than garage vehicles.
    // ReadFlag5FC180 is IsChallengeSeries (1C650104); 5FC1F0 is CE.
    // cFrontendDatabase599490 sets the Black Edition admission flag from
    // the installed INGAMEC bundle before MeasureCompletion sees it.
    const bool collectors=std::filesystem::exists(root/"GLOBAL/INGAMEC.BUN");
    for(const auto& c:a.image.collections)if(c.owner==Gameplay&&a.Flag(c,0x1c650104u)&&
            (collectors||!a.Flag(c,0x637584feu))){
        const auto id=a.Text(c,0xa78403ecu);
        if(id.empty()||id=="19.8.31")continue;
        next.challenge.push_back(HashString(id.c_str()));
    }
    Attributes frontend;
    if(!frontend.image.Load(root/"GLOBAL/FE_ATTRIB.bin","frontend",error))return false;
    const char* names[]{"pursuit_length","cops_involved","cops_damaged","cops_destroyed","tire_spikes_dodged","roadblocks_dodged","helis_involved","cost_to_state","total_infractions","bounty"};
    for(unsigned stat=0;stat<10;++stat){
        const auto* collection=frontend.image.Find(0x85885722u,HashString(names[stat]));
        unsigned count=0;if(collection)frontend.Value(*collection,0xf9a7d5f7u,0,&count);
        if(count==15)for(unsigned i=0;i<count;++i)next.thresholds[stat].push_back(
            std::bit_cast<float>(frontend.Number(*collection,0xf9a7d5f7u,i)));
    }
    next.ready=true;result=std::move(next);return true;
}
bool Measure(const std::filesystem::path& root,Bytes profile,Completion& out,std::string& error){
    if(profile.size()!=(48+0x825)*19+0x59f9){error="main menu statistics require a complete profile";return false;}
    // Packs are immutable during a frontend session. Retain only their small
    // derived lists, not a copy of every vault's complete byte arena.
    static StatisticsTemplates templates;
    if((!templates.ready||templates.root!=root)&&!LoadTemplates(root,templates,error))return false;
    std::vector<race::native::NativeRaceScore> scores;
    if(!race::native::NativeQuickRaceCatalog::ReadProfileScores(profile,scores,error))return false;
    const auto claimed=[&](unsigned key,unsigned mask){
        for(const auto& score:scores)if(score.eventHash==key)return (score.flags&mask)!=0;
        return false;
    };
    unsigned tierHits=0;
    for(unsigned key:templates.career)tierHits+=claimed(key,2);
    for(unsigned key:templates.challenge){++out.total;out.complete+=claimed(key,1);}
    const auto block=profile.subspan(16,0x4000);
    attrib::GameplaySavedHeader h;std::memcpy(&h,block.data(),sizeof h);
    if(h.magic!=0x656d6147u||h.version!=8){error="invalid gameplay block for statistics";return false;}
    std::size_t at=sizeof h;
    const auto advance=[&](std::uint64_t size){size=(size+15)&~std::uint64_t(15);if(size>block.size()-at)return false;at+=std::size_t(size);return true;};
    for(unsigned i=0;i<h.states;++i)if(block.size()-at<8||!advance(std::uint64_t(Word(block,at+4))+8)){error="truncated statistics gameplay states";return false;}
    if(!advance(h.timers*32ull)||!advance(h.milestoneInfo*16ull)||h.milestones>(block.size()-at)/20){error="truncated statistics milestones";return false;}
    unsigned recordHits=0;
    for(unsigned i=0;i<h.milestones;++i)recordHits+=block[at+i*20+8]==4;
    unsigned bounty=0;if(!ReadNativeCareerBounty(profile,bounty,error))return false;
    unsigned room=0;
    for(unsigned stat=0;stat<10;++stat){
        const auto& thresholds=templates.thresholds[stat];
        unsigned level=16;
        if(thresholds.size()==15){
            const auto current=std::bit_cast<int>(stat==8?Infractions(profile):stat==9?bounty:
                Word(profile,CarOffset+0x8cc8+1+0xb44+stat*4));
            for(unsigned i=0;i<thresholds.size();++i){
                const float value=thresholds[i];
                const int threshold=math::IntegerConversion::ToInt32(stat==0?double(value)*4000.0+0.5:double(value));
                if(current>=threshold){level=i+1;break;}
            }
        }
        if(level<=15)room+=15-level;
    }
    // 5A89C6..5A8A6F truncates each percentage before weighting it.
    out.rapSheet=Truncate(double(room)*0.0071428571827709675f*100.0f);
    out.career=Truncate(double(recordHits+tierHits)/double(h.milestones+templates.career.size())*100.0f);
    out.challenges=Truncate(double(out.complete)/double(out.total)*100.0f);
    out.game=Truncate(double(out.challenges)*0.2+double(out.rapSheet)*0.1+double(out.career)*0.7);
    return true;
}
}

bool ReadNativeCareerCompletion(const std::filesystem::path& root,
        std::span<const std::uint8_t> profile,unsigned& percent,std::string& error){
    Completion counts;
    if(!Measure(root,profile,counts,error))return false;
    percent=counts.career;
    return true;
}

bool MainMenuScreen::RefreshProfile(const std::filesystem::path& root,
        std::span<const std::uint8_t> profile,unsigned language,std::string& error){
    if(!package_){error="main menu statistics have no package";return false;}
    Completion counts;if(!Measure(root,profile,counts,error))return false;
    const auto publish=[&](const char* name,std::string value){
        auto* object=package_->FindHash(NativePackageRegistry::NameHash(name));
        if(!object)return false;
        const std::u16string text(value.begin(),value.end());
        const auto visit=[&](auto&& self,NativeObject& o)->void{
            if(o.kind==2){o.text=text;o.textHash=0xffffffffu;o.flags|=0x00400002u;}
            for(unsigned child:o.children)self(self,package_->Objects()[child]);
        };visit(visit,*object);return true;
    };
    const std::string suffix=language==7||language==13||language==1||language==2||language==6?" %":"%";
    if(!publish("GAME_COMPLETED_DATA",std::to_string(counts.game)+suffix)||
       !publish("CAREER_COMPLETED_DATA",std::to_string(counts.career)+suffix)||
       !publish("RAP_SHEET_ITEMS_DATA_2",std::to_string(counts.rapSheet)+suffix)||
       !publish("CHALLENGE_SERIES_DATA_1",std::to_string(counts.complete)+"/"+std::to_string(counts.total))||
       !publish("CHALLENGE_SERIES_DATA_2",std::to_string(counts.challenges)+suffix)){
        error="main menu statistics are missing authored fields";return false;
    }
    if(auto* object=package_->FindHash(NativePackageRegistry::NameHash("RAP_SHEET_ITEMS_DATA_1"))){
        const auto hide=[&](auto&& self,NativeObject& o)->void{o.flags|=0x02400001u;for(auto child:o.children)self(self,package_->Objects()[child]);};
        hide(hide,*object);
    }
    return true;
}
}
