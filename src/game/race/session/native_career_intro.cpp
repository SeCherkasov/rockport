#include "game/frontend/garage/native_initial_car_database.h"
#include "game/frontend/garage/native_car_performance.h"
#include "game/sim/quick_game_computation.h"
#include "game/race/session/native_career_intro.h"
#include "game/race/session/native_race_completion.h"
#include "game/race/routes/native_race_route.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/string/string.h"
#include "game/hash/md5.h"
#include "platform/game_directory.h"
#include "core/hash.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>

namespace nfs::math {unsigned RandomBelow(unsigned);}
namespace nfs::race::native {
bool ApplyNativePlayerStartupRate(const std::filesystem::path& root,unsigned rate,NativeRaceLaunch& launch,
        std::string& error) {
    attrib::NativeDrivingAttributes physics;
    if(!physics.Load(root,launch.ride.physicsKey,error))return false;
    launch.playerPerformanceOverride.reset();launch.playerUpgradeShares={};
    unsigned words[3]{};
    if(sim::BuildQuickGameRate(&rate,words)) {
        const auto packet=std::bit_cast<std::array<float,3>>(words);
        frontend::native::NativeCarPerformance performance;
        if(!performance.Load(root,error))return false;
        std::array<unsigned,8> levels;std::array<float,7> shares;
        std::string admissionError;
        if(performance.StartupRatePackage(launch.ride,packet,levels,shares,admissionError) &&
           physics.ApplyUpgradeLevels(levels,admissionError,shares)){
            launch.ride.upgrades=levels;launch.playerUpgradeShares=shares;
            launch.playerPerformanceOverride=packet;
        }
    }
    // PVehicle689820 applies flag 0x10 after the rate admission, including failure.
    if(!launch.ride.upgrades[6] && physics.MaximumUpgradeLevels()[6])launch.ride.upgrades[6]=1;
    launch.ride.hasUpgradePackage=true;launch.playerCarKey=launch.ride.physicsKey;
    return true;
}
bool ApplyNativeCareerIntroScore(const std::filesystem::path&,std::span<const std::uint8_t>,
    const NativeRaceCompletion&,std::vector<std::uint8_t>&,std::string&);
namespace {
constexpr unsigned Gameplay=0x5cea9d46u;
using Attributes=attrib::NativeAttributeAccess;
using Collection=attrib::NativeAttributeImage::Collection;

bool LoadIntroAttributes(const std::filesystem::path& root,Attributes& attributes,
                         std::string& error) {
    return attributes.image.Load(root/"GLOBAL/gameplay.bin","gpcore",error);
}

struct IntroManifest {
    std::vector<std::string> order;
    std::map<std::string,unsigned> markers;
    std::string caseFormat;
    std::string safehouseMovie;
};
bool ReadManifest(IntroManifest& manifest,std::string& error) {
    std::ifstream input(platform::BundledAssetPath("manifests/career-intro.txt"));
    if(!input){error="cannot open career-intro.txt";return false;}
    std::string line;
    while(std::getline(input,line)) {
        std::istringstream fields(line);
        std::string kind,name,extra;
        if(!(fields>>kind)||kind.front()=='#')continue;
        if(!(fields>>name)){error="truncated career intro manifest record";return false;}
        if(kind=="case_format"&&manifest.caseFormat.empty()&&!(fields>>extra)) {
            manifest.caseFormat=std::move(name);continue;
        }
        if(kind=="safehouse_activity"&&!(fields>>extra))continue;
        if(kind=="safehouse_movie" && manifest.safehouseMovie.empty() && !(fields>>extra)) {
            manifest.safehouseMovie=std::move(name);continue;
        }
        if(kind=="marker") {
            unsigned value;
            if(!(fields>>value)||(fields>>extra)||!value||value>=0x12||manifest.markers.contains(name)) {
                error="invalid career intro marker record";return false;
            }
            manifest.markers.emplace(std::move(name),value);continue;
        }
        if(kind!="event"||(fields>>extra)||manifest.order.size()>=16||
           std::find(manifest.order.begin(),manifest.order.end(),name)!=manifest.order.end()) {
            error="invalid career intro event order";return false;
        }
        manifest.order.push_back(std::move(name));
    }
    if(manifest.order.empty()||manifest.caseFormat.empty()){error="incomplete career intro manifest";return false;}
    return true;
}

unsigned Word(std::span<const std::uint8_t> bytes,std::size_t offset) {
    unsigned value;std::memcpy(&value,bytes.data()+offset,4);return value;
}
void Store(std::vector<std::uint8_t>& bytes,std::size_t offset,unsigned value) {
    std::memcpy(bytes.data()+offset,&value,4);
}
bool Sign(std::vector<std::uint8_t>& profile,std::string& error) {
    hash::Md5 digest{};
    digest.state[0]=0x67452301u;digest.state[1]=0xefcdab89u;
    digest.state[2]=0x98badcfeu;digest.state[3]=0x10325476u;
    hash::Md5Update(&digest,reinterpret_cast<const char*>(profile.data()+0x10),int(profile.size()-0x20));
    const auto* signature=hash::Md5Digest(&digest);
    if(!signature){error="cannot sign career intro profile";return false;}
    std::copy_n(signature,16,profile.end()-16);return true;
}

bool Describe(const Attributes&,const Collection&,NativeQuickRaceEvent&,std::string&);
bool Transition(const Attributes& attributes,const Collection& source,
                NativeCareerIntroTransition& output,std::string& error) {
    NativeCareerIntroTransition next;
    const unsigned key=attributes.Number(source,0x64273c71u);
    if(!key){next.action=NativeCareerIntroAction::ScriptedExit;output=std::move(next);return true;}
    const auto* collection=attributes.image.Find(Gameplay,key);
    if(!collection){error="missing career intro post-race activity";return false;}
    if(!Describe(attributes,*collection,next.activity,error))return false;
    if(!attributes.Number(*collection,0xb0a24adcu)) {
        next.nis=attributes.Text(*collection,0x54932966u);
        if(next.nis.empty()){error="post-race activity has neither race finish nor NIS";return false;}
        next.action=NativeCareerIntroAction::Nis;
    } else next.action=NativeCareerIntroAction::Race;
    output=std::move(next);return true;
}

const Collection* EventByHash(const Attributes& attributes,unsigned hash) {
    for(const auto& c:attributes.image.collections)
        if(c.owner==Gameplay) {
            const auto name=attributes.Text(c,0xa78403ecu);
            if(!name.empty()&&HashString(name.c_str())==hash)return &c;
        }
    return nullptr;
}

bool Describe(const Attributes& attributes,const Collection& collection,
              NativeQuickRaceEvent& event,std::string& error) {
    event={};
    event.collectionKey=collection.key;
    event.eventId=attributes.Text(collection,0xa78403ecu);
    event.eventHash=HashString(event.eventId.c_str());
    event.nameHash=HashString(attributes.Text(collection,0x704f72e8u).c_str());
    event.vault=attributes.Text(collection,0x93fd9fdau);
    event.binVault="gpcore";
    const auto type=attributes.Text(collection,0x0f6bcde1u);
    event.type=type=="p2p"?0:type=="circuit"?1:-1;
    const auto region=attributes.Text(collection,0xcb01e454u);
    event.region=region=="college"?0:region=="coastal"?1:region=="city"?2:-1;
    event.group=16;event.careerEvent=true;event.locked=false;
    event.laps=attributes.Number(collection,0x0ebdc165u);
    event.lengthMeters=std::bit_cast<float>(attributes.Number(collection,0x7c11c52eu));
    event.catalogFlags=(attributes.Flag(collection,0x8cb01abfu)?1u:0u)|
                       (attributes.Flag(collection,0xa4e6fcfdu)?2u:0u);
    if(!event.eventHash||event.vault.empty()||event.binVault.empty()||event.type<0) {
        error="career intro activity has no supported authored race descriptor";return false;
    }
    return true;
}
}

bool NativeCareerIntroPending(std::span<const std::uint8_t> profile) {
    return profile.size()>0x4014&&profile[0x4014]==16;
}

bool ReadNativeFirstSafehouseMovie(std::string& name,std::string& error) {
    IntroManifest manifest;
    if(!ReadManifest(manifest,error))return false;
    if(manifest.safehouseMovie.empty()){error="career intro has no safehouse movie";return false;}
    name=std::move(manifest.safehouseMovie);return true;
}

bool NativeCareerIntroRaceClaimed(std::span<const std::uint8_t> profile,bool& claimed,std::string& error) {
    IntroManifest manifest;
    std::vector<NativeRaceScore> scores;
    if(!ReadManifest(manifest,error) || !NativeQuickRaceCatalog::ReadProfileScores(profile,scores,error))
        return false;
    const auto hash=HashString(manifest.order.back().c_str());
    const auto row=std::find_if(scores.begin(),scores.end(),
        [&](const auto& score){return score.eventHash==hash;});
    claimed=row!=scores.end() && (row->flags&2u);
    return true;
}

bool PrepareNativeCareerIntroLaunch(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const frontend::native::NativePlayerCarCatalog& cars,
    NativeRaceLaunch& output,std::string& error,bool resumeFreeRoam) {
    if(resumeFreeRoam){
        bool claimed=false;
        if(!NativeCareerIntroRaceClaimed(profile,claimed,error))return false;
        if(claimed){error="safehouse resume has no pending DDay activity";return false;}
    }else if(!NativeCareerIntroPending(profile)){error="profile is outside its career prologue";return false;}
    std::vector<NativeRaceScore> scores;
    if(!NativeQuickRaceCatalog::ReadProfileScores(profile,scores,error))return false;
    IntroManifest manifest;
    if(!ReadManifest(manifest,error))return false;
    Attributes attributes;
    if(!LoadIntroAttributes(root,attributes,error))return false;
    const Collection* selected=nullptr;
    // Native FindOrClaimScore/TestOrClaim uses the first matching score row.
    for(const auto& name:manifest.order) {
        const auto hash=HashString(name.c_str());
        const auto* event=EventByHash(attributes,hash);
        if(!event||!attributes.Flag(*event,0x8cb01abfu)) {
            error="career intro queue references an absent DDay event";return false;
        }
        const auto row=std::find_if(scores.begin(),scores.end(),[&](const auto& score){return score.eventHash==hash;});
        if(row==scores.end()||!(row->flags&2u)){selected=event;break;}
    }
    if(!selected){error="all career intro races are completed; career handoff is required";return false;}
    NativeRaceLaunch launch;launch.mode=NativeDriveMode::CareerRace;
    if(!Describe(attributes,*selected,launch.event,error))return false;
    const auto preset=attributes.Text(*selected,0xc0eeb909u);
    if(preset.empty()){error="career intro has no authored player car override";return false;}
    const auto key=str::HashUpperUnsigned(preset.c_str());
    const auto ride=std::find_if(cars.Cars().begin(),cars.Cars().end(),[&](const auto& car){return car.recordKey==key;});
    if(ride==cars.Cars().end()){error="career intro preset is absent from the player garage: "+preset;return false;}
    launch.ride=*ride;launch.playerCarKey=ride->physicsKey;
    if(!frontend::native::ReadNativePresetCarRide(root,preset,launch.ride,error) ||
       !ApplyNativePlayerStartupRate(root,attributes.Number(*selected,0xfb42c0b9u),launch,error))return false;

    launch.adaptiveDifficulty=DecodeNativeCareerRating(unsigned(profile[0x4019])|unsigned(profile[0x401a])<<8);
    launch.laps=launch.event.laps;launch.catchUp=attributes.Flag(*selected,0x10db04e6u);
    launch.cops=attributes.Flag(*selected,0x3918e889u);launch.optionsInitialized=true;
    const float tod=std::bit_cast<float>(attributes.Number(*selected,0x9dff3c3du));
    if(std::isfinite(tod)&&tod>=0)launch.timeOfDay=unsigned(tod);
    NativeRaceRoute route;
    if(!route.LoadGeometry(root,launch.event,error))return false;
    launch.opponents=unsigned(route.Opponents().size());
    output=std::move(launch);error.clear();return true;
}

bool ReadNativeCareerIntroSettings(const std::filesystem::path& root,
    const NativeQuickRaceEvent& event,NativeCareerIntroSettings& output,std::string& error) {
    Attributes attributes;
    if(!LoadIntroAttributes(root,attributes,error))return false;
    const auto* collection=attributes.image.Find(Gameplay,event.collectionKey);
    if(!collection||!attributes.Flag(*collection,0x8cb01abfu)) {
        error="selected event is not a career intro race";return false;
    }
    NativeCareerIntroSettings settings;
    settings.initialPlayerSpeed=std::bit_cast<float>(attributes.Number(*collection,0x3a0e4b19u));
    settings.startTime=std::bit_cast<float>(attributes.Number(*collection,0x839602abu));
    settings.startPercent=std::bit_cast<float>(attributes.Number(*collection,0xe0d01505u));
    settings.rollingStart=attributes.Flag(*collection,0xb809d19cu);
    settings.noPostRaceScreen=attributes.Flag(*collection,0x40f9929fu);
    settings.postRaceActivity=attributes.Number(*collection,0x64273c71u);
    settings.introNis=attributes.Text(*collection,0xdec18d3eu);
    if(!std::isfinite(settings.initialPlayerSpeed)||settings.initialPlayerSpeed<0||
       !std::isfinite(settings.startTime)||settings.startTime<0||
       !std::isfinite(settings.startPercent)||settings.startPercent<0||settings.startPercent>1) {
        error="invalid authored career intro startup values";return false;
    }
    output=std::move(settings);error.clear();return true;
}

bool FindNativeCareerIntroActivity(const std::filesystem::path& root,unsigned key,
    NativeQuickRaceEvent& output,std::string& error) {
    Attributes attributes;
    if(!LoadIntroAttributes(root,attributes,error))return false;
    const auto* collection=attributes.image.Find(Gameplay,key);
    if(!collection){error="career intro post-race activity is absent";return false;}
    NativeQuickRaceEvent event;
    if(!Describe(attributes,*collection,event,error))return false;
    output=std::move(event);error.clear();return true;
}

bool PrepareNativeCareerIntroProfile(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const frontend::native::NativePlayerCarCatalog& cars,
    std::string_view alias,std::vector<std::uint8_t>& output,std::string& error) {
    constexpr std::size_t ProfileBytes=(48+0x825)*19+0x59f9;
    if(profile.size()!=ProfileBytes||!NativeCareerIntroPending(profile)) {
        error="career start requires a complete fresh career profile";return false;
    }
    if(Word(profile,0x401b)&1u){output.assign(profile.begin(),profile.end());error.clear();return true;}
    if(alias.empty()||alias.size()>7){error="career start requires its profile alias";return false;}
    IntroManifest manifest;
    if(!ReadManifest(manifest,error))return false;
    NativeRaceLaunch launch;
    if(!PrepareNativeCareerIntroLaunch(root,profile,cars,launch,error))return false;
    // GenerateCaseFileName57F770: RandomBelow(0x19B3)+0x42D. The external
    // format has two typed substitutions; do not pass untyped asset text to printf.
    const unsigned number=math::RandomBelow(0x19b3u)+0x42du;
    std::string label;
    for(std::size_t i=0;i<manifest.caseFormat.size();) {
        if(manifest.caseFormat.compare(i,2,"%d")==0){label+=std::to_string(number);i+=2;}
        else if(manifest.caseFormat.compare(i,4,"%.4s")==0){label+=alias.substr(0,4);i+=4;}
        else if(manifest.caseFormat[i]=='%'){error="unsupported career case-file format";return false;}
        else label+=manifest.caseFormat[i++];
    }
    for(char& c:label)if(c>='a'&&c<='z')c=char(c-'a'+'A');
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    // 4647E0 receives limit13. The serialized case-file field is16 bytes.
    std::fill_n(next.begin()+0x4279,16,0);
    std::copy_n(label.begin(),std::min<std::size_t>(label.size(),12),next.begin()+0x4279);
    // PrepareCareer first selects DefaultCarKey; BeginFirstRace then publishes
    // the authored M3 preset into the very same SelectedCarKey field.
    Store(next,0x4010,cars.DefaultRecordKey());
    Store(next,0x401b,Word(next,0x401b)|1u);
    Store(next,0x4010,launch.ride.recordKey);
    if(!Sign(next,error))return false;
    output=std::move(next);error.clear();return true;
}

// The common score owner calls this before publishing a winning DDay image.
// DispatchByKind5A62D0 -> Reserve576C50 stores {kind,0,1} in the first
// primary marker whose key0 is zero; a full63-row bank silently has no slot.
bool ApplyNativeCareerIntroRewards(const Attributes& attributes,unsigned eventKey,
                                  std::vector<std::uint8_t>& profile,std::string& error) {
    const auto* event=attributes.image.Find(Gameplay,eventKey);
    if(!event){error="career intro rewards require an authored event";return false;}
    unsigned count=0;attributes.Value(*event,0x50104d90u,0,&count);
    if(!count)return true;
    IntroManifest manifest;
    if(!ReadManifest(manifest,error))return false;
    constexpr std::size_t MarkerOffset=0x4289+0x12c4+57*8;
    if(profile.size()<MarkerOffset+63*12){error="truncated career marker bank";return false;}
    for(unsigned i=0;i<count;++i) {
        const auto* reward=attributes.image.Find(Gameplay,attributes.Number(*event,0x50104d90u,i));
        if(!reward){error="missing authored career intro winner reward";return false;}
        const auto name=attributes.Text(*reward,0x06a077d5u);
        const auto found=manifest.markers.find(name);
        if(found==manifest.markers.end()){error="unsupported career intro winner reward: "+name;return false;}
        for(unsigned j=0;j<63;++j) {
            const auto row=MarkerOffset+j*12;
            if(Word(profile,row))continue;
            Store(profile,row,found->second);Store(profile,row+4,0);Store(profile,row+8,1);break;
        }
    }
    return true;
}

bool ApplyNativeCareerIntroResult(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const NativeRaceCompletion& result,
    std::vector<std::uint8_t>& output,NativeCareerIntroTransition& transition,std::string& error) {
    if(profile.size()!=(48+0x825)*19+0x59f9||result.event.group!=16||result.mode!=NativeDriveMode::CareerRace) {
        error="career intro result requires its active career profile";return false;
    }
    Attributes attributes;
    if(!LoadIntroAttributes(root,attributes,error))return false;
    const auto* event=attributes.image.Find(Gameplay,result.event.collectionKey);
    if(!event||!attributes.Flag(*event,0x8cb01abfu)||
       HashString(attributes.Text(*event,0xa78403ecu).c_str())!=result.event.eventHash) {
        error="result does not belong to its authored DDay race";return false;
    }
    NativeCareerIntroTransition next;
    if(!attributes.Number(*event,0x64273c71u)) {
        next.action=NativeCareerIntroAction::ScriptedExit;next.activity=result.event;
        output.assign(profile.begin(),profile.end());transition=std::move(next);error.clear();return true;
    }
    if(result.position!=1) {
        next.action=NativeCareerIntroAction::RetryRace;next.activity=result.event;
        output.assign(profile.begin(),profile.end());transition=std::move(next);error.clear();return true;
    }
    if(!Transition(attributes,*event,next,error))return false;
    std::vector<std::uint8_t> candidate;
    if(!ApplyNativeCareerIntroScore(root,profile,result,candidate,error))return false;
    next.profileChanged=true;
    output=std::move(candidate);transition=std::move(next);error.clear();return true;
}

bool AdvanceNativeCareerIntroNis(const std::filesystem::path& root,unsigned completed,
    NativeCareerIntroTransition& output,std::string& error) {
    Attributes attributes;
    if(!LoadIntroAttributes(root,attributes,error))return false;
    const auto* activity=attributes.image.Find(Gameplay,completed);
    if(!activity||attributes.Number(*activity,0xb0a24adcu)||
       attributes.Text(*activity,0x54932966u).empty()) {
        error="NIS completion requires its authored NIS-only DDay activity";return false;
    }
    NativeCareerIntroTransition next;
    if(!Transition(attributes,*activity,next,error))return false;
    output=std::move(next);error.clear();return true;
}
}
