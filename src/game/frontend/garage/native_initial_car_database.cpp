#include "platform/game_directory.h"
#include "game/frontend/garage/native_initial_car_database.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/frontend/garage/native_car_performance.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"

#include "game/attrib/images/native_attribute_image.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "core/hash.h"
#include "game/math/scalar/random.h"
#include "game/math/precision_arithmetic.h"
#include "game/file/archives/resource_bundle.h"
#include "game/memory/formatting/game_format.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <fstream>
#include <sstream>
#include <span>
#include <vector>

namespace nfs::frontend::native {
bool ReleaseNativeImpoundedCar(std::span<const std::uint8_t> profile,const NativePlayerCar& car,
        bool marker,std::vector<std::uint8_t>& output,std::string& error) {
    constexpr unsigned database=0x10+0x59f9+4+0x20+0xf0+0x84;
    constexpr unsigned markers=0x4289+0x12c4+57*8;
    if(profile.size()!=NativeProfileImage::SerializedBytes || !(car.flags&2u)) {
        error="invalid career profile for impound release";return false;
    }
    const auto word=[&](unsigned at) {
        unsigned value=0;for(unsigned i=0;i<4;++i)value|=unsigned(profile[at+i])<<(i*8);return value;
    };
    unsigned row=0;
    for(unsigned i=0;i<200;++i) {
        const auto at=database+i*20;
        if(word(at)!=car.recordKey || word(at+4)!=car.frontendKey ||
           !(word(at+12)&2u) || !(word(at+12)&0xf0000u) || profile[at+17]>=25)continue;
        row=database+0x8728+profile[at+17]*0x38;break;
    }
    if(!row || profile[row]==0xff || !profile[row+4] || profile[row+4]!=car.impoundState) {
        error="selected career car is not impounded";return false;
    }
    unsigned markerRow=0;
    if(marker)for(unsigned i=0;i<63;++i) {
        const auto at=markers+i*12;
        if(word(at)==0x15 && word(at+4)==0 && word(at+8)==1){markerRow=at;break;}
    }
    const auto cash=word(0x4015);
    if((marker&&!markerRow) || (!marker&&(profile[row+4]!=4 ||
       std::bit_cast<std::int32_t>(cash)<std::int64_t(car.ImpoundReleaseQuote())))) {
        error="impound release payment is unavailable";return false;
    }
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    const auto store=[&](unsigned at,unsigned value) {
        for(unsigned i=0;i<4;++i)next[at+i]=value>>(i*8);
    };
    // HandleMenuEvent_7AD490: ClearTransition_56F650 and clear row+0C.
    next[row+3]=next[row+4]=next[row+5]=0;store(row+0xc,0);
    if(marker) { // MarkerRecordBank::Clear consumes the first active match.
        store(markerRow,0);store(markerRow+8,0);
    } else store(0x4015,cash>car.ImpoundReleaseCost()?cash-car.ImpoundReleaseCost():0);
    if(!NativeProfileImage::Sign(next)){error="cannot sign impound release";return false;}
    output=std::move(next);error.clear();return true;
}
namespace {
using Bytes = std::span<const std::uint8_t>;
std::uint32_t Word(Bytes bytes, std::size_t offset) {
    return std::uint32_t(bytes[offset]) | (std::uint32_t(bytes[offset+1])<<8) |
        (std::uint32_t(bytes[offset+2])<<16) | (std::uint32_t(bytes[offset+3])<<24);
}
std::uint32_t NameHash(std::string_view text) {
    std::uint32_t hash=0xffffffffu;
    for (unsigned char c:text) {
        if (c>='a' && c<='z') c-='a'-'A';
        hash=hash*33u+c;
    }
    return hash;
}
std::string Text(Bytes bytes, std::size_t offset, std::size_t size) {
    const auto first=bytes.begin()+offset, end=first+size;
    return {first,std::find(first,end,0)};
}
void Store(std::vector<std::uint8_t>& bytes,std::size_t offset,std::uint32_t value) {
    for (unsigned i=0;i<4;++i) bytes[offset+i]=value>>(i*8);
}
bool BonusPreset(std::uint32_t key) {
    // Reset's two inlined switch predicates, 590DE2..590E89.
    switch(key) {
    case 0x02d642b8:case 0x03d3401a:case 0x03d8a6d1:case 0x363a1fea:
    case 0x54653c71:case 0x54655133:case 0x582f21d9:case 0x634d1bd2:
    case 0xe1075862:case 0xe115ead0:case 0x03a94520:case 0x2cf370f0:
    case 0x2cf385b2:case 0x34498eb2:case 0xcb6aaf2f:return true;
    default:return (key>=0x965f && key<=0x9666) || (key>=0x13624e && key<=0x136253);
    }
}
// bCalculateCrc32 45CA60 additionally folds the byte length, then complements.
std::uint32_t Checksum(Bytes bytes) {
    std::uint32_t value=0xffffffffu;
    auto feed=[&](std::uint8_t byte) {
        value^=std::uint32_t(byte)<<24;
        for(unsigned bit=0;bit<8;++bit)
            value=(value<<1)^((value&0x80000000u)?0x04c11db7u:0u);
    };
    for(auto byte:bytes) feed(byte);
    for(auto tail=bytes.size();tail;tail>>=8) feed(tail);
    return ~value;
}

using Image=attrib::NativeAttributeImage;
using Collection=Image::Collection;
struct Attributes {
    std::vector<Image> images;
    const Collection* Find(std::uint32_t owner,std::uint32_t key) const {
        for(const auto& image:images)
            if(const auto* found=image.Find(owner,key)) return found;
        return nullptr;
    }
    const Image& Owner(const Collection& collection) const {
        for(const auto& image:images)
            for(const auto& row:image.collections) if(&row==&collection) return image;
        __builtin_unreachable();
    }
    Bytes Value(const Collection& receiver,std::uint32_t key) const {
        const Collection* collection=&receiver;
        for(std::size_t depth=0;collection && depth<1024;++depth) {
            const auto& image=Owner(*collection);
            const auto h=collection->header;
            const auto first=h+32+std::size_t(image.Word(h+24))*4;
            const auto count=image.Word(h+20);
            if(!image.Range(first,std::size_t(count)*12)) return {};
            for(unsigned i=0;i<count;++i) {
                const auto p=first+i*12;
                if(image.Word(p)!=key) continue;
                const auto flags=image.bytes[p+10];
                std::size_t value=(flags&0x20)?p+4:(flags&0x10)?
                    collection->base+image.Word(p+4):image.Pointer(p+4);
                if(!image.Range(value,1)) return {};
                if(flags&2) {
                    if(!image.Range(value,8) || (image.Word(value)>>16)==0) return {};
                    value+=8+((image.Word(value+4)&0x80000000u)?8:0);
                }
                if(!image.Range(value,1)) return {};
                return Bytes(image.bytes).subspan(value);
            }
            collection=Find(collection->owner,collection->parent);
        }
        // Collection::FindEntry's class-default fallback uses receiver's base.
        const auto& image=Owner(receiver);
        for(const auto& described:image.classes) {
            if(described.key!=receiver.owner) continue;
            const unsigned count=image.Word(described.header+8)&0xffffu;
            if(!image.Range(described.fields,std::size_t(count)*16)) return {};
            for(unsigned i=0;i<count;++i) {
                const auto p=described.fields+i*16;
                if(image.Word(p)!=key || (image.bytes[p+14]&0xau)!=2) continue;
                const auto value=receiver.base+(image.Word(p+8)&0xffffu);
                if(image.Range(value,1)) return Bytes(image.bytes).subspan(value);
            }
        }
        return {};
    }
    std::uint32_t Number(const Collection& collection,std::uint32_t key) const {
        const auto value=Value(collection,key);
        return value.size()>=4?Word(value,0):0;
    }
    const Collection* Reference(const Collection& collection,std::uint32_t key) const {
        const auto value=Value(collection,key);
        return value.size()>=8?Find(Word(value,0),Word(value,4)):nullptr;
    }
};

std::vector<const Collection*> CollectionOrder(const Image& image,std::uint32_t owner) {
    unsigned buckets=0;
    for(const auto& described:image.classes)
        if(described.key==owner) buckets=described.buckets;
    if(!buckets || buckets>1000000) return {};
    std::vector<const Collection*> table(buckets);
    auto insert=[](auto& into,const Collection* collection) {
        auto index=collection->key%into.size();
        std::size_t probe=0;
        while(into[index]) { index=(index+1)%into.size(); ++probe; }
        into[index]=collection;
        return probe;
    };
    unsigned count=0;
    std::size_t longest=0;
    auto reserve=[&](std::size_t size) {
        do {
            std::vector<const Collection*> replacement(size);
            longest=0;
            for(const auto* collection:table)
                if(collection) longest=std::max(longest,insert(replacement,collection));
            table.swap(replacement);
            ++size;
        } while(longest>40);
    };
    for(const auto& collection:image.collections) {
        if(collection.owner!=owner) continue;
        if(count==table.size()) reserve((((table.size()*5)>>2)+3u)&~3u);
        longest=std::max(longest,insert(table,&collection));
        ++count;
        if(longest>40) reserve((((table.size()*5)>>2)+3u)&~3u);
    }
    std::erase(table,nullptr);
    return table;
}

struct InitialDatabase {
    std::vector<std::uint8_t> bytes=std::vector<std::uint8_t>(0x8cc8,0xcd);
    const Attributes& attributes;
    const NativeCarPartResolver& parts;
    unsigned records=0,wideRows=0;
    InitialDatabase(const Attributes& a,const NativeCarPartResolver& p):attributes(a),parts(p) {
        // Construct_5902E0 seeds the preserved padding, then initializes
        // fields. Reset_590D40 alone intentionally leaves those bytes alone.
        for(unsigned i=0;i<200;++i) {
            Store(bytes,i*20,0xffffffffu);
            std::fill_n(bytes.begin()+i*20+4,12,0);
            bytes[i*20+16]=bytes[i*20+17]=0xff;
        }
        for(unsigned i=0;i<75;++i) {
            const auto row=0xfa0+i*0x198;
            std::fill_n(bytes.begin()+row,0x116,0xff);
            std::fill_n(bytes.begin()+row+0x118,0x7c,0);
            bytes[row+0x194]=0xff;
        }
        // The constructor's 8740 origin differs from Reset's 8728 index.
        for(unsigned i=0;i<25;++i)
            std::fill_n(bytes.begin()+0x8740+i*0x38,0x20,0);
        for(unsigned i=0;i<25;++i) bytes[0x8728+i*0x38]=0xff;
        std::fill(bytes.begin()+0x8ca0,bytes.end(),0);
    }
    std::size_t ClaimRecord(std::uint32_t key) {
        if(records==200) return bytes.size();
        const auto record=records++*20;
        Store(bytes,record,key);
        bytes[record+16]=bytes[record+17]=0xff;
        return record;
    }
    bool Preset(Bytes preset,std::string& error) {
        const auto* source=attributes.Find(0x4a97ec8fu,Word(preset,0x50));
        if(!source) return true; // CreatePresetCar's missing-source return.
        if(wideRows==75 || records==200) return true;
        const auto name=Text(preset,0x28,32),model=Text(preset,8,32);
        const auto key=NameHash(name);
        const auto record=ClaimRecord(key);
        Store(bytes,record+4,Word(preset,0x48));
        Store(bytes,record+8,Word(preset,0x50));
        Store(bytes,record+12,0x000f0010u);
        bytes[record+16]=wideRows;
        const auto row=0xfa0+wideRows*0x198;
        std::fill_n(bytes.begin()+row,0x116,0xff);
        bytes[row+0x194]=wideRows++;
        for(unsigned slot=0;slot<139;++slot) {
            const auto part=Word(preset,0x60+slot*4);
            if(part==0 || part==1) continue;
            const auto index=static_cast<std::uint16_t>(parts.Resolve(model,slot,part));
            bytes[row+slot*2]=index; bytes[row+slot*2+1]=index>>8;
        }
        Store(bytes,row+0x190,key);
        std::string lower=name;
        for(char& c:lower) if(c>='A'&&c<='Z') c+='a'-'A';
        if(const auto* named=attributes.Find(0x27e73952u,::nfs::HashString(lower.c_str()))) {
            // 590B19 / TransferCapped 67C080 / GetPackage 672E00. Only
            // the package is serialized here; temporary tuning handles die.
            constexpr std::uint32_t ceiling[]{0x75b0f76b,0x4e168120,0xf62a062d,
                0x860e4531,0x7708db25,0x7202e66e,0x9dc66e81};
            constexpr std::uint32_t level[]{0x34e73f83,0x552c3d22,0x7845f9bc,
                0x170d5554,0xb12ccb69,0x7f440672,0x8f37beae};
            constexpr std::uint32_t transfer[]{0xbd38d1ca,0x36350867,0xafa210f0,
                0x07a7a3e5,0xf1f5fbc7,0xc92a0142,0xb1669f64};
            auto mask=attributes.Number(*source,0xcdc136e8u);
            for(unsigned kind=0;kind<7;++kind) {
                auto reached=attributes.Number(*source,level[kind]);
                const auto cap=static_cast<std::int32_t>(attributes.Number(*source,ceiling[kind]));
                const auto wanted=attributes.Value(*named,transfer[kind]);
                if(cap>0 && wanted.size()>=4) {
                    const auto value=std::min(cap,static_cast<std::int32_t>(Word(wanted,0)));
                    reached=std::max(value,0);
                    // BlendJunkmanSlot 678730 preserves an already-installed
                    // junkman bit. An ordinary level does not install one.
                    if(value<=0) mask&=~(1u<<kind);
                }
                Store(bytes,row+0x118+kind*4,reached);
            }
            Store(bytes,row+0x134,mask&0x7fu);
        }
        (void)error;
        return true;
    }
    bool Stock(const Collection& vehicle,std::string& error) {
        const auto& image=attributes.Owner(vehicle);
        const auto enabled=attributes.Value(vehicle,0xf099b6acu);
        if(enabled.empty() || enabled.front()==0) return true;
        if(!image.Range(vehicle.base,0x20)) { error="truncated initial pvehicle base";return false; }
        const auto name=image.String(image.Pointer(vehicle.base+0x1c));
        if(name.empty() || records==200) return true;
        const auto* frontend=attributes.Reference(vehicle,0x85885722u);
        if(!frontend) { error="missing initial pvehicle frontend reference";return false; }
        const auto& fe=attributes.Owner(*frontend);
        if(!fe.Range(frontend->base,0x59)) { error="truncated initial frontend vehicle base";return false; }
        const auto record=ClaimRecord(records);
        Store(bytes,record+4,frontend->key);
        Store(bytes,record+8,vehicle.key);
        const auto kind=fe.Word(frontend->base+0x38);
        const auto flags=(kind<=3?0x10000u<<kind:0u)|
            ((kind!=3 && fe.bytes[frontend->base+0x58])?1u:0x20u);
        Store(bytes,record+12,flags);
        return true;
    }
};
}

static bool ReadCarResources(const std::filesystem::path& root, Attributes& attributes,
        std::vector<std::vector<std::uint8_t>>* presets, std::string& career, std::string& error) {
    std::ifstream manifest(::nfs::platform::BundledAssetPath("manifests/initial-cars.txt"));
    if(!manifest) { error="cannot open initial-cars.txt";return false; }
    std::string line;
    while(std::getline(manifest,line)) {
        if(line.empty() || line.front()=='#') continue;
        std::istringstream fields(line);
        std::string kind,path,entry;
        fields>>kind>>path;
        if(kind=="bundle") {
            if (!presets) continue;
            file::ResourceBundle bundle;
            if(!bundle.Read(root/path,error)) return false;
            if(!bundle.Visit([&](std::uint32_t id,Bytes data) {
                if(id!=0x30220u) return true;
                if(data.size()%0x290) { error="truncated initial preset car table";return false; }
                for(std::size_t p=0;p<data.size();p+=0x290)
                    presets->emplace_back(data.begin()+p,data.begin()+p+0x290);
                return true;
            },error)) return false;
        } else if(kind=="attributes") {
            fields>>entry;
            Image image;
            if(!image.Load(root/path,entry,error)) return false;
            attributes.images.push_back(std::move(image));
        } else if(kind=="career") career=path;
        else { error="unknown initial-cars.txt record";return false; }
    }
    return true;
}

static bool ReadInitialDatabase(const std::filesystem::path& root,
                                 std::uint32_t& checksum,std::string& error,
                                 Attributes* parsed = nullptr,
                                 std::vector<std::uint8_t>* image = nullptr,std::string_view wanted = {},std::string* model = nullptr) {
    checksum=0;
    error.clear();
    Attributes attributes;
    std::vector<std::vector<std::uint8_t>> presets;
    std::string career;
    if (!ReadCarResources(root,attributes,&presets,career,error)) return false;
    const auto start=std::find_if(presets.begin(),presets.end(),[&](const auto& preset) {
        return NameHash(Text(preset,0x28,32))==NameHash(wanted.empty()?std::string_view(career):wanted);
    });
    if((career.empty()&&wanted.empty()) || start==presets.end()) { error="missing initial career preset car";return false; }
    NativeCarPartResolver parts;
    if(!parts.Load(root,error)) return false;
    InitialDatabase database(attributes,parts);
    if(!database.Preset(*start,error)) return false;
    if(database.records!=1) { error="cannot create initial career preset car";return false; }
    if(!wanted.empty()) {
        if(model)*model=Text(*start,8,32);
        checksum=Checksum(database.bytes);
        if(image)*image=std::move(database.bytes);
        return true;
    }
    Store(database.bytes,0,0x12345678u);
    Store(database.bytes,12,0x000f0020u);
    for(const auto& preset:presets) {
        const auto hash=NameHash(Text(preset,0x28,32));
        const bool bonus=BonusPreset(hash);
        if(!bonus && hash!=NameHash(career)) continue;
        const auto before=database.records;
        if(!database.Preset(preset,error)) return false;
        if(bonus && database.records>before)
            Store(database.bytes,before*20+12,0x000f0008u);
    }
    bool vehicles=false;
    for(const auto& image:attributes.images) {
        const auto order=CollectionOrder(image,0x4a97ec8fu);
        if(!order.empty()) vehicles=true;
        for(const auto* collection:order)
            if(!database.Stock(*collection,error)) return false;
    }
    if(!vehicles) { error="missing initial pvehicle collection class";return false; }
    checksum=Checksum(database.bytes);
    if (image) *image = std::move(database.bytes);
    if (parsed) *parsed = std::move(attributes);
    return true;
}

bool ReadNativePresetCarRide(const std::filesystem::path& root,std::uint32_t key,
        NativePlayerCarRide& output,std::string& error){
    Attributes attributes;std::vector<std::vector<std::uint8_t>> presets;std::string career;
    if(!ReadCarResources(root,attributes,&presets,career,error))return false;
    const auto found=std::find_if(presets.begin(),presets.end(),[&](const auto& p){return NameHash(Text(p,0x28,32))==key;});
    if(found==presets.end()){error="authored preset key is absent from the resource table";return false;}
    return ReadNativePresetCarRide(root,Text(*found,0x28,32),output,error);
}
bool ReadNativePresetCarRide(const std::filesystem::path& root,std::string_view name,
        NativePlayerCarRide& output,std::string& error) {
    if(name.empty()){error="preset ride requires an authored name";return false;}
    std::uint32_t checksum;std::vector<std::uint8_t> bytes;std::string model;
    if(!ReadInitialDatabase(root,checksum,error,nullptr,&bytes,name,&model))return false;
    NativePlayerCarRide ride;ride.recordKey=Word(bytes,0);
    ride.frontendKey=Word(bytes,4);ride.physicsKey=Word(bytes,8);
    ride.modelName=std::move(model);
    const unsigned row=0xfa0+bytes[16]*0x198;
    for(unsigned i=0;i<ride.parts.size();++i)
        ride.parts[i]=static_cast<std::int16_t>(bytes[row+i*2]|unsigned(bytes[row+i*2+1])<<8);
    for(unsigned i=0;i<8;++i)ride.upgrades[i]=Word(bytes,row+0x118+i*4);
    ride.hasUpgradePackage=true;output=std::move(ride);error.clear();return true;
}

bool ReadNativeInitialCarImage(const std::filesystem::path& root, std::uint32_t& checksum,
                               std::vector<std::uint8_t>& image, std::string& error, unsigned* defaultCar) {
    Attributes attributes;
    if(!ReadInitialDatabase(root,checksum,error,defaultCar?&attributes:nullptr,&image))return false;
    if(defaultCar) {
        *defaultCar=0;
        const auto* defaults=attributes.Find(0x85885722u,0xeec2271au);
        if(!defaults || !attributes.Owner(*defaults).Range(defaults->base,0x14)) {
            error="missing default frontend vehicle";return false;
        }
        const unsigned physics=attributes.Owner(*defaults).Word(defaults->base+0x10);
        for(unsigned at=0;at<200*20;at+=20) {
            if(Word(image,at)!=0xffffffffu && Word(image,at+8)==physics) {
                *defaultCar=Word(image,at);break;
            }
        }
    }
    return true;
}

bool ReadNativeInitialCarChecksum(const std::filesystem::path& root,
                                 std::uint32_t& checksum,std::string& error) {
    return ReadInitialDatabase(root,checksum,error);
}
namespace {
bool AvailableCar(const NativePlayerCar& car,unsigned modelIndex,unsigned level,
                  unsigned careerFlags,bool collectors,bool unlockAll) {
    if(unlockAll) return true;
    // JudgeKeyedRecord 58A0D0; Quick Race asks mask1.
    if((car.flags&0xf0000u) && (car.flags&7u)) {
        switch(modelIndex) {
        case 5:case 6:case 8:case 23:case 24:case 47:case 62:case 67:case 68:case 74:return true;
        default:return car.tier>=static_cast<int>(level);
        }
    }
    if(!(car.flags&0xf0000u) || !(car.flags&8u)) return car.tier>=static_cast<int>(level);
    if(car.recordKey>=0x965fu && car.recordKey<=0x9666u) return level<=car.recordKey-0x965fu+1;
    if(car.recordKey>=0x13624eu && car.recordKey<=0x136253u) return level<=car.recordKey-0x13624eu+9;
    switch(car.recordKey) {
    case 0x02d642b8u:case 0x03d3401au:case 0x03d8a6d1u:case 0x363a1feau:case 0x54653c71u:
    case 0x54655133u:case 0x582f21d9u:case 0x634d1bd2u:case 0xe1075862u:case 0xe115ead0u:return collectors;
    case 0x2cf370f0u:case 0x03a94520u:return (careerFlags&(1u<<14))!=0;
    case 0x34498eb2u:return (careerFlags&(1u<<18))!=0;
    case 0xcb6aaf2fu:return (careerFlags&(1u<<15))!=0;
    case 0x2cf385b2u:return (careerFlags&(1u<<16))!=0;
    default:return false;
    }
}
}

bool ReadNativeCareerBounty(Bytes profile,std::uint32_t& bounty,std::string& error) {
    // UserProfile::WriteProfileFields writes the career, global, name, music,
    // display settings, then the unchanged 8CC8-byte FEPlayerCarDB image.
    constexpr unsigned databaseOffset=0x10+0x59f9+4+0x20+0xf0+0x84;
    if(profile.size()<databaseOffset+0x8cc8){error="truncated player car database for bounty";return false;}
    const auto database=profile.subspan(databaseOffset,0x8cc8);
    // TotalBounty 590500: traverse records as 580F40, read row+10 through
    // visitor 56EDC0, then add the history of sold cars at database+8CA0.
    unsigned total=0;
    for(unsigned index=0;index<200;++index){
        const auto record=index*0x14;
        if(Word(database,record)==0xffffffffu)continue;
        const auto flags=Word(database,record+0xc)&0x000f0002u;
        if(!(flags&0xffff0000u)||!(flags&0xffffu))continue;
        const auto career=database[record+0x11];
        if(career>25)continue;
        const auto row=0x8728+career*0x38;
        if(database[row]!=0xff)total+=Word(database,row+0x10);
    }
    bounty=total+Word(database,0x8ca0); // Preserve DWORD wrap.
    return true;
}

std::string FormatNativeCareerAmount(std::uint32_t amount) {
    char text[64];
    const memory::GameFormatArgument values[]{memory::GameFormatArgument::Word(amount)};
    memory::GameFormatArguments arguments(values);
    memory::GameFormatSink sink{text,sizeof(text)-1,0,{},0};
    memory::FormatGameText(sink,"%$d",arguments,memory::GameFormattingEnvironment(nullptr));
    return text;
}

bool NativePlayerCarCatalog::Load(const std::filesystem::path& root,Bytes profile,
        std::string& error,bool collectorsEdition,bool unlockAll) {
    constexpr unsigned kCarDatabase = 0x10+0x59f9+4+0x20+0xf0+0x84;
    if(!profile.empty() && profile.size()<kCarDatabase+0x8cc8) {
        error="truncated player car database";return false;
    }
    Attributes attributes;
    std::vector<std::uint8_t> initial;
    if (profile.empty()) {
        unsigned checksum;
        if (!ReadInitialDatabase(root,checksum,error,&attributes,&initial)) return false;
    } else {
        // A loaded profile already contains the complete FEPlayerCarDB image.
        std::string career;
        if (!ReadCarResources(root,attributes,nullptr,career,error)) return false;
    }
    NativeCarPartResolver parts;
    if(!parts.Load(root,error)) return false;
    const Bytes database=profile.empty()?Bytes(initial):profile.subspan(kCarDatabase,0x8cc8);
    // CareerSettings::WriteFixedFields follows the gameplay block at 0x4010.
    const unsigned level=profile.empty()?15:profile[0x4014];
    const unsigned careerFlags=profile.empty()?0:Word(profile,0x401b);
    constexpr std::string_view makers[]{"","BMW","FORD","SUBARU","PORSCHE","AUDI","MAZDA",
        "GENERAL_MOTORS","DODGE","TOYOTA","MITSUBISHI","MCLAREN","MERCEDES","NISSAN","LOTUS",
        "LAMBORGHINI","RENAULT","LEXUS","PONTIAC","CHEVROLET","VAUXHALL","ASTONMARTIN",
        "VOLKSWAGEN","FIAT","CADILLAC","CORVETTE"};
    std::vector<NativePlayerCar> cars;
    constexpr const char* offences[]{"speeding","racing","reckless_driving","assault","hit_and_run","damage","resisting_arrest","off_road"};
    std::array<unsigned,8> fines{};
    for(unsigned i=0;i<fines.size();++i) {
        if(const auto* collection=attributes.Find(0x2870de90u,::nfs::HashString(offences[i]))) {
            const auto& image=attributes.Owner(*collection);
            if(image.Range(collection->base,4))fines[i]=image.Word(collection->base);
        }
    }
    for(unsigned slot=0;slot<200;++slot) {
        const auto offset=slot*20;
        const auto key=Word(database,offset);
        if(key==0xffffffffu) continue;
        NativePlayerCar car;
        car.recordKey=key;car.frontendKey=Word(database,offset+4);
        car.physicsKey=Word(database,offset+8);car.flags=Word(database,offset+12);
        // FEPlayerCarDB::GetCareerRecord / ReadVehicleHeat56F7B0: record+11
        // selects the 38-byte career row, whose +0C cell is binary32 heat.
        const unsigned career=database[offset+0x11];
        if(career<=25) {
            const unsigned row=0x8728+career*0x38;
            if(database[row]!=0xff) {
                car.heat=std::bit_cast<float>(Word(database,row+0xc));
                if(!std::isfinite(car.heat)){error="nonfinite saved career vehicle heat";return false;}
                car.hasCareerHeat=true;
                car.bounty=Word(database,row+0x10);
                car.impoundState=database[row+4];
                car.strikeBoxes=database[row+2];
                car.strikes=std::bit_cast<std::int8_t>(database[row+3]);
                unsigned short total=0;
                for(unsigned i=0;i<fines.size();++i) {
                    const unsigned count=database[row+0x18+i*2] | (unsigned(database[row+0x19+i*2])<<8);
                    total+=count;car.fines+=count*fines[i];
                }
                if(!total)car.fines=0;
            }
        }
        const auto* fe=attributes.Find(0x85885722u,car.frontendKey);
        const auto* vehicle=attributes.Find(0x4a97ec8fu,car.physicsKey);
        if(!fe || !vehicle) {error="missing player car attribute collection";return false;}
        const auto& feImage=attributes.Owner(*fe);
        const auto& vehicleImage=attributes.Owner(*vehicle);
        if(!feImage.Range(fe->base,0x5a) || !vehicleImage.Range(vehicle->base,0x20)) {
            error="truncated player car attribute base";return false;
        }
        car.price=feImage.Word(fe->base+0x4c); // Attribute_581730
        car.modelName=vehicleImage.String(vehicleImage.Pointer(vehicle->base+0x1c));
        if(car.modelName.empty()) {error="missing player car model name";return false;}
        const auto displayName=feImage.String(feImage.Pointer(fe->base+0x18));
        const auto makerIndex=feImage.bytes[fe->base+0x40];
        const auto maker=makerIndex<std::size(makers)?makers[makerIndex]:std::string_view{};
        car.nameHash=maker.empty()?0x9bb9ccc3u:NameHash("CARNAME_"+std::string(maker)+"_"+displayName);
        car.makerLogo=NameHash(maker.empty()?"GENERIC_LOGO_128":"CARSELECT_MANUFACTURER_"+std::string(maker));
        car.secondaryLogo=NameHash(maker.empty()?"GENERIC_LOGO_256":"SECONDARY_LOGO_"+displayName);
        car.tier=feImage.bytes[fe->base+0x59];
        car.modelIndex=parts.ModelIndex(car.modelName);
        car.locked=!AvailableCar(car,car.modelIndex,level,careerFlags,collectorsEdition,unlockAll);
        // Career GarageScreen::PopulationMode=2 uses CompareRecordByte
        // 58A5F0; Quick Race's model exceptions in 58A0D0 do not apply.
        car.careerAvailable=unlockAll || car.tier>=static_cast<int>(level);
        const unsigned custom=database[offset+16];
        if(custom<=0x4b) {
            for(unsigned i=0;i<car.hudParts.size();++i) {
                const unsigned at=0xfa0+custom*0x198+(0x84+i)*2;
                car.hudParts[i]=static_cast<std::int16_t>(unsigned(database[at])|(unsigned(database[at+1])<<8));
            }
        }
        for(unsigned slot=0;slot<car.parts.size();++slot) {
            if(custom<75) {
                const unsigned at=0xfa0+custom*0x198+slot*2;
                car.parts[slot]=static_cast<std::int16_t>(unsigned(database[at])|(unsigned(database[at+1])<<8));
            } else {
                // ApplyDefaultParts 7594A0 skips stock vinyl and all decal slots.
                const bool empty=slot==77 || (slot>=83 && slot<=130) || (slot==58 && car.modelIndex==4);
                car.parts[slot]=empty ? -1 : static_cast<std::int16_t>(parts.Resolve(car.modelName,slot,0));
            }
        }
        if(custom<75) {
            car.hasUpgradePackage=true;
            for(unsigned i=0;i<8;++i)car.upgrades[i]=Word(database,0xfa0+custom*0x198+0x118+i*4);
        }
        cars.push_back(std::move(car));
    }
    if(cars.empty()) {error="player car catalogue is empty";return false;}
    // DefaultCarKey 57FB50 reads DEFAULT.frontend's pvehicle reference.
    unsigned defaultPhysics = 0;
    if(const auto* defaults=attributes.Find(0x85885722u,0xeec2271au)) {
        const auto& image=attributes.Owner(*defaults);
        if(image.Range(defaults->base,0x14)) defaultPhysics=image.Word(defaults->base+0x10);
    }
    unsigned defaultRecord=0xffffffffu;
    for(const auto& car:cars) if((car.flags&0xf0000u) && (car.flags&1u) && !car.locked) {
        if(defaultRecord==0xffffffffu) defaultRecord=car.recordKey;
        if(car.physicsKey==defaultPhysics) {defaultRecord=car.recordKey;break;}
    }
    NativeCarPerformance performance;
    if(!performance.Load(root,error)) return false;
    std::vector<RaceVehicleSpan> spans;
    std::unordered_map<unsigned,std::string> raceModels;
    for(const auto& image:attributes.images)for(const auto* vehicle:CollectionOrder(image,0x4a97ec8fu)) {
        if(image.Range(vehicle->base,0x20))
            raceModels.emplace(vehicle->key,image.String(image.Pointer(vehicle->base+0x1c)));
        const auto* bounds=performance.FindBounds(vehicle->key);
        const auto allowed=attributes.Value(*vehicle,0x6df0abfeu);
        if(bounds && !allowed.empty() && allowed.front())
            spans.push_back({vehicle->key,bounds->low,bounds->high});
    }
    raceModels_=std::move(raceModels);
    raceParts_=std::move(parts);
    raceSpans_=std::move(spans);
    for(auto& car:cars)car.performanceValid=performance.Read(car,car.performance,error);
    error.clear();
    cash_=profile.empty()?0:Word(profile,0x4015);
    releaseMarkers_=extraStrikeMarkers_=0;
    constexpr unsigned markerBank=0x4289+0x12c4+57*8;
    if(profile.size()>=markerBank+63*12)for(unsigned i=0;i<63;++i){
        const auto row=markerBank+i*12;
        if(Word(profile,row+4)!=0 || Word(profile,row+8)!=1)continue;
        if(Word(profile,row)==0x14)++extraStrikeMarkers_;
        if(Word(profile,row)==0x15)++releaseMarkers_;
    }
    // AnyFree_56ED10 and AnyFree_56ED30 inspect independent slot tables.
    freeCustomSlot_=false;
    if(cars.size()<200) {
        for(unsigned slot=0;slot<75;++slot) {
            if(database[0x1134+slot*0x198]==0xff) {freeCustomSlot_=true;break;}
        }
    }
    cars_=std::move(cars);careerTier_=static_cast<int>(level);collectorsEdition_=collectorsEdition;
    defaultRecordKey_=defaultRecord;
    return true;
}

const NativePlayerCar* NativePlayerCarCatalog::FindRecord(std::uint32_t key) const {
    const auto record=std::find_if(cars_.begin(),cars_.end(),[key](const auto& car){return car.recordKey==key;});
    return record==cars_.end()?nullptr:&*record;
}

bool NativePlayerCarCatalog::RandomRaceRide(unsigned physicsKey,NativePlayerCarRide& ride,std::string& error) const {
    const auto model=raceModels_.find(physicsKey);
    if(model==raceModels_.end() || model->second.empty()) {
        error="race opponent has no pvehicle model name";return false;
    }
    NativePlayerCarRide stock;
    stock.physicsKey=physicsKey;
    stock.modelName=model->second;
    return raceParts_.MakeRandomRaceRide(stock,collectorsEdition_,ride,error);
}

std::vector<unsigned> NativePlayerCarCatalog::RaceVehicles(const std::array<float,3>& player,float minimum) const {
    // Grow player extents, advance by .2 and clamp each coordinate (603EB0).
    const auto high=math::WithPrecision([&]<class Real>() {
        std::array<float,3> result{};
        for(unsigned axis=0;axis<3;++axis) {
            const Real raised=Real(std::max(minimum,player[axis]))+Real(.2f);
            result[axis]=!(raised<Real(1))?1.f:std::max(0.f,float(raised));
        }
        return result;
    });
    std::vector<unsigned> keys;
    for(const auto& span:raceSpans_) {
        bool overlap=true;
        for(unsigned axis=0;axis<3;++axis)
            if(span.low[axis]>high[axis] || span.high[axis]<0.f)overlap=false;
        if(overlap)keys.push_back(span.key);
    }
    // 61D8E0 draws from the full list on every swap, even for one element.
    for(unsigned i=0;i<keys.size();++i)std::swap(keys[i],keys[math::RandomBelow(unsigned(keys.size()))]);
    if(keys.size()>3)keys.resize(3);
    return keys;
}

std::vector<NativePlayerCar> NativePlayerCarCatalog::Rivals(int tier) const {
    std::vector<NativePlayerCar> selected;
    for(const auto& car:cars_) {
        const auto mask=car.flags&0xf0001u;
        if(!(mask&0xffffu) || !(mask&0xffff0000u) || car.frontendKey==0xc1c32dafu) continue;
        if(car.tier>=tier-1 && car.tier<=tier+3) selected.push_back(car);
    }
    return selected;
}

}
