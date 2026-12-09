#include "game/race/session/native_career_bin.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/attrib/vaults/gameplay_saved_block.h"
#include "game/frontend/career/unlock_slots.h"
#include "game/hash/md5.h"
#include <algorithm>
#include <cstring>

namespace nfs::race::native {
namespace {
constexpr std::size_t ProfileBytes=(48+0x825)*19+0x59f9;
constexpr std::size_t UnlockOffset=0x4289+0x12c4;
unsigned Word(std::span<const std::uint8_t> b,std::size_t at){unsigned v;std::memcpy(&v,b.data()+at,4);return v;}
unsigned Half(std::span<const std::uint8_t> b,std::size_t at){return unsigned(b[at])|unsigned(b[at+1])<<8;}
void Store(std::span<std::uint8_t>b,std::size_t at,unsigned v){std::memcpy(b.data()+at,&v,4);}
bool Digest(std::span<const std::uint8_t> source,std::span<std::uint8_t,16> destination){
    hash::Md5 md5{};md5.state[0]=0x67452301u;md5.state[1]=0xefcdab89u;
    md5.state[2]=0x98badcfeu;md5.state[3]=0x10325476u;
    hash::Md5Update(&md5,reinterpret_cast<const char*>(source.data()),int(source.size()));
    const auto* digest=hash::Md5Digest(&md5);if(!digest)return false;
    std::copy_n(digest,16,destination.begin());return true;
}
bool Valid(std::span<const std::uint8_t> profile,unsigned bin,std::string& error){
    if(profile.size()!=ProfileBytes||profile[0x4014]!=bin){error="career bin operation has an incompatible profile";return false;}
    std::uint8_t signature[16];
    if(!Digest(profile.subspan(0x10,profile.size()-0x20),signature)||
       !std::equal(std::begin(signature),std::end(signature),profile.end()-16)){
        error="invalid career profile signature";return false;
    }
    return true;
}
bool Sign(std::vector<std::uint8_t>& profile,std::string& error){
    if(!Digest(std::span(profile).subspan(0x10,profile.size()-0x20),
        std::span<std::uint8_t,16>(profile.data()+profile.size()-16,16))){error="cannot sign career bin operation";return false;}
    return true;
}
bool Objectives(std::vector<std::uint8_t>& profile,unsigned target,std::string& error){
    auto block=std::span(profile).subspan(0x10,0x4000);
    attrib::GameplaySavedHeader h;std::memcpy(&h,block.data(),sizeof h);
    std::uint8_t signature[16];
    if(h.magic!=0x656d6147u||h.version!=8||!Digest(block.subspan(16),signature)||
        !std::equal(std::begin(signature),std::end(signature),block.begin())){
        error="invalid saved gameplay block for bin entry";return false;
    }
    std::size_t cursor=sizeof h;
    auto advance=[&](std::uint64_t size){size=(size+15)&~std::uint64_t(15);if(size>block.size()-cursor)return false;cursor+=std::size_t(size);return true;};
    for(unsigned i=0;i<h.states;++i){if(block.size()-cursor<8||!advance(std::uint64_t(Word(block,cursor+4))+8)){error="truncated bin-entry gameplay states";return false;}}
    if(!advance(h.timers*32ull)||!advance(h.milestoneInfo*16ull)){error="truncated bin-entry gameplay timers";return false;}
    const auto milestones=cursor;
    if(!advance(h.milestones*20ull)){error="truncated bin-entry milestones";return false;}
    const auto traps=cursor;
    if(!advance(h.speedTraps*20ull)){error="truncated bin-entry speed traps";return false;}
    // EEnterBin62C2D0: current bin first, then BeginMilestoneTracking,
    // then EnableSpeedTraps. Preserve all objective phases except Available.
    profile[0x4014]=target;
    for(unsigned i=0;i<h.milestones;++i){auto at=milestones+i*20;if(Half(block,at+10)==target&&block[at+8]==1)block[at+8]=2;}
    for(unsigned i=0;i<h.speedTraps;++i){auto at=traps+i*20;if(Half(block,at+2)==target)block[at]|=3;}
    if(!Digest(block.subspan(16),std::span<std::uint8_t,16>(block.data(),16))){error="cannot sign bin-entry gameplay block";return false;}
    return true;
}
bool Unlocks(const std::filesystem::path& root,std::vector<std::uint8_t>& profile,unsigned target,std::string& error){
    attrib::NativeAttributeAccess attributes;
    const auto path=root/"GLOBAL/gameplay.bin";
    if(!attributes.image.Load(path,"gpcore",error))return false;
    constexpr unsigned gameplay=0x5cea9d46u;
    unsigned key=0;std::string vault;
    for(const auto& bin:attributes.image.collections)if(bin.owner==gameplay&&attributes.Number(bin,0x6ce23062u)==target){key=bin.key;vault=attributes.Text(bin,0x93fd9fdau);break;}
    if(!key||vault.empty()){error="missing authored career bin vault";return false;}
    if(vault!="gpcore"){attrib::NativeAttributeImage image;if(!image.Load(path,vault,error))return false;attributes.Append(std::move(image));}
    const auto* bin=attributes.image.Find(gameplay,key);unsigned count=0;
    attributes.Value(*bin,0xbaf89280u,0,&count);
    // FillMarkerBytes577740 precedes every baseline event.
    for(unsigned i=0;i<57;++i){profile[UnlockOffset+i*8+1]=0xff;profile[UnlockOffset+i*8+5]=0xff;}
    for(unsigned i=0;i<count;++i){
        const auto unlock=attributes.Number(*bin,0xbaf89280u,i);if(!unlock)continue;
        const auto* record=attributes.image.Find(gameplay,unlock);
        if(!record){error="missing baseline unlock record";return false;}
        // Serialized text pointers are relocations, not zero-valued DWORDs.
        const bool marked=attributes.Number(*record,0x0e0113feu)!=0||!attributes.Text(*record,0x0e0113feu).empty();
        if(!marked){
            if(attributes.Number(*record,0x06a077d5u)||!attributes.Text(*record,0x06a077d5u).empty()){
                error="career bin baseline requires an unsupported non-part reward";return false;
            }
            continue;
        }
        unsigned slot=frontend::CareerUnlockSlot(attributes.Text(*record,0x3c2fdaabu));
        const auto raw=static_cast<std::int32_t>(attributes.Number(*record,0xd267faccu));
        if(!slot)continue;
        if(slot==50&&raw>=1&&raw<=3)slot=42+unsigned(raw)*2;
        const auto value=raw>=0?std::uint8_t(raw):0;
        for(unsigned offset:{0u,1u,4u,5u})profile[UnlockOffset+slot*8+offset]=value;
    }
    return true;
}
}
bool ApplyNativeEnterBin15(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
    std::vector<std::uint8_t>& updated,std::string& error,bool activeSession){
    return ApplyNativeEnterCareerBin(root,profile,15,updated,error,activeSession);
}
bool ApplyNativeEnterCareerBin(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
    unsigned target,std::vector<std::uint8_t>& updated,std::string& error,bool activeSession){
    if(!target||target>15){error="career bin entry requires a valid next blacklist rank";return false;}
    if(!Valid(profile,target+1,error))return false;
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    if(!Objectives(next,target,error)||(!activeSession&&!Unlocks(root,next,target,error))||!Sign(next,error))return false;
    updated=std::move(next);error.clear();return true;
}
bool ApplyNativeFirstRivalIntroduced(std::span<const std::uint8_t> profile,
    std::vector<std::uint8_t>& updated,std::string& error){
    if(!Valid(profile,15,error))return false;
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    Store(next,0x401b,Word(next,0x401b)|0x20u);
    if(!Sign(next,error))return false;
    updated=std::move(next);error.clear();return true;
}
bool ApplyNativeFirstSafehouseArrival(std::span<const std::uint8_t> profile,
    std::uint32_t respawnKey,std::vector<std::uint8_t>& updated,std::string& error){
    if(!Valid(profile,16,error))return false;
    return ApplyNativeSafehouseArrival(profile,respawnKey,updated,error);
}
bool ApplyNativeSafehouseArrival(std::span<const std::uint8_t> profile,
    std::uint32_t respawnKey,std::vector<std::uint8_t>& updated,std::string& error){
    if(profile.size()!=ProfileBytes||profile[0x4014]<1||profile[0x4014]>16) {
        error="safehouse arrival requires a valid career profile";return false;
    }
    if(!Valid(profile,profile[0x4014],error))return false;
    if(!respawnKey){error="safehouse arrival requires its authored respawn marker";return false;}
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    auto block=std::span(next).subspan(0x10,0x4000);
    attrib::GameplaySavedHeader h;std::memcpy(&h,block.data(),sizeof h);
    std::uint8_t signature[16];
    if(h.magic!=0x656d6147u||h.version!=8||!Digest(block.subspan(16),signature)||
       !std::equal(std::begin(signature),std::end(signature),block.begin())){
        error="invalid saved gameplay block for safehouse arrival";return false;
    }
    std::size_t cursor=sizeof h;
    auto advance=[&](std::uint64_t size){size=(size+15)&~std::uint64_t(15);if(size>block.size()-cursor)return false;cursor+=std::size_t(size);return true;};
    for(unsigned i=0;i<h.states;++i){if(block.size()-cursor<8||!advance(std::uint64_t(Word(block,cursor+4))+8)){error="truncated safehouse gameplay states";return false;}}
    if(!advance(h.timers*32ull)||!advance(h.milestoneInfo*16ull)||!advance(h.milestones*20ull)||
       !advance(h.speedTraps*20ull)||!advance((h.counterBits+7ull)/8)||!advance(h.binBytes)||
       !advance(h.words*4ull)||block.size()-cursor<20){error="truncated safehouse gameplay selections";return false;}
    Store(block,cursor,respawnKey);Store(block,cursor+16,respawnKey);
    if(!Digest(block.subspan(16),std::span<std::uint8_t,16>(block.data(),16))||!Sign(next,error))return false;
    updated=std::move(next);error.clear();return true;
}
}
