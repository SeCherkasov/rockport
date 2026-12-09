#include "platform/game_directory.h"
#include "game/race/database/native_quick_race_catalog.h"

#include "core/hash.h"
#include "game/attrib/images/native_attribute_access.h"

#include <algorithm>
#include <bit>
#include <fstream>
#include <sstream>
#include <unordered_map>

namespace nfs::race::native {
namespace {
using Image=attrib::NativeAttributeImage;
using Collection=Image::Collection;
constexpr std::uint32_t Gameplay=0x5cea9d46u;
std::uint32_t Word(std::span<const std::uint8_t> bytes,std::size_t p) {
    return std::uint32_t(bytes[p]) | (std::uint32_t(bytes[p+1])<<8) |
        (std::uint32_t(bytes[p+2])<<16) | (std::uint32_t(bytes[p+3])<<24);
}
// Serialized Collection::FindEntry and Array::ElementPointer. Relocations are
// resolved by NativeAttributeImage; no 32-bit pointers enter the native owner.
using Attributes=attrib::NativeAttributeAccess;
bool IsRace(const Attributes& a,const Collection& c) {
    if(c.owner!=Gameplay || a.Flag(c,0x3e9156cau)) return false;
    auto parent=c.parent;
    for(unsigned depth=0;parent && depth<1024;++depth) {
        if(parent==0xd1e66b67u) return true;
        const auto* next=a.image.Find(Gameplay,parent);
        if(!next) return false;
        parent=next->parent;
    }
    return false;
}

int RaceType(const std::string& type) {
    constexpr const char* names[]={"p2p","circuit","drag","knockout","tollbooth",
        "speedtrap","checkpointrace","cashgrab","challenge","speedtrapjump","milestonejump"};
    for(unsigned i=0;i<std::size(names);++i) if(type==names[i]) return i;
    return -1;
}
int Region(const std::string& region) {
    if(region=="college") return 0;
    if(region=="coastal") return 1;
    if(region=="city") return 2;
    return -1;
}
bool Contains(const std::vector<std::uint32_t>& values,std::uint32_t key) {
    return std::find(values.begin(),values.end(),key)!=values.end();
}
}

bool NativeQuickRaceCatalog::Load(const std::filesystem::path& root,std::string& error) {
    events_.clear();excluded_.clear();collectors_.clear();burgerKing_=0;
    std::ifstream manifest(::nfs::platform::BundledAssetPath("manifests/quick-race-catalog.txt"));
    if(!manifest) { error="cannot open quick-race-catalog.txt";return false; }
    Attributes attributes;
    bool loaded=false;
    std::string line;
    while(std::getline(manifest,line)) {
        std::istringstream fields(line);
        std::string tag,value,entry;
        if(!(fields>>tag) || tag.front()=='#') continue;
        if(!(fields>>value)) { error="invalid quick-race-catalog.txt record";return false; }
        if(tag=="attributes") {
            if(loaded || !(fields>>entry)) { error="invalid Quick Race attribute source";return false; }
            if(!attributes.image.Load(root/value,entry,error)) return false;
            loaded=true;
        } else if(tag=="excluded") excluded_.push_back(HashString(value.c_str()));
        else if(tag=="collectors") collectors_.push_back(HashString(value.c_str()));
        else if(tag=="burgerking") burgerKing_=HashString(value.c_str());
        else { error="unknown quick-race-catalog.txt record";return false; }
    }
    if(!loaded) { error="missing Quick Race attribute image";return false; }
    std::vector<std::string> vaults;
    for(const auto& c:attributes.image.collections) {
        if(c.owner!=Gameplay) continue;
        const auto vault=attributes.Text(c,0x93fd9fdau);
        const auto number=attributes.Number(c,0x6ce23062u);
        if((number==21 || (number>=1 && number<=15)) && !vault.empty() &&
           std::find(vaults.begin(),vaults.end(),vault)==vaults.end()) vaults.push_back(vault);
    }
    for(const auto& vault:vaults) {
        if(!attributes.image.AppendEntry(vault,error)) return false;
    }
    const auto& a=attributes;
    std::unordered_map<std::uint32_t,NativeQuickRaceEvent> races;
    std::unordered_map<int,const Collection*> bins;
    for(const auto& c:a.image.collections) {
        if(c.owner!=Gameplay) continue;
        if(IsRace(a,c)) {
            NativeQuickRaceEvent event;
            event.collectionKey=c.key;event.eventId=a.Text(c,0xa78403ecu);
            event.eventHash=HashString(event.eventId.c_str());
            event.nameHash=HashString(a.Text(c,0x704f72e8u).c_str());
            event.vault=a.Text(c,0x93fd9fdau);
            event.type=RaceType(a.Text(c,0x0f6bcde1u));
            event.region=Region(a.Text(c,0xcb01e454u));
            event.laps=a.Number(c,0x0ebdc165u);
            event.lengthMeters=std::bit_cast<float>(a.Number(c,0x7c11c52eu));
            const bool hidden=a.Flag(c,0x8cb01abfu);
            event.catalogFlags=(hidden?1u:0u)|(a.Flag(c,0xa4e6fcfdu)?2u:0u);
            // RaceDatabase::ResetScores, 5DCDD0: hidden races have no defaults.
            if(!hidden) {
                const bool first=a.Flag(c,0xb39ed8c3u),second=a.Flag(c,0x39509746u);
                const bool third=a.Flag(c,0xea855eafu) && !a.Flag(c,0xff5ee5d6u);
                if(first || third) event.baselineScoreFlags|=4;
                if(second) event.baselineScoreFlags|=0x10;
            }
            races.emplace(c.key,std::move(event));
        }
        unsigned size=0;
        a.Value(c,0xa7ef40efu,0,&size);
        unsigned other=0;
        a.Value(c,0xd5a174aau,0,&other);
        if(size || other) bins.emplace(int(a.Number(c,0x6ce23062u)),&c);
    }
    // UIQRTrackSelect::RebuildTracks 7BA5C0: bin 21, then 15 down to 1;
    // EventHash_601060's list precedes EventHash_601020's list in every bin.
    for(int group=21;group>0;group=(group==21?15:group-1)) {
        const auto bin=bins.find(group);
        if(bin==bins.end()) { error="missing Quick Race bin "+std::to_string(group);return false; }
        for(const auto list:{0xa7ef40efu,0xd5a174aau}) {
            unsigned count=0;
            a.Value(*bin->second,list,0,&count);
            for(unsigned i=0;i<count;++i) {
                const auto found=races.find(a.Number(*bin->second,list,i));
                if(found==races.end()) { error="Quick Race bin "+std::to_string(group)+" references absent race "+std::to_string(a.Number(*bin->second,list,i))+"; races="+std::to_string(races.size());return false; }
                auto event=found->second;event.group=group;event.careerEvent=list==0xa7ef40efu;
                event.binVault=a.Text(*bin->second,0x93fd9fdau);
                events_.push_back(std::move(event));
            }
        }
    }
    if(events_.empty()) { error="empty Quick Race catalog";return false; }
    error.clear();return true;
}

const NativeRaceScore* FindNativeRaceScore(std::span<const NativeRaceScore> scores,unsigned eventHash) {
    // LoadScores preserves the order of valid records. FindOrClaimScore5DCA40
    // returns the first matching row, including when a profile contains duplicates.
    for(const auto& score:scores)if(score.eventHash==eventHash)return &score;
    return nullptr;
}

std::vector<NativeQuickRaceEvent> NativeQuickRaceCatalog::Select(
        const NativeQuickRaceFilter& filter,std::span<const NativeRaceScore> scores) const {
    std::vector<NativeQuickRaceEvent> selected;
    for(auto event:events_) {
        // TryAddTrack_7AAC70 and Allowed_576A20. Locked tracks remain visible.
        if(event.catalogFlags || event.type!=filter.type ||
           (filter.region!=3 && event.region!=filter.region) || Contains(excluded_,event.eventHash) ||
           (Contains(collectors_,event.eventHash) && !filter.collectorsEdition) ||
           (event.eventHash==burgerKing_ && (!filter.burgerKingUnlocked || filter.burgerKingDisabled))) continue;
        auto flags=event.baselineScoreFlags;
        if(filter.useProfileScores || !scores.empty()) {
            flags=0;
            if(const auto* score=FindNativeRaceScore(scores,event.eventHash)) {
                flags=score->flags;event.scoreValue=score->value;
            }
        }
        bool unlocked=filter.unlockAll;
        if(filter.unlockMask&1) unlocked|=(flags&4)!=0 || event.eventHash==burgerKing_;
        if(filter.unlockMask&2) unlocked|=(flags&8)!=0;
        if(filter.unlockMask&4) unlocked|=(flags&0x14)!=0;
        event.locked=!unlocked;
        selected.push_back(std::move(event));
    }
    return selected;
}

bool NativeQuickRaceCatalog::ReadProfileScores(std::span<const std::uint8_t> profile,
        std::vector<NativeRaceScore>& scores,std::string& error) {
    // CareerSettings::SaveProfile/WriteFixedFields: prefix 0x10, gameplay
    // block 0x4000 and fixed fields 0x279; WriteScores reserves 0x12C4.
    constexpr std::size_t offset=0x4289;
    scores.clear();
    if(profile.size()<offset+0x12c4) { error="truncated career score block";return false; }
    const auto count=Word(profile,offset);
    if(count>300) { error="invalid career score count";return false; }
    for(unsigned i=0;i<count;++i) {
        const auto p=offset+4+i*16;
        const auto speeds=Word(profile,p+12);
        scores.push_back({Word(profile,p),Word(profile,p+4),std::bit_cast<float>(Word(profile,p+8)),
            static_cast<std::uint16_t>(speeds),static_cast<std::uint16_t>(speeds>>16)});
    }
    error.clear();return true;
}
std::vector<NativeQuickRaceEvent> NativeQuickRaceCatalog::SelectCareer(unsigned tier,
        std::span<const NativeRaceScore> scores) const {
    std::vector<NativeQuickRaceEvent> selected;
    if(tier<1 || tier>15)return selected;
    // SafehouseRaceSheet::Refill enumerates the ordinary race list from
    // the current blacklist bin through the previous bins. Completed races
    // remain selectable. The native session supports all six ordinary types.
    for(unsigned group=tier;group<=15;++group)for(auto event:events_) {
        if(!event.careerEvent || event.group!=int(group) || event.type<0 || event.type>5)continue;
        event.locked=false;
        if(const auto* score=FindNativeRaceScore(scores,event.eventHash))event.scoreValue=score->value;
        selected.push_back(std::move(event));
    }
    return selected;
}
}
