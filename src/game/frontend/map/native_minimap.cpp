#include "game/frontend/map/native_minimap.h"
#include "game/frontend/map/native_track_map.h"
#include "game/string/string.h"
#include "game/frontend/map/map_numeric.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/race/routes/native_race_route.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/file/archives/resource_bundle.h"
#include "game/file/archives/resource_block.h"
#include "game/render/resources/texture_archive.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/sine.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/log.h"
#include "platform/game_directory.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>

namespace nfs::frontend::native {
namespace {
using Bytes=std::span<const std::uint8_t>;
unsigned Word(const std::uint8_t* p){unsigned value;std::memcpy(&value,p,4);return value;}
unsigned Hash(std::string_view name){return NativePackageRegistry::NameHash(name);}
template<class F> bool Chunks(Bytes bytes,F visit,std::string& error){
    std::size_t offset=0;
    while(!bytes.empty()){
        if(bytes.size()<8){error="truncated minimap chunk header";return false;}
        const unsigned tag=Word(bytes.data()),size=Word(bytes.data()+4);bytes=bytes.subspan(8);
        if(size>bytes.size()){error="minimap chunk exceeds its owner";return false;}
        if(!visit(tag,bytes.first(size),offset+8))return false;
        bytes=bytes.subspan(size);offset+=size+8;
    }
    return true;
}
bool Frame(Bytes bytes,NativeTrackMapFrame& frame,std::string& error){
    return Chunks(bytes,[&](unsigned tag,Bytes payload,std::size_t){
        if(tag==0x34201u)return frame.Register(payload,error);
        if((tag&0x80000000u)&&tag!=0xb3300000u)return Frame(payload,frame,error);
        return true;
    },error);
}
bool Textures(Bytes bytes,render::TextureArchive& textures,std::string& error){
    return Chunks(bytes,[&](unsigned tag,Bytes payload,std::size_t offset){
        if(tag==0xb3300000u)return textures.RegisterPack(payload,error,offset);
        if(tag&0x80000000u)return Textures(payload,textures,error);
        return true;
    },error);
}
void Slot(NativeObject& object,unsigned offset,float value){
    if(offset/4<object.slots.size())object.slots[offset/4]=std::bit_cast<unsigned>(value);
    object.flags|=0x02400000u;
}
void Show(NativePackage& package,NativeObject& object){
    object.flags=(object.flags&~1u)|0x02400000u;
    for(auto parent=object.parent;parent!=kNoObject;parent=package.Objects()[parent].parent)
        package.Objects()[parent].flags=(package.Objects()[parent].flags&~1u)|0x02400000u;
}
}
void SetMapHeading(NativeObject& object,float degrees){
    const float angle=degrees*0.01745329238474369f;
    const float c=std::cos(angle),s=std::sin(angle);
    const float rows[16]{c,s,0,0,-s,c,0,0,0,0,1,0,0,0,0,1};
    float quaternion[4];math::QuaternionFromRows(quaternion,rows);
    for(unsigned i=0;i<4;++i)Slot(object,0x28+i*4,quaternion[i]);
}

struct NativeMinimap::State final : MinimapServices,MinimapVehicle,MinimapPlayer {
    NativePackage* package=nullptr;
    NativeObject* group=nullptr;
    NativeObject* marker=nullptr;
    NativeObject* north=nullptr;
    std::vector<std::pair<NativeObject*,bool>> visibility;
    bool enabled=false;
    void SetMode(std::uint8_t mode) {
        const bool next=mode!=2;
        if(enabled && !next)for(auto& [object,hidden]:visibility)hidden=(object->flags&1u)!=0;
        if(!enabled && next)for(auto& [object,hidden]:visibility)object->flags=(object->flags&~1u)|unsigned(hidden);
        enabled=next;
        // DetermineFeatures57CA60 sends no map feature10000 in mode2.
        numeric.enabledLow=next?0x10000u:0;
        if(!next)for(auto& [object,hidden]:visibility)object->flags|=1u;
    }
    std::array<NativeObject*,8> opponents{},police{};
    unsigned policePulse=0;
    NativeObject* safehouse=nullptr;
    NativeObject* checkpoint=nullptr;
    NativeObject* selection=nullptr;
    struct Facility { unsigned kind,key;std::array<float,3> position;bool enabled=true; };
    std::vector<Facility> facilities;
    struct RankedFacility {unsigned index;int distance;};
    std::vector<RankedFacility> facilityOrder;
    std::array<std::array<NativeObject*,8>,5> facilityArt{};
    unsigned facilityMask=0;
    bool raceActive=false,pursuitActive=false,cooldown=false,cinematic=false;
    bool AllowsFacility(unsigned kind) const {
        if(cinematic)return false;
        // UpdateTriggers/UpdatePursuit -> UpdateIconVisibility 5FDAE0.
        if(kind<3)return !raceActive && (!pursuitActive || (kind==0 && cooldown));
        return pursuitActive && (kind==3?cooldown:!cooldown);
    }
    bool LoadTrackIcons(const std::filesystem::path&,std::string&);
    bool frameReady=false;
    bool LoadFacilities(const std::filesystem::path&,std::string&);
    void PublishFacilities();
    void PlaceMarker(NativeObject&,const float* position,const float* facing,bool bright=false);
    std::array<NativeObject*,4> objects{};
    std::array<std::vector<std::uint8_t>,64> packed,decoded;
    std::array<short,4> wanted{-32768,-32768,-32768,-32768};
    std::unique_ptr<render::TextureArchive> textures=std::make_unique<render::TextureArchive>();
    void* device=nullptr;
    MapTrack trackFrame{};
    MapArt tiles[4],art;
    int userMode=0;
    unsigned inRace=1;
    unsigned char raceRotates=1,freeRoamRotates=1;
    float maximumSpeed=100,arrowX=0,arrowY=0;
    MinimapEnvironment environment{userMode,inRace,raceRotates,freeRoamRotates,maximumSpeed,arrowX,arrowY};
    MinimapNumeric numeric{*this,environment};
    std::array<float,3> position{},facing{0,0,1};
    float speed=0;
    float hudOffset=0;
    std::array<float,5> originalAcross{};
    std::string stem,error;
    MinimapVehicle* Vehicle() override{return this;}
    const float* Position() override{return position.data();}
    const float* Facing() override{return facing.data();}
    bool Speed(math::Calculation& result) override{result=speed;return true;}
    MapTrack* FindTrack() override{return &trackFrame;}
    unsigned TileTexture(int cell,char* text,unsigned capacity) override{
        if(cell<0||cell>=int(packed.size()))return 0;
        std::snprintf(text,capacity,"%s_CHOP%d",stem.c_str(),cell);return Hash(text);
    }
    void ReconcileTiles(const short* cells,unsigned count) override{
        if(!error.empty()||count!=4)return;
        if(std::equal(wanted.begin(),wanted.end(),cells))return;
        // ChoppedMinimapCache 5672F0/579900 keeps the four wanted pieces
        // resident within its nine-slot budget. Compressed registrations stay.
        for(unsigned i=0;i<decoded.size();++i)
            if(std::find(cells,cells+count,int(i))==cells+count)decoded[i].clear();
        auto next=std::make_unique<render::TextureArchive>();
        for(unsigned i=0;i<count;++i){
            const int cell=cells[i];if(cell<0||cell>=int(packed.size()))continue;
            if(decoded[cell].empty()&&!file::DecodeResourceBlock(packed[cell],decoded[cell])){
                error="cannot decompress minimap piece "+std::to_string(cell);return;
            }
            if(!native::Textures(decoded[cell],*next,error))return;
        }
        if(device&&!next->Upload(device,error))return;
        textures=std::move(next);std::copy_n(cells,4,wanted.begin());
        LogInfo("Minimap resident %s: tiles %d,%d,%d,%d",stem.c_str(),cells[0],cells[1],cells[2],cells[3]);
    }
    void UpdateTrackArt(MinimapNumeric& map) override{
        SetMapHeading(*marker,map.rotate?0.f:float(map.heading));
        SetMapHeading(*group,map.rotate?-float(map.heading):0.f);
        if(north)SetMapHeading(*north,map.rotate?-float(map.heading):0.f);
    }
    void UpdateArt(MinimapNumeric&,MinimapVehicle*,MinimapPlayer*) override{
        Slot(*group,0x1c,art.position[0]);Slot(*group,0x20,art.position[1]);
        Slot(*group,0x24,art.position[2]);Slot(*group,0x10,art.arrow[0]);Slot(*group,0x14,art.arrow[1]);
        Show(*package,*group);Show(*package,*marker);
        for(unsigned i=0;i<4;++i){
            auto& object=*objects[i];object.resourceHash=tiles[i].textureHash;
            if(!object.resourceHash){object.flags|=1u;continue;}
            Show(*package,object);
            for(unsigned axis=0;axis<2;++axis){
                Slot(object,0x44+axis*4,tiles[i].lower[axis]);Slot(object,0x4c+axis*4,tiles[i].upper[axis]);
            }
            Slot(object,0x54,tiles[i].corners[0]);Slot(object,0x58,tiles[i].corners[1]);
            Slot(object,0x6c,tiles[i].corners[2]);Slot(object,0x70,tiles[i].corners[3]);
        }
    }
};

bool NativeMinimap::State::LoadFacilities(const std::filesystem::path& root,std::string& failure) {
    // GameplayTrigger::ConfigureIcon (601Dxx): these three inherited trigger
    // types create facility WorldIcons from the gpcore placement records.
    constexpr unsigned parents[]{0x326427bbu,0x73049919u,0x4698966bu};
    attrib::NativeAttributeAccess attributes;
    if(!attributes.image.Load(root/"GLOBAL/gameplay.bin","gpcore",failure))return false;
    for(const auto& collection:attributes.image.collections) {
        if(collection.owner!=0x5cea9d46u)continue;
        const auto* current=&collection;
        unsigned kind=3;
        for(unsigned depth=0;current && depth<1024;++depth) {
            for(unsigned i=0;i<3;++i)if(current->parent==parents[i])kind=i;
            if(kind<3 || !current->parent)break;
            current=attributes.image.Find(collection.owner,current->parent);
        }
        if(kind==3)continue;
        race::native::NativeRacePose pose;
        if(!race::native::ReadNativeRacePlacement(attributes,collection.key,pose,failure))return false;
        facilities.push_back({kind,collection.key,pose.position});
    }
    if(!LoadTrackIcons(root,failure))return false;
    facilityOrder.reserve(facilities.size());
    return true;
}
bool NativeMinimap::State::LoadTrackIcons(const std::filesystem::path& root,std::string& failure) {
    std::ifstream manifest(platform::BundledAssetPath("manifests/race-world.txt"));
    if(!manifest){failure="cannot open minimap track manifest";return false;}
    // 7270B0 aligns each 48-byte streamed record after the bChunk header;
    // 5EBE70 creates kind12 only for the case-sensitive IconMarker key.
    const unsigned iconMarker=str::Hash("IconMarker");
    const auto point=[](const std::uint8_t* p) {
        return std::array<float,3>{-std::bit_cast<float>(Word(p+4)),
            std::bit_cast<float>(Word(p+8)),std::bit_cast<float>(Word(p))};
    };
    const auto scan=[&](auto&& self,Bytes bytes,std::size_t base,unsigned depth)->bool {
        if(depth>12){failure="minimap track chunk nesting exceeds image";return false;}
        return Chunks(bytes,[&](unsigned tag,Bytes payload,std::size_t offset) {
            if(tag==0x34146u) {
                const auto absolute=base+offset;
                const auto pad=((absolute+15)&~std::size_t(15))-absolute;
                if(pad>payload.size()){failure="truncated minimap marker alignment";return false;}
                for(auto p=pad;p+48<=payload.size();p+=48)if(Word(payload.data()+p+8)==iconMarker)
                    facilities.push_back({4,Word(payload.data()+p+12),point(payload.data()+p+16)});
            } else if(tag==0x3414au) {
                for(std::size_t p=0;p<payload.size();) {
                    if(payload.size()-p<0x44){failure="truncated minimap zone";return false;}
                    unsigned short stride;std::memcpy(&stride,payload.data()+p+0x42,2);
                    if(stride<0x44 || stride>payload.size()-p){failure="invalid minimap zone stride";return false;}
                    // RefreshZoneIcons5EF640 enumerates every kind8 zone,
                    // using its authored point (+4,+8,+14), not its polygon centroid.
                    if(Word(payload.data()+p)==8) {
                        const unsigned position[]{Word(payload.data()+p+4),Word(payload.data()+p+8),Word(payload.data()+p+0x14)};
                        facilities.push_back({3,0,point(reinterpret_cast<const std::uint8_t*>(position))});
                    }
                    p+=stride;
                }
            } else if(tag&0x80000000u)return self(self,payload,base+offset,depth+1);
            return true;
        },failure);
    };
    std::string line;unsigned tracks=0;
    while(std::getline(manifest,line)) {
        std::istringstream row(line);std::string kind,path;
        if(!(row>>kind>>path) || kind!="track")continue;
        std::replace(path.begin(),path.end(),char(92),'/');
        file::ResourceBundle bundle;
        if(!bundle.Read(root/path,failure) || !scan(scan,bundle.Bytes(),0,0))return false;
        ++tracks;
    }
    if(!manifest.eof() || !tracks){failure="invalid minimap track manifest";return false;}
    return true;
}

void NativeMinimap::State::PublishFacilities() {
    if(checkpoint)checkpoint->flags|=1u;
    if(selection)selection->flags|=1u;
    if(!enabled||!frameReady)return;
    constexpr unsigned masks[]{0x00200000u,0x00800000u,0x00400000u,0x02000000u,0x04000000u};
    for(auto& category:facilityArt)for(auto* icon:category)if(icon)icon->flags|=1u;
    // GatherVisibleIcons (5E4940) sorts integer squared-distance keys.
    // Preserve authored order for ties and compute each visible key once.
    facilityOrder.clear();
    math::WithPrecision([&]<class Real>() {
        for(unsigned i=0;i<facilities.size();++i) {
            const auto& facility=facilities[i];
            if(!facility.enabled || !AllowsFacility(facility.kind) || !(facilityMask&masks[facility.kind]))continue;
            const auto& point=facility.position;
            const Real dx=Real(point[2])-position[2],dz=Real(point[1])-position[1];
            facilityOrder.push_back({i,math::IntegerConversion::ToInt32(dx*dx+dz*dz)});
        }
    });
    std::stable_sort(facilityOrder.begin(),facilityOrder.end(),[](const auto& a,const auto& b){return a.distance<b.distance;});
    unsigned taken[5]{};
    for(const auto& item:facilityOrder) {
        const auto& facility=facilities[item.index];
        if(taken[facility.kind]>=8)continue;
        auto* icon=facilityArt[facility.kind][taken[facility.kind]++];
        // PlaceRadarBlip supplies the original radial clamp and distance fade.
        // Gameplay facilities stay upright, unlike vehicle heading arrows.
        if(icon)PlaceMarker(*icon,facility.position.data(),nullptr);
    }
}

NativeMinimap::NativeMinimap()=default;
NativeMinimap::~NativeMinimap()=default;
bool NativeMinimap::Bound() const{return state_&&state_->package!=nullptr;}
render::TextureArchive* NativeMinimap::Textures(){return state_?state_->textures.get():nullptr;}

bool NativeMinimap::PrepareResources(const std::filesystem::path& root,std::string_view event,std::string& error){
    auto next=std::make_unique<State>();auto& s=*next;
    if(!s.LoadFacilities(root,error))return false;
    NativeTrackMapFrame frame;
    for(const auto path:{"GLOBAL/GLOBALA.BUN","GLOBAL/GlobalB.lzc"}){
        file::ResourceBundle bundle;if(!bundle.Read(root/path,error)||!Frame(bundle.Bytes(),frame,error))return false;
    }
    if(frame.span<=0){error="minimap world descriptor 2000 is absent";return false;}
    s.trackFrame.originX=frame.originX;s.trackFrame.originY=frame.originY;s.trackFrame.span=frame.span;
    // HudLayoutResources::SelectMinimapName 57BEC0 uses this event's own
    // installed road artwork, then replaces dots before opening the file.
    s.stem="MINI_MAP";
    if(!event.empty()){s.stem+='_';s.stem+=event;}
    std::replace(s.stem.begin(),s.stem.end(),'.','_');
    file::ResourceBundle bundle;if(!bundle.Read(root/"TRACKS/L2RA"/(s.stem+".BIN"),error))return false;
    unsigned piece=0;
    if(!Chunks(bundle.Bytes(),[&](unsigned tag,Bytes payload,std::size_t){
        if(tag!=0x3a100u)return true;
        if(piece>=s.packed.size()){error="too many chopped minimap pieces";return false;}
        s.packed[piece++].assign(payload.begin(),payload.end());return true;
    },error))return false;
    if(piece!=64){error="minimap does not contain its complete 8x8 tile grid";return false;}
    state_=std::move(next);error.clear();return true;
}
bool NativeMinimap::Bind(NativePackage& package,render::TextureArchive& shared,void* device,
        const std::filesystem::path& root,std::string_view event,std::string& error){
    return PrepareResources(root,event,error)&&BindPrepared(package,shared,device,error);
}
bool NativeMinimap::BindPrepared(NativePackage& package,render::TextureArchive& shared,void* device,
        std::string& error,const render::TextureArchive* hudTextures){
    if(!state_){error="minimap resources were not prepared";return false;}
    auto& s=*state_;s.package=&package;s.device=device;
    s.visibility.clear();s.frameReady=false;s.wanted.fill(-1);
    s.numeric.flagsHigh=s.numeric.enabledHigh=0;
    s.numeric.heading=s.numeric.normalizedX=s.numeric.normalizedY=0;
    s.numeric.rotate=0;s.numeric.track=nullptr;
    s.hudOffset=s.arrowX=0;
    for(auto& facility:s.facilities)facility.enabled=true;
    s.group=package.FindHash(Hash("TRACK_MAP"));s.marker=package.FindHash(Hash("PLAYERCARINDICATOR"));
    s.north=package.FindHash(Hash("MINIMAP_NORTH_INDICATOR"));
    if(!s.group||!s.marker){error="HUD is missing its original minimap group/marker";return false;}
    for(unsigned i=0;i<s.opponents.size();++i)
        s.opponents[i]=package.FindHash(Hash("MMICON_AIRACER_"+std::to_string(i)));
    for(unsigned i=0;i<s.police.size();++i)
        s.police[i]=package.FindHash(Hash("MMICON_COPCAR_"+std::to_string(i)));
    s.safehouse=package.FindHash(Hash("SAFEHOUSEINDICATOR_0"));
    constexpr const char* names[]{"SAFEHOUSEINDICATOR_","CAR_LOT_","SHOP_","HIDING_SPOT_","PURSUIT_BREAKER_"};
    for(unsigned kind=0;kind<5;++kind)for(unsigned i=0;i<8;++i)
        s.facilityArt[kind][i]=package.FindHash(Hash(std::string(names[kind])+std::to_string(i)));
    for(unsigned i=0;i<4;++i){
        auto* object=package.FindHash(Hash("TRACK_MAP"+std::to_string(i+1)));
        if(!object||object->kind!=12||object->slots.size()<0x74/4){error="HUD is missing a native minimap tile";return false;}
        unsigned mask=0;for(const auto& record:object->records)
            if(record.tag==0x314du&&record.bytes.size()>=4)mask=Word(record.bytes.data());
        if(!mask||(!shared.Find(mask)&&(!hudTextures||!hudTextures->Find(mask)))){error="HUD minimap mask texture is not resident";return false;}
        s.objects[i]=object;s.numeric.tiles[i]=&s.tiles[i];
        s.originalAcross[i]=object->FloatAt(0x1c);
        const float corners[]{object->FloatAt(0x54),object->FloatAt(0x58),object->FloatAt(0x6c),object->FloatAt(0x70)};
        std::copy_n(corners,4,s.numeric.tileCorners[i]);
    }
    s.numeric.art=&s.art;s.numeric.flagsLow=0x40010000u;s.numeric.enabledLow=0;
    s.originalAcross[4]=s.marker->FloatAt(0x1c);
    s.numeric.originX=s.group->FloatAt(0x1c);s.numeric.originY=s.group->FloatAt(0x20);
    s.numeric.depthWord=s.group->WordAt(0x24);s.numeric.zoom=1;
    const auto remember=[&](NativeObject* object){
        if(object && std::none_of(s.visibility.begin(),s.visibility.end(),[&](const auto& entry){return entry.first==object;}))
            s.visibility.emplace_back(object,(object->flags&1u)!=0);
    };
    // Minimap::BindFixedArt publishes separate roots; TRACK_MAP alone does
    // not hide north, tint, the target ring or vehicle/facility icons.
    for(auto name:{"TRACK_MAP","MINIMAP_NORTH_INDICATOR","PLAYERCARINDICATOR","PLAYERCARINDICATOR2",
            "TRACKMAPTARGETRING","MAP_COLOR_TINT","HELICOPTER_ICON_GROUP","HELICOPTER_LINE_OF_SIGHT"})remember(package.FindHash(Hash(name)));
    for(auto* object:s.objects)remember(object);
    for(auto* object:s.opponents)remember(object);
    for(auto* object:s.police)remember(object);
    s.checkpoint=package.FindHash(Hash("MMICON_CHECKPOINT"));
    s.selection=package.FindHash(0xe8741681u);
    remember(s.checkpoint);remember(s.selection);
    remember(s.safehouse);
    for(const auto& category:s.facilityArt)for(auto* object:category)remember(object);
    s.SetMode(2);
    LogInfo("Minimap bound %s, world frame %.3f,%.3f span %.3f",s.stem.c_str(),s.trackFrame.originX,s.trackFrame.originY,s.trackFrame.span);
    error.clear();return true;
}

bool NativeMinimap::Update(const float* position,const float* facing,float speed,
        bool inRace,std::uint8_t mapMode,std::string& error){
    if(!state_){error="minimap has no bound HUD";return false;}
    auto& s=*state_;std::copy_n(position,3,s.position.begin());std::copy_n(facing,3,s.facing.begin());
    s.policePulse=(s.policePulse+1)%9;
    s.SetMode(mapMode);
    s.speed=speed;s.inRace=inRace;s.raceRotates=s.freeRoamRotates=mapMode!=0;
    if(!s.enabled){error.clear();return true;}
    MinimapPlayer* volatile player=&s;volatile unsigned speedWord=0;s.numeric.UpdateFrame(player,speedWord);
    s.frameReady=true;s.PublishFacilities();
    if(!s.error.empty()){error=s.error;return false;}
    error.clear();return true;
}

void NativeMinimap::SetOpponent(unsigned index,const float* position,const float* facing) {
    if(!state_ || index>=state_->opponents.size())return;
    auto& s=*state_;
    auto* icon=s.opponents[index];
    if(!icon)return;
    s.PlaceMarker(*icon,position,facing);
}
void NativeMinimap::SetPolice(unsigned index,const float* position,const float* facing) {
    if(!state_||index>=state_->police.size())return;
    auto* icon=state_->police[index];
    if(!icon)return;
    if(!position){icon->flags|=1u;return;}
    state_->PlaceMarker(*icon,position,facing);
    // Minimap::UpdateCopElements (579E00) pulses the attached ground units.
    const unsigned tick=state_->policePulse;
    const unsigned colour=tick<=2?0xff0000ffu:tick>=4 && tick<=6?0xffa00000u:0xffccccccu;
    for(unsigned channel=0;channel<3;++channel)icon->slots[channel]=(colour>>(8*channel))&255u;
}
void NativeMinimap::SetScriptedCheckpoint(const float* position,bool visible){
    if(!state_)return;auto& s=*state_;
    if(s.checkpoint)s.checkpoint->flags|=1u;
    if(s.selection)s.selection->flags|=1u;
    if(!visible||!position||!s.checkpoint||!s.enabled||!s.frameReady||s.cinematic||!(s.facilityMask&0x01000000u))return;
    // WorldIcon kind15, Latch51FA10 bit80: PlaceGameplayElement keeps
    // this bright marker even when NavigateIncoming did not engage GPS.
    s.PlaceMarker(*s.checkpoint,position,nullptr,true);
}

void NativeMinimap::SetSafehouse(const float* position) {
    if(state_ && state_->safehouse && state_->AllowsFacility(0) &&
       (state_->facilityMask&0x00200000u))state_->PlaceMarker(*state_->safehouse,position,nullptr);
}
void NativeMinimap::ClearBreakerIconsWithinSphere(const float* position,float radius) {
    if(!state_)return;
    // GameplayManager5E4850 clears bit0 only on kind12 WorldIcons. Both the
    // source and these real streamed marker positions use the physics basis.
    for(auto& facility:state_->facilities) {
        if(facility.kind!=4)continue;
        const bool within=math::WithPrecision([&]<class Real>() {
            const auto round=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
            const auto dx=round(math::Calculation(position[2])-facility.position[2]);
            const auto dy=round(math::Calculation(position[0])-facility.position[0]);
            const auto dz=round(math::Calculation(position[1])-facility.position[1]);
            const auto squared=round(round(round(dx*dx)+round(dy*dy))+round(dz*dz));
            return round(math::Calculation(radius)*radius)>=squared;
        });
        if(within)facility.enabled=false;
    }
    state_->PublishFacilities();
}
void NativeMinimap::SetFacilityMask(unsigned mask)
 {
    if(state_){state_->facilityMask=mask;state_->PublishFacilities();}
}
void NativeMinimap::SetGameplayState(bool raceActive,bool pursuitActive,bool cooldown,bool cinematic) {
    if(!state_)return;
    auto& s=*state_;
    s.raceActive=raceActive;s.pursuitActive=pursuitActive;s.cooldown=cooldown;s.cinematic=cinematic;
    s.PublishFacilities();
}
void NativeMinimap::SetHudOffset(float offset) {
    if(!state_)return;
    auto& s=*state_;s.hudOffset=offset;s.arrowX=-offset;
    // ShiftAttachedRows (5678A0) shifts the four tile placements and player
    // marker separately from the static left-edge art. Always use their
    // original coordinates, so repeated resizes do not accumulate a shift.
    for(unsigned i=0;i<4;++i)Slot(*s.objects[i],0x1c,s.originalAcross[i]-offset);
    Slot(*s.marker,0x1c,s.originalAcross[4]-offset);
    // This call also follows HUD animation advance; retain live facility
    // positions at the same publication boundary as the player marker.
    s.PublishFacilities();
}
void NativeMinimap::State::PlaceMarker(NativeObject& markerObject,const float* position,const float* facing,bool bright) {
    auto& s=*this;
    if(!s.enabled){markerObject.flags|=1u;return;}
    auto* icon=&markerObject;
    // Minimap::PlaceRacerElements -> PlaceRadarBlip 5675D0.
    const auto& map=s.numeric;
    math::WithPrecision([&]<class Real>() {
        const Real inverse=Real(1)/s.trackFrame.span;
        const Real east=(Real(position[2])-s.trackFrame.originX)*inverse;
        const float north=math::StoreCalculation32((Real(s.trackFrame.originY)+position[0])*inverse+Real(1));
        const float across=math::StoreCalculation32((east-map.normalizedX)*map.zoom);
        const float along=math::StoreCalculation32((Real(north)-map.normalizedY)*map.zoom);
        const Real angle=Real(map.heading)*Real(0.017453292f);
        const float sine=math::StoreCalculation32(math::SineOfRadians(math::StoreCalculation32(angle)));
        const float cosine=math::StoreCalculation32(math::SineOfRadians(math::StoreCalculation32(angle+Real(1.5707964f))));
        Real side=Real(sine)*along+Real(cosine)*across;
        const Real forward=Real(cosine)*along-Real(sine)*across;
        float down=math::StoreCalculation32(forward);
        const Real distance=std::sqrt(forward*down+side*side);
        if(!std::isfinite(distance)){icon->flags|=1u;return;}
        float alpha=1;
        if(distance>Real(.06f)) {
            const Real factor=Real(.06f)/distance;
            side*=factor;
            down=math::StoreCalculation32(factor*down);
            if(distance>Real(.125f))alpha=math::StoreCalculation32(Real(1)-(distance-Real(.125f))*Real(9.523809f));
            if(distance>Real(.23f))alpha=0;
        }
        Slot(*icon,0x1c,math::StoreCalculation32(side*Real(1024)+map.originX-s.hudOffset));
        Slot(*icon,0x20,math::StoreCalculation32(Real(down)*Real(1024)+map.originY));
        if(facing) {
            const auto heading=static_cast<unsigned short>(math::TableAngle(-facing[0],facing[2]));
            SetMapHeading(*icon,math::StoreCalculation32(Real(heading)*Real(0.0054931640625f)-map.heading));
        } else SetMapHeading(*icon,0); // PlaceGameplayElement keeps map facility icons upright.
        if(bright)alpha=1;
        icon->slots[3]=static_cast<unsigned>(Real(alpha)*Real(255));
        Show(*s.package,*icon);
        if(bright && s.selection){
            Slot(*s.selection,0x1c,std::bit_cast<float>(icon->slots[7]));
            Slot(*s.selection,0x20,std::bit_cast<float>(icon->slots[8]));
            Show(*s.package,*s.selection);
        }
    });
}
}
