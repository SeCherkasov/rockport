#include "game/audio/music/native_menu_music.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include "core/hash.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/attrib/vaults/gameplay_saved_block.h"
#include "game/frontend/garage/native_initial_car_database.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/hash/md5.h"
#include "game/input/native_driving_input.h"
#include "game/save/storage_file_format.h"
#include <algorithm>
#include <bit>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace nfs::frontend::native {
namespace {
using Attributes=attrib::NativeAttributeAccess;
using Collection=Attributes::Collection;
using Image=std::vector<std::uint8_t>;
constexpr unsigned gameplay=0x5cea9d46u;
constexpr unsigned profileBytes=NativeProfileImage::SerializedBytes;
constexpr unsigned versionOffset=0x10+0x59f9;
void Store(Image& image,std::size_t offset,unsigned value) {
    std::memcpy(image.data()+offset,&value,4);
}
bool Digest(std::span<std::uint8_t> image,unsigned input,unsigned length,unsigned output) {
    hash::Md5 digest{};
    digest.state[0]=0x67452301u;digest.state[1]=0xefcdab89u;
    digest.state[2]=0x98badcfeu;digest.state[3]=0x10325476u;
    hash::Md5Update(&digest,reinterpret_cast<const char*>(image.data()+input),length);
    const auto* signature=hash::Md5Digest(&digest);
    if(!signature) return false;
    std::copy_n(signature,16,image.begin()+output);
    return true;
}
bool Descends(const Attributes& a,const Collection& c,unsigned ancestor) {
    unsigned key=c.parent;
    for(unsigned depth=0;key && depth<1024;++depth) {
        if(key==ancestor) return true;
        const auto* parent=a.image.Find(gameplay,key);
        if(!parent) break;
        key=parent->parent;
    }
    return false;
}
bool Collect(const Attributes& a,unsigned key,unsigned parent,std::vector<const Collection*>& result,
             std::set<unsigned>& path) {
    const auto* c=a.image.Find(gameplay,key);
    if(!c || !path.insert(key).second || path.size()>256) return false;
    if(Descends(a,*c,parent)) result.push_back(c);
    unsigned count=0;
    a.Value(*c,0x916e0e78u,0,&count);
    for(unsigned i=0;i<count;++i)
        if(!Collect(a,a.Number(*c,0x916e0e78u,i),parent,result,path)) return false;
    path.erase(key);
    return true;
}
// Initial manager sections written by SaveGameplayData and ResetScores.
bool Gameplay(const std::filesystem::path& root,Image& image,std::string& error) {
    Attributes a;
    if(!a.image.Load(root/"GLOBAL/gameplay.bin","gpcore",error)) return false;
    std::set<std::string> vaults;
    for(const auto& c:a.image.collections) {
        if(c.owner!=gameplay || c.parent!=0x022eb0eeu)continue;
        auto vault=a.Text(c,0x93fd9fdau);
        if(!vault.empty())vaults.insert(std::move(vault));
    }
    for(const auto& vault:vaults) {
        Attributes::Image image;
        if(!image.Load(root/"GLOBAL/gameplay.bin",vault,error))return false;
        a.Append(std::move(image));
    }
    Attributes db;
    if(!db.image.Load(root/"GLOBAL/attributes.bin","db",error))return false;
    std::vector<const Collection*> bins,milestones,traps;
    std::map<unsigned,unsigned> tracking;
    unsigned raceCount=0,claimed=0;
    for(const auto& c:db.image.collections) {
        if(c.owner==0xe4c3d904u) {
            const unsigned flags=(db.image.Word(c.base+4)!=2?1u:0u)|(db.Flag(c,0xab4a196fu)?2u:0u);
            tracking.emplace(c.key,flags);
        }
    }
    std::set<unsigned> registered;
    for(const auto& c:a.image.collections) {
        if(c.owner!=gameplay || !registered.insert(c.key).second) continue;
        if(c.parent==0x022eb0eeu) bins.push_back(&c);
        if(!Descends(a,c,0xd1e66b67u) || a.Flag(c,0x3e9156cau)) continue;
        ++raceCount;
        if(a.Flag(c,0x8cb01abfu)) continue;
        const unsigned flags=(a.Flag(c,0xb39ed8c3u) || (a.Flag(c,0xea855eafu) && !a.Flag(c,0xff5ee5d6u))?4u:0u) |
                             (a.Flag(c,0x39509746u)?16u:0u);
        if(!flags || claimed>=300) continue;
        const auto id=a.Text(c,0xa78403ecu);
        if(id.empty()) continue;
        const unsigned at=0x428d+16*claimed++;
        Store(image,at,HashString(id.c_str()));Store(image,at+4,flags);
    }
    Store(image,0x4289,std::min(300u,raceCount));
    std::set<unsigned> path;
    if(!Collect(a,0x1d975142u,0xa3d34781u,milestones,path) ||
       !Collect(a,0x49511906u,0xb05871d3u,traps,path)) {
        error="invalid gameplay milestone or speed trap tree";return false;
    }
    attrib::GameplaySavedHeader h{};
    h.magic=0x656d6147u;h.version=8;h.timers=8;h.milestoneInfo=tracking.size();
    h.milestones=milestones.size();h.speedTraps=traps.size();h.counterBits=512;
    h.binBytes=4+bins.size()*8;
    const auto align=[](std::size_t n){return (n+15)&~std::size_t(15);};
    std::size_t cursor=0x10+sizeof(h)+32*h.timers;
    if(cursor+tracking.size()*16+align(milestones.size()*20)+align(traps.size()*20)+64+align(h.binBytes)+32>0x4010) {
        error="initial gameplay sections exceed the profile block";return false;
    }
    std::memcpy(image.data()+0x10,&h,sizeof h);
    for(const auto [key,flags]:tracking) {
        Store(image,cursor,key);Store(image,cursor+4,0xbf800000u);Store(image,cursor+8,0xbf800000u);
        Store(image,cursor+12,flags);cursor+=16;
    }
    for(const auto* c:milestones) {
        const auto name=HashString(a.Text(*c,0x704f72e8u).c_str());
        Store(image,cursor,name);Store(image,cursor+4,c->key);
        const auto it=tracking.find(name);
        const unsigned flag=it==tracking.end()?0:it->second&1;
        Store(image,cursor+8,1u|(flag<<8)|(a.Number(*c,0x6ce23062u)<<16));
        Store(image,cursor+12,a.Number(*c,0x8445af47u));cursor+=20;
    }
    cursor=align(cursor);
    for(const auto* c:traps) {
        Store(image,cursor,a.Number(*c,0x6ce23062u)<<16);Store(image,cursor+4,c->key);
        Store(image,cursor+8,a.Number(*c,0x52dc742cu));
        const float threshold=std::bit_cast<float>(a.Number(*c,0xc3710777u))*0.27778f;
        Store(image,cursor+12,std::bit_cast<unsigned>(threshold));cursor+=20;
    }
    cursor=align(cursor)+64;
    Store(image,cursor,bins.size());cursor+=4;
    for(const auto* c:bins) {Store(image,cursor,(a.Number(*c,0x6ce23062u)&0xffffu)|0x40000u);cursor+=8;}
    return Digest(image,0x20,0x3ff0,0x10);
}
bool Music(const std::filesystem::path& root,Image& image,std::string& error) {
    std::vector<audio::MenuMusicTrack> tracks;
    if(!audio::ReadNativeMusicRoster(root,tracks,error))return false;
    for(unsigned i=0;i<tracks.size();++i) {
        const unsigned at=versionOffset+4+32+8*i;
        Store(image,at,i);image[at+4]=tracks[i].defaultContexts;
    }
    return true;
}
}
bool NativeProfileImage::Sign(std::span<std::uint8_t> image) {
    return image.size()==profileBytes && Digest(image,0x10,profileBytes-32,profileBytes-16);
}
bool NativeProfileImage::BuildSessionImage(const std::filesystem::path& root,std::string_view alias,
        const NativeTextResources& text,bool metric,Image& output,unsigned& checksum,std::string& error) {
    Image image(profileBytes),cars;
    unsigned defaultCar=0;
    if(!ReadNativeInitialCarImage(root,checksum,cars,error,&defaultCar) || !Gameplay(root,image,error) ||
       !Music(root,image,error)) return false;
    if(cars.size()!=0x8cc8){error="invalid initial car database size";return false;}
    // ResetMessages 57F4D0 starts in bin 16 and indexes only localized messages.
    image[0x4014]=16;
    for(unsigned i=0;i<150;++i) {
        const auto token="SMS_MESSAGE_"+std::to_string(i);
        image[0x401f+4*i]=text.LookupExact(NativePackageRegistry::NameHash(token))?i:255;
    }
    Store(image,versionOffset,checksum);
    std::copy(alias.begin(),alias.end(),image.begin()+versionOffset+4);
    constexpr unsigned display=versionOffset+4+32+0xf0;
    // Init_56d660 and LevelSettings::Initialize, before serializing the 84h-byte block.
    Store(image,display+4,0x3f800000u);Store(image,display+0x1c,~0u);
    Store(image,display+0x24,0x42ff0000u);
    for(unsigned i:{0x14u,0x15u,0x16u,0x18u,0x20u,0x23u,0x6eu,0x82u})image[display+i]=1;
    image[display+0x21]=2;
    image[display+0x17]=metric;
    for(unsigned i=0;i<9;++i)Store(image,display+0x28+i*4,(i==2||i==3)?0x3f4ccccdu:0x3f800000u);
    for(unsigned i:{0x4cu,0x50u,0x54u})Store(image,display+i,1);
    for(unsigned i=0;i<8;++i)image[display+0x5c+i]=image[display+0x70+i]=1;
    Store(image,display+0x68,2);Store(image,display+0x7c,2);
    std::copy(cars.begin(),cars.end(),image.begin()+display+0x84);
    constexpr unsigned online=display+0x84+0x8cc8+1+0xbd8+11*4;
    // DefaultRaceSettings writes the selected default record to all eleven slots.
    for(unsigned at=online-44;at<online;at+=4)Store(image,at,defaultCar);
    Store(image,0x4010,defaultCar);
    image[online+8]=image[online+9]=1;
    if(!input::native::DrivingInput().WriteProfileBindings(image) ||
       !NativeProfileImage::Sign(image)){error="cannot finish initial profile";return false;}

    output=std::move(image);return true;
}
bool NativeProfileImage::Create(const std::filesystem::path& root,const std::filesystem::path& saveDirectory,
                                const std::string& alias,const NativeTextResources& text,std::string& error,bool metric) {
    if(alias.empty() || alias.size()>7 || !std::all_of(alias.begin(),alias.end(),[](unsigned char c) {
        return (c>='A'&&c<='Z') || (c>='a'&&c<='z') || (c>='0'&&c<='9');
    })) {error="invalid profile alias";return false;}
    Image image;unsigned checksum=0;
    if(!BuildSessionImage(root,alias,text,metric,image,checksum,error))return false;
    constexpr unsigned first=sizeof(save::SaveFileHeader),second=first+8;
    Image container(second+image.size());
    Store(container,first,0x10d);Store(container,first+4,image.size());
    std::copy(image.begin(),image.end(),container.begin()+second);
    save::SaveFileHeader header{};
    header.Construct(8,image.size(),container.size(),save::SaveFileChecksum(container.data()+first,8),
                     save::SaveFileChecksum(image.data(),image.size()));
    header.headerChecksum=save::SaveFileChecksum(&header,offsetof(save::SaveFileHeader,headerChecksum));
    std::memcpy(container.data(),&header,sizeof header);
    const auto folder=saveDirectory/alias, destination=folder/alias;
    const auto temporary=folder/".creating";
    std::error_code ec;
    std::filesystem::create_directories(saveDirectory,ec);
    if(ec || !std::filesystem::create_directory(folder,ec)) {error="profile alias already exists or cannot be created";return false;}
    const auto cleanup=[&] {
        std::error_code ignored;
        std::filesystem::remove(temporary,ignored);std::filesystem::remove(folder,ignored);
    };
    std::ofstream out(temporary,std::ios::binary);
    out.write(reinterpret_cast<const char*>(container.data()),container.size());out.close();
    NativeProfileImage verified;
    if(!out || !verified.Read(temporary,checksum,error)){
        if(!out)error="cannot write the new profile";
        cleanup();return false;
    }
    // Publish only a fully validated container. Exclusive creation of the alias
    // folder serializes independent creators, and publication preserves an existing destination.
#ifdef _WIN32
    if(!MoveFileW(temporary.c_str(),destination.c_str()))ec={static_cast<int>(GetLastError()),std::system_category()};
#else
    std::filesystem::create_hard_link(temporary,destination,ec);
#endif
    if(ec){error="cannot publish the new profile: "+ec.message();cleanup();return false;}
    std::filesystem::remove(temporary,ec);
    verified.sourcePath=std::filesystem::absolute(destination);
    *this=std::move(verified);
    return true;
}
} // namespace nfs::frontend::native
