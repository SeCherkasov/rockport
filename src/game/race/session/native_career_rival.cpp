#include "game/race/session/native_career_rival.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/hash/md5.h"
#include <algorithm>
#include <cstring>

namespace nfs::race::native {
namespace {
constexpr unsigned Gameplay=0x5cea9d46u,ProfileBytes=(48+0x825)*19+0x59f9;
unsigned Word(std::span<const std::uint8_t> p,unsigned at){unsigned v;std::memcpy(&v,p.data()+at,4);return v;}
void Store(std::vector<std::uint8_t>& p,unsigned at,unsigned v){std::memcpy(p.data()+at,&v,4);}
bool Sign(std::vector<std::uint8_t>& p,std::string& error){
    hash::Md5 md5{};md5.state[0]=0x67452301u;md5.state[1]=0xefcdab89u;
    md5.state[2]=0x98badcfeu;md5.state[3]=0x10325476u;
    hash::Md5Update(&md5,reinterpret_cast<const char*>(p.data()+16),int(p.size()-32));
    const auto* digest=hash::Md5Digest(&md5);
    if(!digest){error="cannot sign rival challenge profile";return false;}
    std::copy_n(digest,16,p.end()-16);return true;
}
}
bool ReadNativeRivalChallenge(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
    const NativeQuickRaceCatalog& catalog,unsigned rival,NativeRivalChallenge& output,std::string& error){
    if(profile.size()!=ProfileBytes || !rival || rival>15 || !profile[0x4014] || profile[0x4014]>15){
        error="rival challenge requires an active blacklist career";return false;
    }
    attrib::NativeAttributeAccess a;
    if(!a.image.Load(root/"GLOBAL/gameplay.bin","gpcore",error))return false;
    const attrib::NativeAttributeImage::Collection* bin=nullptr;
    for(const auto& c:a.image.collections)if(c.owner==Gameplay && a.Number(c,0x6ce23062u)==rival){
        unsigned count=0;a.Value(c,0xd5a174aau,0,&count);if(count){bin=&c;break;}
    }
    if(!bin){error="blacklist rival has no authored challenge list";return false;}
    NativeRivalChallenge next;next.rival=rival;
    next.requiredWins=a.Number(*bin,0xd617fedcu);
    next.requiredMilestones=a.Number(*bin,0x6dd4b98bu);
    next.requiredBounty=a.Number(*bin,0xd3657d92u);
    std::array<NativeCareerBinProgress,16> progress;
    if(!ReadNativeCareerBinProgress(profile,progress,error) ||
       !frontend::native::ReadNativeCareerBounty(profile,next.bounty,error))return false;
    next.wins=progress[rival].wins;next.milestones=progress[rival].milestones;
    // check_rival compares all three requirements; RefreshChallenge also
    // rejects a past rival or the profile's challenge lock flag (bit14).
    next.requirementsMet=next.wins>=next.requiredWins && next.milestones>=next.requiredMilestones && next.bounty>=next.requiredBounty;
    next.available=next.requirementsMet && rival==profile[0x4014] && !(Word(profile,0x401b)&0x4000u);
    unsigned count=0;a.Value(*bin,0xd5a174aau,0,&count);
    for(unsigned i=0;i<count;++i){
        const unsigned key=a.Number(*bin,0xd5a174aau,i);
        const auto entries=catalog.Events();
        const auto found=std::find_if(entries.begin(),entries.end(),[&](const auto& e){return e.group==int(rival)&&e.collectionKey==key;});
        if(found==entries.end()){error="rival challenge race is absent from its resource catalog";return false;}
        next.races.push_back(*found);
    }
    std::vector<NativeRaceScore> scores;
    if(!NativeQuickRaceCatalog::ReadProfileScores(profile,scores,error))return false;
    next.completed=std::all_of(next.races.begin(),next.races.end(),[&](const auto& race){
        const auto* score=FindNativeRaceScore(scores,race.eventHash);
        return score && (score->flags&2u);
    });
    const bool unlocked=std::any_of(next.races.begin(),next.races.end(),[&](const auto& race){
        const auto* score=FindNativeRaceScore(scores,race.eventHash);
        return score && (score->flags&8u) && !(score->flags&2u);
    });
    next.available=next.available&&!next.completed&&unlocked;
    output=std::move(next);error.clear();return true;
}
bool UnlockNativeCareerRival(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
    const NativeQuickRaceCatalog& catalog,std::vector<std::uint8_t>& output,std::string& error){
    if(profile.size()!=ProfileBytes){error="rival guard requires a complete career profile";return false;}
    if(profile[0x4014]<1||profile[0x4014]>15){output.assign(profile.begin(),profile.end());error.clear();return true;}
    NativeRivalChallenge challenge;
    if(!ReadNativeRivalChallenge(root,profile,catalog,profile[0x4014],challenge,error))return false;
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    if(challenge.requirementsMet){
        const unsigned count=Word(next,0x4289);
        if(count>300){error="invalid rival unlock score table";return false;}
        for(const auto& race:challenge.races){
            unsigned at=0;
            for(unsigned i=0;i<count;++i){const unsigned row=0x428d+i*16;
                if(Word(next,row)==race.eventHash){at=row;break;}
                if(!at&&!Word(next,row))at=row;
            }
            if(!at){error="no score slot for earned rival unlock";return false;}
            Store(next,at,race.eventHash);
            // RaceActivityTransitions::CommitUnlock612140 always sets8;
            // the authored bit14 suppresses4, independently of won bit2.
            const unsigned bits=(race.catalogFlags&2u)?8u:12u;
            Store(next,at+4,Word(next,at+4)|bits);
        }
        if(!Sign(next,error))return false;
    }
    output=std::move(next);error.clear();return true;
}
bool PrepareNativeRivalChallenge(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
    const NativeQuickRaceCatalog& catalog,unsigned rival,std::vector<std::uint8_t>& output,
    NativeQuickRaceEvent& first,std::string& error){
    NativeRivalChallenge challenge;
    if(!ReadNativeRivalChallenge(root,profile,catalog,rival,challenge,error))return false;
    if(!challenge.available || challenge.races.empty()){error="blacklist rival requirements are not met";return false;}
    const unsigned count=Word(profile,0x4289);
    if(count>300){error="invalid rival challenge score table";return false;}
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    for(const auto& race:challenge.races){
        unsigned slot=0;
        for(unsigned i=0;i<count;++i){const unsigned at=0x428d+i*16;
            if(Word(next,at)==race.eventHash){slot=at;break;}
            if(!slot&&!Word(next,at))slot=at;
        }
        if(!slot){error="rival challenge score table is full";return false;}
        Store(next,slot,race.eventHash);Store(next,slot+4,(Word(next,slot+4)|8u)&~2u);
    }
    if(!Sign(next,error))return false;
    first=challenge.races.front();output=std::move(next);error.clear();return true;
}
}

#include "game/race/routes/native_race_route.h"
#include "game/frontend/garage/native_initial_car_database.h"
#include "game/frontend/career/rival_reward_catalog.h"
#include "game/math/scalar/random.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/string/string.h"
#include <bit>
#include <cmath>

namespace nfs::race::native {
bool ApplyNativeCareerRivalScore(const std::filesystem::path&,std::span<const std::uint8_t>,
    const NativeRaceCompletion&,std::vector<std::uint8_t>&,std::string&);
namespace {
bool ReadRewards(const attrib::NativeAttributeAccess& a,const attrib::NativeAttributeImage::Collection& event,
    unsigned rival,std::vector<NativeRivalReward>& output,std::string& error){
    unsigned count=0;a.Value(event,0x50104d90u,0,&count);
    if(count>6){error="rival reward list exceeds the original six secondary markers";return false;}
    std::vector<NativeRivalReward> picks;
    for(unsigned i=0;i<count;++i){
        const auto* reward=a.image.Find(Gameplay,a.Number(event,0x50104d90u,i));
        if(!reward){error="missing authored rival reward event";return false;}
        const auto type=a.Text(*reward,0x06a077d5u),part=a.Text(*reward,0x3c2fdaabu);
        NativeRivalReward pick{frontend::RivalRewardCatalog::Kind(type.c_str(),part.c_str()),0};
        if(!pick.kind)continue; // DispatchByKind5A62D0 ignores unclassified records.
        if(pick.kind==19){
            const float cash=std::bit_cast<float>(a.Number(*reward,0xab0179f4u));
            if(!std::isfinite(cash)||cash<0){error="invalid rival cash marker";return false;}
            pick.amount=unsigned(math::IntegerConversion::ToInt32(cash));
        }else if(pick.kind==18){
            // DispatchByKind5A62D0 formats the original "BL%d" preset key.
            pick.amount=str::HashUpperUnsigned(("BL"+std::to_string(rival)).c_str());
        }
        picks.push_back(pick);
    }
    // CollectRewardPicks precedes ShuffleRewardPicks: hidden bonus cards,
    // then visual, appearance and performance groups. Only the first three
    // hidden cards are shuffled (three RandomBelow3 swaps), not all six.
    const auto group=[](unsigned kind){return kind>=17?0:kind>=13?1:kind>=8?2:3;};
    std::stable_sort(picks.begin(),picks.end(),[&](auto x,auto y){return group(x.kind)<group(y.kind);});
    if(picks.size()>=3)for(unsigned i=0;i<3;++i)std::swap(picks[i],picks[math::RandomBelow(3)]);
    output=std::move(picks);return true;
}
}
bool PrepareNativeRivalRaceLaunch(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const frontend::native::NativePlayerCarCatalog& cars,
    const NativeQuickRaceCatalog& catalog,unsigned eventHash,NativeRaceLaunch& output,std::string& error){
    NativeRivalChallenge challenge;
    if(profile.size()!=ProfileBytes || !ReadNativeRivalChallenge(root,profile,catalog,profile[0x4014],challenge,error))return false;
    if(!challenge.available){error="blacklist challenge requirements are not met";return false;}
    std::vector<NativeRaceScore> scores;
    if(!NativeQuickRaceCatalog::ReadProfileScores(profile,scores,error))return false;
    const auto current=std::find_if(challenge.races.begin(),challenge.races.end(),[&](const auto& race){
        const auto* score=FindNativeRaceScore(scores,race.eventHash);
        return !score || !(score->flags&2u);
    });
    if(current==challenge.races.end()||current->eventHash!=eventHash){error="rival race is not the next activity in the authored series";return false;}
    const auto* accepted=FindNativeRaceScore(scores,eventHash);
    if(!accepted || !(accepted->flags&8u)){
        error="rival challenge has not been accepted";return false;
    }
    NativeRaceLaunch launch;
const auto selected=std::find_if(cars.Cars().begin(),cars.Cars().end(),[&](const auto& car){return car.recordKey==Word(profile,0x4010);});
if(selected==cars.Cars().end()){error="rival challenge requires its saved career car";return false;}
launch.ride=*selected;launch.playerCarKey=selected->physicsKey;launch.careerBin=profile[0x4014];
launch.adaptiveDifficulty=DecodeNativeCareerRating(unsigned(profile[0x4019])|unsigned(profile[0x401a])<<8);

    launch.mode=NativeDriveMode::CareerRace;launch.spawn.reset();launch.event=*current;launch.event.locked=false;
    NativeRaceRoute route;if(!route.LoadGeometry(root,*current,error))return false;
    const auto& a=route.Attributes();const auto* event=a.image.Find(Gameplay,current->collectionKey);
    if(!event||!a.Flag(*event,0xff5ee5d6u)){error="rival activity has no boss race flag";return false;}
    launch.laps=current->laps;launch.opponents=unsigned(route.Opponents().size());
    launch.catchUp=a.Flag(*event,0x10db04e6u);launch.cops=a.Flag(*event,0x3918e889u);
    launch.optionsInitialized=true;
    const float tod=std::bit_cast<float>(a.Number(*event,0x9dff3c3du));
    if(std::isfinite(tod)&&tod>=0)launch.timeOfDay=unsigned(tod);
    output=std::move(launch);error.clear();return true;
}
bool ApplyNativeRivalRaceResult(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
    const NativeQuickRaceCatalog& catalog,const NativeRaceCompletion& result,
    std::vector<std::uint8_t>& output,NativeRivalOutcome& outcome,std::string& error){
    NativeRivalChallenge challenge;
    if(profile.size()!=ProfileBytes||!ReadNativeRivalChallenge(root,profile,catalog,profile[0x4014],challenge,error))return false;
    if(!challenge.available||result.mode!=NativeDriveMode::CareerRace||!result.position){error="rival outcome requires an active earned challenge";return false;}
    std::vector<NativeRaceScore> scores;if(!NativeQuickRaceCatalog::ReadProfileScores(profile,scores,error))return false;
    auto current=std::find_if(challenge.races.begin(),challenge.races.end(),[&](const auto& race){
        const auto* score=FindNativeRaceScore(scores,race.eventHash);
        return !score || !(score->flags&2u);
    });
    if(current==challenge.races.end()||current->eventHash!=result.event.eventHash||current->collectionKey!=result.event.collectionKey){
        error="rival outcome does not match the pending series activity";return false;
    }
    const auto* accepted=FindNativeRaceScore(scores,current->eventHash);
    if(!accepted || !(accepted->flags&8u)){
        error="rival outcome precedes challenge acceptance";return false;
    }
    NativeRivalOutcome next;
    if(result.position!=1){
        next.defeated=true;
        std::vector<std::uint8_t> changed;
        if(!ApplyNativeCareerRivalScore(root,profile,result,changed,error))return false;
        output=std::move(changed);outcome=std::move(next);error.clear();return true;
    }
    NativeRaceRoute route;if(!route.LoadGeometry(root,*current,error))return false;
    const auto& a=route.Attributes();const auto* event=a.image.Find(Gameplay,current->collectionKey);
    if(!event||!a.Flag(*event,0xff5ee5d6u)){error="rival outcome has no boss race owner";return false;}
    const unsigned post=a.Number(*event,0x64273c71u);
    const auto following=std::next(current);
    if(following!=challenge.races.end()){
        if(post!=following->collectionKey){error="rival series differs from its authored PostRaceActivity";return false;}
        next.nextRace=*following;
    }else{
        if(post){error="rival finale requires another post-race activity owner";return false;}
        if(!ReadRewards(a,*event,challenge.rival,next.rewards,error))return false;
        next.completed=true;
        next.finalPursuit=a.Flag(*event,0x4393f69bu)&&result.epicEndingComplete;
    }
    std::vector<std::uint8_t> changed;
    if(!ApplyNativeCareerRivalScore(root,profile,result,changed,error))return false;
    output=std::move(changed);outcome=std::move(next);error.clear();return true;
}
bool ApplyNativeCareerPresetAward(std::span<const std::uint8_t> profile,
    const frontend::native::NativePlayerCarRide& ride,unsigned& created,
    std::vector<std::uint8_t>& output,std::string& error){
    if(profile.size()!=ProfileBytes){error="preset award requires a complete career profile";return false;}
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    const auto storeHalf=[&](unsigned at,unsigned value){next[at]=value;next[at+1]=value>>8;};
        constexpr unsigned cars=0x10+0x59f9+4+0x20+0xf0+0x84;
        unsigned record=200,wide=75,career=25,owned=0;
        for(unsigned i=0;i<200;++i){const unsigned at=cars+i*20;
            if(Word(profile,at)==0xffffffffu){if(record==200)record=i;}
            else if((Word(profile,at+12)&0xf0002u)==0xf0002u)++owned;
        }
        for(unsigned i=0;i<75;++i)if(profile[cars+0xfa0+i*0x198+0x194]==0xff){wide=i;break;}
        for(unsigned i=0;i<25;++i)if(profile[cars+0x8728+i*0x38]==0xff){career=i;break;}
        if(record==200||wide==75||career==25||owned>=25){error="rival pink slip cannot allocate a career record";return false;}
        const unsigned at=cars+record*20,row=cars+0xfa0+wide*0x198,history=cars+0x8728+career*0x38;
        Store(next,at,record);Store(next,at+4,ride.frontendKey);Store(next,at+8,ride.physicsKey);
        Store(next,at+12,0xf0042u);next[at+16]=wide;next[at+17]=career;
        for(unsigned i=0;i<ride.parts.size();++i)storeHalf(row+i*2,unsigned(ride.parts[i]));
        std::fill_n(next.begin()+row+0x118,0x7c,0);
        for(unsigned i=0;i<8;++i)Store(next,row+0x118+i*4,ride.upgrades[i]);
        Store(next,row+0x190,ride.recordKey);next[row+0x194]=wide;
        next[history]=career;next[history+2]=3;
        std::fill(next.begin()+history+3,next.begin()+history+10,0);
        std::fill(next.begin()+history+0xc,next.begin()+history+0x38,0);
    if(!Sign(next,error))return false;
    created=record;output=std::move(next);error.clear();return true;
}
bool ApplyNativeRivalReward(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
    const NativeRivalReward& reward,std::vector<std::uint8_t>& output,std::string& error){
    if(profile.size()!=ProfileBytes||!reward.kind||reward.selected){error="invalid rival marker selection";return false;}
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    const auto storeHalf=[&](unsigned at,unsigned value){next[at]=value;next[at+1]=value>>8;};
    if(reward.kind==19)Store(next,0x4015,Word(next,0x4015)+reward.amount);
    else if(reward.kind==18){
        frontend::native::NativePlayerCarRide ride;
        // MarkerScreen starts after EEnterBin, hence the defeated rival is +1.
        const auto name="BL"+std::to_string(unsigned(profile[0x4014])+1);
        if(str::HashUpperUnsigned(name.c_str())!=reward.amount ||
           !frontend::native::ReadNativePresetCarRide(root,name,ride,error))return false;
        unsigned created;
        if(!ApplyNativeCareerPresetAward(profile,ride,created,next,error))return false;
    }else{
        if(!frontend::RivalRewardCatalog::Find(reward.kind)){error="unknown rival primary marker";return false;}
        constexpr unsigned markers=0x4289+0x12c4+57*8;
        // ApplySelectedReward accepts the pick even when Reserve576C50
        // reaches the end of the 63 primary records without a free slot.
        for(unsigned i=0;i<63;++i){
            const auto at=markers+i*12;
            if(Word(profile,at))continue;
            Store(next,at,reward.kind);Store(next,at+4,reward.amount);Store(next,at+8,1);
            break;
        }
    }
    if(!Sign(next,error))return false;
    output=std::move(next);error.clear();return true;
}
}
