#include "platform/game_directory.h"
#include "game/render/resources/native_track_archive.h"
#include "game/file/archives/resource_block.h"
#include "game/file/archives/resource_bundle.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/geometry/legacy_geometry.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cctype>
#include <cstring>
#include <fstream>
#include <limits>
#include <sstream>

namespace nfs::render {
namespace {
using Bytes=std::span<const unsigned char>;
unsigned Word(const void* p) {unsigned v;std::memcpy(&v,p,4);return v;}
float Float(const void* p) {return std::bit_cast<float>(Word(p));}
unsigned Short(const void* p) {unsigned short v;std::memcpy(&v,p,2);return v;}
bool Fail(std::string& error,std::string message) {error=std::move(message);return false;}
template<class Visitor> bool Chunks(Bytes bytes,std::size_t offset,Visitor visit,std::string& error) {
    while(!bytes.empty()) {
        if(bytes.size()<8 || Word(bytes.data()+4)>bytes.size()-8) return Fail(error,"truncated native track chunk");
        const unsigned id=Word(bytes.data()),length=Word(bytes.data()+4);
        if(id && !visit(id,bytes.subspan(8,length),offset+8)) return false;
        bytes=bytes.subspan(8+length);offset+=8+length;
    }
    return true;
}
Bytes Aligned(Bytes data,std::size_t offset) {
    const auto padding=(0-offset)&15;
    return padding<=data.size()?data.subspan(padding):Bytes{};
}
}

unsigned NativeTrackArchive::NeighbourhoodName(const float position[3]) const {
    // LocalPlayer6EE360 queries TrackPathManager727480 in render coordinates.
    const float point[]{position[2],-position[0],position[1]};
    for(auto offset:neighbourhoodOffsets_) {
        const auto* zone=trackPathZones_.data()+offset;
        if(point[0]<Float(zone+0x20)||point[1]<Float(zone+0x24)||
           point[0]>Float(zone+0x28)||point[1]>Float(zone+0x2c))continue;
        if(math::PointInsideRingOnStack(point,zone+0x44,Short(zone+0x40)))return Word(zone+0x30);
    }
    return 0;
}

bool NativeTrackArchive::Load(const std::filesystem::path& root,const float position[3],std::string& error,
                              const std::function<bool()>& loadingFrame) {
    return LoadResources(root,position,error,loadingFrame,nullptr);
}
bool NativeTrackArchive::LoadRegion(NativeTrackArchive& previous,const float position[3],std::string& error) {
    // A remove-only request need not reparse any retained section.
    const auto prune=previous.TryPruneRegion(position,error);
    if(prune==PruneResult::Ready) {
        // TextureArchive is move-constructible and owns native image handles.
        // Recreate this moved-from destination without copying those owners.
        auto solids=std::move(previous.retiredSolids_);
        auto textures=std::move(previous.retiredTextures_);
        std::destroy_at(this);std::construct_at(this,std::move(previous));
        // PrepareView checks all model/image borrowers before previous dies.
        previous.retiredSolids_=std::move(solids);
        previous.retiredTextures_=std::move(textures);return true;
    }
    if(prune==PruneResult::Failed)return false;
    return LoadResources(previous.root_,position,error,{},&previous);
}
bool NativeTrackArchive::LoadResources(const std::filesystem::path& root,const float position[3],std::string& error,
        const std::function<bool()>& loadingFrame,NativeTrackArchive* previous) {
    worldEffects_.clear();
    momentMarkers_.clear();trackPathZones_.clear();neighbourhoodOffsets_.clear();models_.clear();
    panoramaSections_.clear();fallbackSections_.clear();
    weatherParameters_.clear();
    physicsBounds_.clear();physicsPlacements_.clear();sceneryParts_.clear();
    instanceOwners_.clear();physicsPlacementOwners_.clear();
    instances_.clear();sections_.clear();loadOrder_.clear();files_.clear();materials_.clear();textures_.UnloadAfter(0);boundaries_.clear();regions_.clear();sceneryGroups_.clear();sceneryRecords_.clear();sceneryFlags_.clear();sceneryRecordIndices_.clear();
    root_=root;
    coarseVisibility_.fill(0);
    if(previous) {
        directory_=std::move(previous->directory_);
        files_=std::move(previous->files_);
        coarseVisibility_=previous->coarseVisibility_;
        textures_.TakeRange(previous->textures_,0,previous->baseTextureCount_);
    } else {
        std::ifstream manifest(::nfs::platform::BundledAssetPath("manifests/race-world.txt"));
        if(!manifest) return Fail(error,"cannot open race-world.txt");
        std::filesystem::path track;
        std::filesystem::path preculler;
        std::string line;
        while(std::getline(manifest,line)) {
            std::istringstream row(line);std::string kind,path;row>>kind;
            if(kind.empty() || kind[0]=='#') continue;
            if(kind=="track") {row>>path;track=root/path;}
            else if(kind=="stream") {unsigned slot;if(!(row>>slot>>path)) return Fail(error,"invalid track stream manifest");files_[slot]=root/path;}
            else if(kind=="texture") {
                if(!(row>>path))return Fail(error,"invalid track texture manifest");
                row>>std::ws;
                std::optional<unsigned> selected;
                if(!row.eof()) {
                    unsigned key;
                    if(!(row>>std::hex>>key))return Fail(error,"invalid track texture key");
                    selected=key;
                }
                if(!textures_.Load(root/path,error,selected))return false;
            }
            else if(kind=="preculler") {if(!(row>>path))return Fail(error,"invalid preculler manifest");preculler=root/path;}
            else return Fail(error,"unknown race-world.txt record: "+kind);
            if(loadingFrame&&!loadingFrame())return false;
        }
        if(track.empty() || !directory_.Read(track,error)) return false;
        if(!preculler.empty()){
            std::ifstream script(preculler);if(!script)return Fail(error,"cannot open track preculler script");
            const auto upper=[](std::string text){for(auto& c:text)c=char(std::toupper(static_cast<unsigned char>(c)));return text;};
            const auto wanted=upper(track.stem().string());
            while(std::getline(script,line)){
                for(auto& c:line)if(c==','||c=='=')c=' ';
                std::istringstream row(line);std::string command,name,unused,verb;float x,y,z;
                if(!(row>>command>>name>>unused>>verb>>unused>>x>>y>>z)||upper(command)!="BOOBOO:"||upper(name)!=wanted)continue;
                const auto index=((unsigned(int(y)>>5)&127)<<7)+(unsigned(int(x)>>5)&127),bit=1u<<(index&7);
                verb=upper(verb);if(verb=="SET")coarseVisibility_[index>>3]|=bit;else if(verb=="CLR")coarseVisibility_[index>>3]&=0xffu-bit;
            }
        }
    }
    if(!Register(directory_.Bytes(),0,nullptr,error,false,previous!=nullptr)) return false;
    baseTextureCount_=textures_.Textures().size();
    // Original BuildDefaultIdentifiers (72DEB0) always requests these shared
    // owners; the actual ranges and their resource lists remain in the file.
    for(auto& section:sections_) if(section->identifier==2400 || section->identifier==2500 || section->identifier==2600 ||
        (section->identifier>=2200 && section->identifier<2400))
        if(!LoadSection(*section,error,previous)||(loadingFrame&&!loadingFrame())) return false;
    return LoadNear(position,650,error,loadingFrame,previous);
}

bool NativeTrackArchive::LoadNear(const float position[3],float radius,std::string& error,
                                  const std::function<bool()>& loadingFrame) {
    return LoadNear(position,radius,error,loadingFrame,nullptr);
}
bool NativeTrackArchive::LoadNear(const float position[3],float radius,std::string& error,
        const std::function<bool()>& loadingFrame,NativeTrackArchive* previous) {
    for(auto& section:sections_) {
        if(section->loaded || section->identifier>=2200) continue;
        // RebindScenery 72BF80 maps the +40 band to its base scenery binding;
        // its resource section still owns the near meshes and collision pack.
        const float x=position[0]-section->x,y=position[1]-section->y;
        const float reach=radius+section->radius;
        if(x*x+y*y<=reach*reach)
            if(!LoadSection(*section,error,previous)||(loadingFrame&&!loadingFrame()))return false;
    }
    // The resident geometry also covers the exact authored visibility list;
    // its distant panorama may lie outside the local collision radius.
    const auto visible=VisibleSections(position);
    for(auto& section:sections_)if(!section->loaded){
        auto wanted=section->identifier;const auto within=wanted%100;
        if(within>=sectionBand_&&within<sectionBand_*2)wanted-=sectionBand_;
        if(std::find(visible.begin(),visible.end(),wanted)!=visible.end())
            if(!LoadSection(*section,error,previous)||(loadingFrame&&!loadingFrame()))return false;
    }
    // Find resolves the last model in directory order, including duplicates within a pack.
    models_.clear();
    for(const auto& section:sections_)for(const auto& model:section->solids.Models())models_[model.key]=&model;
    // The pair sequence in 50CC60 inserts after equal collection keys.
    std::stable_sort(worldEffects_.begin(),worldEffects_.end(),[](const auto& a,const auto& b){return a.key<b.key;});
    return BindPhysicsPlacements(error);
}

bool NativeTrackArchive::LoadSection(Section& section,std::string& error,NativeTrackArchive* previous) {
    if(section.loaded) return true;
    section.firstTexture=textures_.Textures().size();
    if(previous) {
        auto old=std::find_if(previous->sections_.begin(),previous->sections_.end(),[&](const auto& candidate){
            return candidate->loaded && candidate->identifier==section.identifier && candidate->file==section.file &&
                candidate->offset==section.offset && candidate->stored==section.stored && candidate->plain==section.plain;
        });
        if(old!=previous->sections_.end()) {
            auto& resident=**old;
            section.solids=std::move(resident.solids);
            section.metadata=std::move(resident.metadata);
            section.textureCount=resident.textureCount;
            textures_.TakeRange(previous->textures_,resident.firstTexture,resident.textureCount);
            for(const auto& chunk:section.metadata)
                if(!Register(chunk.bytes,chunk.offset,&section,error,false))return false;
            resident.loaded=false;
            section.loaded=true;loadOrder_.push_back(&section);
            return true;
        }
    }
    std::vector<unsigned char> bytes;
    if(!ReadSection(section,bytes,error)) return false;
    if(!Register(bytes,section.offset,&section,error)) {
        error="track section "+std::to_string(section.identifier)+": "+error;return false;
    }
    section.textureCount=textures_.Textures().size()-section.firstTexture;
    section.loaded=true;loadOrder_.push_back(&section);return true;
}

NativeTrackArchive::PruneResult NativeTrackArchive::TryPruneRegion(const float position[3],std::string& error) {
    // RegionAt promotes a cached region. A fresh LoadResources instead starts
    // in file order: only a unique containing root region is order independent.
    for(const auto& section:sections_)if(section->loaded)for(const auto& chunk:section->metadata) {
        const auto id=Word(chunk.bytes.data());
        if(id==0x34151u || id==0x34152u || id==0x34153u)return PruneResult::Fallback;
    }
    const Region* region=nullptr;
    for(const auto& candidate:regions_) {
        const auto boundary=std::find_if(boundaries_.begin(),boundaries_.end(),[&](const auto& value){return value.key==candidate.key;});
        if(boundary==boundaries_.end())continue;
        const auto* p=boundary->bytes.data();
        if(position[0]<Float(p+12) || position[1]<Float(p+16) || position[0]>Float(p+20) || position[1]>Float(p+24))continue;
        if(!math::PointInsideRingOnStack(position,p+36,int(static_cast<signed char>(p[10]))))continue;
        if(region)return PruneResult::Fallback;
        region=&candidate;
    }
    if(!region)return PruneResult::Fallback;
    std::vector<Section*> required;
    const auto append=[&](auto predicate) {
        for(const auto& section:sections_)
            if(predicate(*section) && std::find(required.begin(),required.end(),section.get())==required.end())
                required.push_back(section.get());
    };
    // Preserve all three LoadResources/LoadNear phases, including duplicate
    // texture keys whose last owner changes when a section leaves.
    append([](const Section& s){return s.identifier==2400 || s.identifier==2500 || s.identifier==2600 ||
        (s.identifier>=2200 && s.identifier<2400);});
    append([&](const Section& s){
        if(s.identifier>=2200)return false;
        const float x=position[0]-s.x,y=position[1]-s.y,reach=650.f+s.radius;
        return x*x+y*y<=reach*reach;
    });
    for(const auto* section:required)if(!section->loaded)return PruneResult::Fallback;
    // VisibleSections runs after default and near loading. Reconstruct that
    // phase's panorama from its leaves, never from the previous visible phase.
    std::vector<unsigned> visible;
    for(std::size_t i=0;i<instances_.size();++i) {
        const auto id=instances_[i].section;
        if(id>=2600 && id<2700) {
            if(instanceOwners_[i] && std::find(required.begin(),required.end(),instanceOwners_[i])==required.end())continue;
            const auto at=std::lower_bound(visible.begin(),visible.end(),id);
            if(at==visible.end() || *at!=id)visible.insert(at,id);
        }
    }
    for(auto id:region->identifiers)if(visible.size()<128)visible.push_back(id);
    append([&](const Section& s){
        auto binding=s.identifier;const auto within=binding%100;
        if(within>=sectionBand_ && within<sectionBand_*2)binding-=sectionBand_;
        return std::find(visible.begin(),visible.end(),binding)!=visible.end();
    });
    const auto result=PruneToOrder(std::move(required),error);
    if(result==PruneResult::Ready) {
        // Recreate the post-LoadNear cache for subsequent overlapping queries.
        std::sort(regions_.begin(),regions_.end(),[](const auto& a,const auto& b){return a.ordinal<b.ordinal;});
        RegionAt(position);
    }
    return result;
}

NativeTrackArchive::PruneResult NativeTrackArchive::PruneToOrder(std::vector<Section*> required,std::string& error) {
    for(const auto* section:required)if(!section->loaded)return PruneResult::Fallback;
    // Root-owned records precede the section records in the loader.
    std::unordered_map<const Section*,std::size_t> rank{{nullptr,0}};
    for(std::size_t i=0;i<required.size();++i)rank.emplace(required[i],i+1);
    const auto retained=[&](const Section* owner){return rank.contains(owner);};
    // These vector contributions carry explicit section ownership. Keyed
    // metadata still needs the ordinary precedence rebuild when its owner leaves.
    for(const auto& section:sections_)if(section->loaded && !retained(section.get()))
        for(const auto& chunk:section->metadata) {
            if(chunk.bytes.size()<8)return PruneResult::Fallback;
            const auto id=Word(chunk.bytes.data());
            if(id!=0x80034100u && id!=0x34027u && id!=0x3bc00u)return PruneResult::Fallback;
        }
    const auto keyedMetadata=[](const Section* owner) {
        return std::any_of(owner->metadata.begin(),owner->metadata.end(),[](const auto& chunk){
            const auto id=Word(chunk.bytes.data());return id!=0x80034100u && id!=0x34027u && id!=0x3bc00u;
        });
    };
    std::vector<const Section*> previousMetadata,nextMetadata;
    for(const auto* section:loadOrder_)if(retained(section) && keyedMetadata(section))previousMetadata.push_back(section);
    for(const auto* section:required)if(keyedMetadata(section))nextMetadata.push_back(section);
    if(previousMetadata!=nextMetadata)return PruneResult::Fallback;
    // World-effect records already retain their serialized section owner.
    // Ambiguous identifiers stay on the ordinary loader.
    std::unordered_map<unsigned,unsigned> effectRank{{0u,0u}};
    for(const auto& section:sections_)if(section->loaded) {
        if(!section->identifier)return PruneResult::Fallback;
        if(!effectRank.emplace(section->identifier,~0u).second)return PruneResult::Fallback;
    }
    for(unsigned i=0;i<required.size();++i)effectRank.at(required[i]->identifier)=i+1;
    for(const auto& effect:worldEffects_)if(!effectRank.contains(effect.section))return PruneResult::Fallback;
    std::erase_if(worldEffects_,[&](const auto& effect){return effectRank.at(effect.section)==~0u;});
    // 50CC60 inserts after equal keys: preserve source order within one owner.
    std::stable_sort(worldEffects_.begin(),worldEffects_.end(),[&](const auto& a,const auto& b){
        return a.key!=b.key?a.key<b.key:effectRank.at(a.section)<effectRank.at(b.section);
    });
    // Registration appends runs from one owner. Retain the order of its runs
    // even when an owner contributes several chunks or generated children.
    const auto visitInLoadOrder=[&](const std::vector<Section*>& owners,auto visit) {
        struct Run { std::size_t first,end; };
        std::vector<std::vector<Run>> runs(required.size()+1);
        for(std::size_t first=0;first<owners.size();) {
            std::size_t end=first+1;
            while(end<owners.size() && owners[end]==owners[first])++end;
            const auto found=rank.find(owners[first]);
            if(found!=rank.end())runs[found->second].push_back({first,end});
            first=end;
        }
        for(const auto& sectionRuns:runs)
            for(const auto& run:sectionRuns)
                for(auto index=run.first;index<run.end;++index)visit(index);
    };
    std::vector<NativeTrackInstance> instances;
    std::vector<Section*> owners;
    instances.reserve(instances_.size());owners.reserve(instanceOwners_.size());
    visitInLoadOrder(instanceOwners_,[&](std::size_t i) {
        // BindPhysicsPlacements regenerates the children after all base leaves.
        if(instances_[i].physicsPart!=~0u)return;
        instances.push_back(std::move(instances_[i]));owners.push_back(instanceOwners_[i]);
        instances.back().partsExpanded=false;instances.back().physicsPlacement=~0u;
    });
    instances_=std::move(instances);instanceOwners_=std::move(owners);
    std::vector<NativeTrackPhysicsPlacement> placements;
    owners.clear();
    placements.reserve(physicsPlacements_.size());owners.reserve(physicsPlacementOwners_.size());
    visitInLoadOrder(physicsPlacementOwners_,[&](std::size_t i) {
        placements.push_back(physicsPlacements_[i]);placements.back().partsKey=0;
        owners.push_back(physicsPlacementOwners_[i]);
    });
    physicsPlacements_=std::move(placements);physicsPlacementOwners_=std::move(owners);
    panoramaSections_.clear();fallbackSections_.clear();
    for(const auto& instance:instances_) {
        const auto id=instance.section;
        if(id>=2600 && id<2700) {
            const auto at=std::lower_bound(panoramaSections_.begin(),panoramaSections_.end(),id);
            if(at==panoramaSections_.end() || *at!=id)panoramaSections_.insert(at,id);
        }
        if(id%100<10 && fallbackSections_.size()<128 && std::find(fallbackSections_.begin(),fallbackSections_.end(),id)==fallbackSections_.end())fallbackSections_.push_back(id);
    }
    if(!BindPhysicsPlacements(error))return PruneResult::Failed;
    TextureArchive textures;
    textures.TakeRange(textures_,0,baseTextureCount_);
    for(auto* section:required) {
        const auto first=section->firstTexture;
        section->firstTexture=textures.Textures().size();
        textures.TakeRange(textures_,first,section->textureCount);
    }
    retiredTextures_.emplace_back(std::move(textures_));
    std::destroy_at(&textures_);std::construct_at(&textures_,std::move(textures));
    for(auto& section:sections_)if(section->loaded && !retained(section.get())) {
        retiredSolids_.push_back(std::move(section->solids));
        section->loaded=false;section->firstTexture=section->textureCount=0;
    }
    loadOrder_=std::move(required);
    // Find is last-in-directory order, independently of resource load order.
    models_.clear();
    for(const auto& section:sections_)for(const auto& model:section->solids.Models())models_[model.key]=&model;
    return PruneResult::Ready;
}

bool NativeTrackArchive::ReadSection(const Section& section,std::vector<unsigned char>& bytes,std::string& error) const {
    const auto path=files_.find(section.file);
    if(path==files_.end()) return Fail(error,"track section refers to unknown stream file");
    std::ifstream stream(path->second,std::ios::binary|std::ios::ate);
    const auto size=stream.tellg();
    if(size<0 || section.offset>static_cast<std::uint64_t>(size) || section.stored>static_cast<std::uint64_t>(size)-section.offset)
        return Fail(error,"track section exceeds stream file");
    bytes.resize(section.stored);
    if(!stream.seekg(section.offset) || !stream.read(reinterpret_cast<char*>(bytes.data()),bytes.size()))
        return Fail(error,"cannot read track section");
    if(section.plain!=section.stored) {
        std::vector<unsigned char> decoded;
        if(!file::DecodeResourceBlock(bytes,decoded) || decoded.size()!=section.plain)
            return Fail(error,"cannot decode track section");
        bytes=std::move(decoded);
    }
    return true;
}

bool NativeTrackArchive::Register(Bytes bytes,std::size_t offset,Section* owner,std::string& error,bool cacheMetadata,bool skipRootTextures) {
    return Chunks(bytes,offset,[&](unsigned id,Bytes data,std::size_t at) {
        const Bytes payload=data;
        if(id==0x3bc00u) {
            data=Aligned(data,at);
            if(data.size()<16)return Fail(error,"truncated track world-effect library");
            const auto count=Word(data.data()+8);
            for(std::size_t i=0,pos=16;i<count;++i) {
                if(pos>data.size() || data.size()-pos<0x50)return Fail(error,"truncated track world-effect record");
                const auto* record=data.data()+pos;
                const auto triggers=Short(record+10);
                if(triggers>(data.size()-pos-0x50)/0x30)return Fail(error,"truncated track world-effect triggers");
                NativeWorldEffectPlacement placement;
                placement.section=owner?owner->identifier:0;
                placement.offset=at+(payload.size()-data.size())+pos;
                placement.key=Word(record);
                placement.kind=Short(record+8);
                placement.triggered=triggers!=0;
                std::memcpy(placement.transform.data(),record+0x10,64);
                worldEffects_.push_back(placement);
                pos+=0x50+triggers*0x30;
            }
        } else if(id==0x3414au) {
            // TrackPathManager::AdoptZoneRecords7273C0 retains these packed
            // records; native consumers interpret them without pointer fixups.
            neighbourhoodOffsets_.clear();
            for(std::size_t offset=0;offset<data.size();) {
                const auto* zone=data.data()+offset;
                if(data.size()-offset<0x44)return Fail(error,"truncated track path zone");
                const unsigned stride=Short(zone+0x42),count=Short(zone+0x40);
                if(stride<0x44||stride>data.size()-offset||count>(stride-0x44)/8)
                    return Fail(error,"invalid track path zone extent");
                if(Word(zone)==11&&count>=3)neighbourhoodOffsets_.push_back(offset);
                offset+=stride;
            }
            trackPathZones_.assign(data.begin(),data.end());
        } else if(id==0x34146u) {
            // LinkRecords7270B0: real48-byte streamed records, authored coordinates.
            data=Aligned(data,at);
            for(std::size_t p=0;p+48<=data.size();p+=48) {
                NativeTrackMomentMarker marker;
                marker.hash=Word(data.data()+p+8);
                marker.identifier=Word(data.data()+p+12);
                std::memcpy(marker.position.data(),data.data()+p+16,12);
                marker.heading=Short(data.data()+p+32);
                momentMarkers_.push_back(marker);
            }
        } else if(id==0x8003b900u) {
            // Construct6870E0/66A7D0: align each child payload independently;
            // preserve packed DWORD/short records instead of fixing pointers.
            if(!Chunks(data,at,[&](unsigned,Bytes body,std::size_t bodyAt){
                body=Aligned(body,bodyAt);
                if(body.size()<16)return Fail(error,"truncated track physics bounds header");
                const unsigned key=Word(body.data()),count=Word(body.data()+4);
                if(count>(body.size()-16)/0x30)return Fail(error,"truncated track physics bounds records");
                if(physicsBounds_.contains(key))return true;
                NativeTrackPhysicsBounds bounds;bounds.key=key;bounds.records.resize(count);
                for(unsigned i=0;i<count;++i)std::copy_n(body.data()+16+i*0x30,0x30,bounds.records[i].data());
                physicsBounds_.emplace(key,std::move(bounds));return true;
            },error))return false;
        } else if(id==0x8003410bu) {
            //7311F0 PublishMappedRecords: each child owns a keyed16-byte part table.
            if(!Chunks(data,at,[&](unsigned,Bytes body,std::size_t){
                if(body.size()<8)return Fail(error,"truncated scenery parts header");
                const unsigned count=body[4];
                if(count>(body.size()-8)/16)return Fail(error,"truncated scenery parts table");
                std::vector<NativeTrackSceneryPart> records;
                for(unsigned i=0;i<count;++i){const auto* p=body.data()+8+i*16;
                    records.push_back({Word(p),Word(p+4),static_cast<unsigned short>(Short(p+12)),p[14],p[15]});
                }
                sceneryParts_[Word(body.data())]=std::move(records);return true;
            },error))return false;
        } else if(id==0x34027u) {
            // Handle6829D0/Apply6828D0: the signed short count belongs to
            // the aligned header. Each entry retains its scenery table id.
            data=Aligned(data,at);
            if(data.size()<16)return Fail(error,"truncated track physics placement header");
            const int count=static_cast<short>(Short(data.data()+12));
            if(count<0||std::size_t(count)>(data.size()-16)/0x40)return Fail(error,"truncated track physics placements");
            for(int i=0;i<count;++i){
                const auto* p=data.data()+16+i*0x40;
                NativeTrackPhysicsPlacement placed;
                std::memcpy(placed.orientation.data(),p,16);std::memcpy(placed.position.data(),p+16,16);
                placed.geometryKey=Word(p+0x20);placed.boundsKey=Word(p+0x24);placed.collectionKey=Word(p+0x28);
                placed.sceneryRecord=Word(p+0x2c);placed.flags=Word(p+0x34);
                physicsPlacements_.push_back(placed);physicsPlacementOwners_.push_back(owner);
            }
        } else if(id==0x8003b600u) {
            // LoaderParameterMaps 75E910 consumes these resident layer records.
            weatherParameters_.insert(weatherParameters_.end(),data.begin(),data.end());
        } else if(id==0x34110u) {
            if(data.size()%92) return Fail(error,"invalid track section directory");
            for(std::size_t i=0;i<data.size();i+=92) {
                const auto* p=data.data()+i;
                auto section=std::make_unique<Section>();
                section->identifier=Short(p+8);section->file=Word(p+16);section->offset=Word(p+20);
                section->plain=Word(p+24);section->stored=Word(p+28);
                section->x=Float(p+40);section->y=Float(p+44);section->radius=Float(p+48);
                sections_.push_back(std::move(section));
            }
        } else if(id==0x34108u){
            if(data.size()%6)return Fail(error,"invalid scenery override table");
            sceneryRecords_.clear();sceneryFlags_.clear();sceneryRecordIndices_.clear();
            for(std::size_t i=0;i<data.size();i+=6){
                const auto section=Short(data.data()+i),leaf=Short(data.data()+i+2),flags=Short(data.data()+i+4);
                sceneryRecordIndices_[(section<<16)|leaf]=sceneryRecords_.size();
                sceneryRecords_.push_back({section,leaf,flags});sceneryFlags_.push_back(flags);
            }
        } else if(id==0x34109u){
            // LinkChunk728C00: native pointer links are serialized padding.
            while(!data.empty()){
                if(data.size()<20)return Fail(error,"truncated scenery group");
                const auto number=static_cast<short>(Short(data.data()+12));
                const auto count=static_cast<short>(Short(data.data()+14));
                if(number<0||number>=4096||count<0)return Fail(error,"invalid scenery group record");
                const auto size=(std::size_t(count)*2+23)&~std::size_t(3);
                if(size>data.size())return Fail(error,"truncated scenery group indices");
                SceneryGroup group{unsigned(number),{}};
                for(unsigned i=0;i<unsigned(count);++i)group.records.push_back(Short(data.data()+20+i*2));
                sceneryGroups_[Word(data.data()+8)]=std::move(group);data=data.subspan(size);
            }
        } else if(id==0x34151u){
            if(data.size()<4)return Fail(error,"truncated visible section band");sectionBand_=Word(data.data());
        } else if(id==0x34152u||id==0x34153u){
            const std::size_t prefix=id==0x34152u?0x24:0x14,stride=id==0x34152u?8:2,countOffset=id==0x34152u?0xa:0xf;
            while(!data.empty()){
                if(data.size()<prefix||static_cast<signed char>(data[countOffset])<0)return Fail(error,"invalid visible section record");
                const auto count=std::size_t(data[countOffset]),size=prefix+count*stride;
                if(size>data.size())return Fail(error,"truncated visible section record");
                if(id==0x34152u)boundaries_.push_back({Short(data.data()+8),{data.begin(),data.begin()+size}});
                else{
                    const auto words=Short(data.data()+16);
                    if(18+std::size_t(words)*2>size)return Fail(error,"visible section list exceeds capacity");
                    Region region{Short(data.data()+12),regions_.size(),{}};
                    for(unsigned i=0;i<words;++i){const auto value=static_cast<short>(Short(data.data()+18+i*2));if(value>=0)region.identifiers.push_back(unsigned(value));}
                    regions_.push_back(std::move(region));
                }
                data=data.subspan(size);
            }
        } else if(id==0x80134000u && owner) {
            return owner->solids.RegisterList(data,at,error);
        } else if(id==0xb3300000u) {
            return skipRootTextures || textures_.RegisterPack(data,error,at);
        } else if(id==0x135200u) {
            if(data.size()<0xa0) return Fail(error,"truncated track light material");
            auto& value=materials_[Word(data.data()+12)];std::copy_n(data.data(),value.size(),value.data());
        } else if(id==0x80034100u) {
            Bytes groups,leaves,visibility;unsigned identifier=owner?owner->identifier:0;
            if(!Chunks(data,at,[&](unsigned child,Bytes body,std::size_t childAt) {
                if(child==0x34101){const auto header=Aligned(body,childAt);if(header.size()<16)return Fail(error,"truncated scenery section header");identifier=Word(header.data()+12);}
                else if(child==0x34102) groups=body;
                else if(child==0x34103) leaves=Aligned(body,childAt);
                else if(child==0x34107) visibility=body;
                return true;
            },error)) return false;
            if(groups.size()%72 || leaves.size()%64) return Fail(error,"invalid track scenery tables");
            for(std::size_t i=0;i<leaves.size();i+=64) {
                const auto* p=leaves.data()+i;
                const unsigned index=Short(p+62);
                if(index>=groups.size()/72) return Fail(error,"track scenery group index exceeds table");
                NativeTrackInstance instance;
                instance.section=identifier;instance.leaf=i/64;
                const auto visibilityRow=std::size_t(Short(p+28))*128;
                if(!visibility.empty()){
                    if(visibilityRow>visibility.size()||128>visibility.size()-visibilityRow)return Fail(error,"track scenery visibility row exceeds table");
                    std::copy_n(visibility.data()+visibilityRow,128,instance.hiddenCells.data());
                }
                instance.flags=Word(p+24);
                const auto* group=groups.data()+index*72;
                instance.partsKey=Word(group+0x40);
                std::memcpy(instance.centre.data(),p+32,12);
                std::memcpy(&instance.radius,group+0x38,4);
                for(unsigned j=0;j<4;++j) instance.models[j]=Word(group+24+j*4);
                std::memcpy(instance.minimum.data(),p,12);std::memcpy(instance.maximum.data(),p+12,12);
                instance.transform[15]=1;
                if(instance.flags&0x200) instance.transform[0]=instance.transform[5]=instance.transform[10]=1;
                else {
                    // UnpackShortRowsToMatrix 6BEEB0: nine signed shorts,
                    // scale 2^-13. ReadTripleWithOne 6BEE80 copies XYZ.
                    for(unsigned row=0;row<3;++row) for(unsigned col=0;col<3;++col)
                        instance.transform[row*4+col]=static_cast<short>(Short(p+44+(row*3+col)*2))*0x1p-13f;
                    std::memcpy(instance.transform.data()+12,p+32,12);
                }
                instances_.push_back(instance);instanceOwners_.push_back(owner);
            }
            // WhatSectionsShouldWeDraw731870 consults section owners. Cache
            // membership when their leaves enter the resident working set.
            if(!leaves.empty()) {
                if(identifier>=2600 && identifier<2700) {
                    auto at=std::lower_bound(panoramaSections_.begin(),panoramaSections_.end(),identifier);
                    if(at==panoramaSections_.end() || *at!=identifier)panoramaSections_.insert(at,identifier);
                }
                if(identifier%100<10 && fallbackSections_.size()<128 &&
                   std::find(fallbackSections_.begin(),fallbackSections_.end(),identifier)==fallbackSections_.end())
                    fallbackSections_.push_back(identifier);
            }
        } else if(id==0x80135000u || id==0x80135100u || id==0x80034150u || id==0x80034147u) return Register(data,at,owner,error,cacheMetadata,skipRootTextures);
        else return true;
        if(owner && cacheMetadata) {
            // Keep only the metadata that contributes to the merged resident view.
            // Solids and texture packs own their decoded resources independently.
            const auto* header=payload.data()-8;
            owner->metadata.push_back({at-8,{header,header+8+payload.size()}});
        }
        return true;
    },error);
}
const SolidModel* NativeTrackArchive::Find(unsigned key) const {
    const auto found=models_.find(key);
    return found==models_.end()?nullptr:found->second;
}
const NativeTrackPhysicsBounds* NativeTrackArchive::PhysicsBounds(unsigned key)const {
    const auto found=physicsBounds_.find(key);return found==physicsBounds_.end()?nullptr:&found->second;
}
std::span<const NativeTrackSceneryPart> NativeTrackArchive::SceneryParts(unsigned key)const{
    const auto found=sceneryParts_.find(key);
    return found==sceneryParts_.end()?std::span<const NativeTrackSceneryPart>{}:found->second;
}
bool NativeTrackArchive::BindPhysicsPlacements(std::string& error){

    std::unordered_map<unsigned,unsigned> placements;
    for(unsigned i=0;i<physicsPlacements_.size();++i){
        auto& p=physicsPlacements_[i];
        if(p.sceneryRecord>=sceneryRecords_.size())return Fail(error,"physics placement exceeds scenery record table");
        const auto& record=sceneryRecords_[p.sceneryRecord];p.section=record.section;p.leaf=record.leaf;
        placements.emplace((p.section<<16)|p.leaf,i);
    }
    std::vector<NativeTrackInstance> children;
    std::vector<Section*> childOwners;
    for(std::size_t instanceIndex=0;instanceIndex<instances_.size();++instanceIndex){
        auto& instance=instances_[instanceIndex];
        const auto found=placements.find((instance.section<<16)|instance.leaf);
        instance.physicsPlacement=found==placements.end()?~0u:found->second;
        if(instance.physicsPlacement==~0u||instance.physicsPart!=~0u)continue;
        auto& placement=physicsPlacements_[instance.physicsPlacement];placement.partsKey=instance.partsKey;
        if(instance.partsExpanded)continue;
        const auto parts=SceneryParts(instance.partsKey);
        if(parts.empty())continue;
        const auto& group=parts[0];
        if(group.firstChild>parts.size()||group.childCount>parts.size()-group.firstChild)
            return Fail(error,"scenery child parts exceed authored table");
        instance.partsExpanded=true;
        for(unsigned i=0;i<group.childCount;++i){
            const unsigned index=group.firstChild+i;auto child=instance;
            child.physicsPart=index;child.models.fill(parts[index].modelKey);child.physicsVisible=false;
            children.push_back(std::move(child));childOwners.push_back(instanceOwners_[instanceIndex]);
        }
    }
    instances_.insert(instances_.end(),children.begin(),children.end());
    instanceOwners_.insert(instanceOwners_.end(),childOwners.begin(),childOwners.end());
    return true;
}
unsigned NativeTrackArchive::LoadedSections() const {
    return unsigned(std::count_if(sections_.begin(),sections_.end(),[](const auto& value){return value->loaded;}));
}
std::vector<unsigned> NativeTrackArchive::LoadedSectionIdentifiers() const {
    std::vector<unsigned> identifiers;
    for(const auto& section:sections_) if(section->loaded) identifiers.push_back(section->identifier);
    return identifiers;
}
std::vector<unsigned> NativeTrackArchive::SectionIdentifiersNear(const float position[3],float radius)const{
    std::vector<unsigned> identifiers;
    for(const auto& section:sections_)if(section->identifier<2200){
        const float x=position[0]-section->x,y=position[1]-section->y;
        const float reach=radius+section->radius;
        if(x*x+y*y<=reach*reach)identifiers.push_back(section->identifier);
    }
    return identifiers;
}
std::vector<unsigned> NativeTrackArchive::SceneryGroupNumbers(std::span<const NativeSceneryGroupRequest> requests)const{
    std::vector<unsigned> numbers;
    for(const auto& request:requests){
        if(!request.enabled)continue;
        // str::Hash460BF0 is case sensitive and differs from HashString.
        unsigned key=0xffffffffu;
        for(unsigned char c:request.name)key=key*33u+c;
        if(auto found=sceneryGroups_.find(key);found!=sceneryGroups_.end())numbers.push_back(found->second.number);
    }
    return numbers;
}
bool NativeTrackArchive::SetSceneryGroups(std::span<const NativeSceneryGroupRequest> requests,std::string& error){
    sceneryFlags_.clear();for(const auto& record:sceneryRecords_)sceneryFlags_.push_back(record.flags);
    for(const auto& request:requests){
        unsigned key=0xffffffffu;for(unsigned char c:request.name)key=key*33u+c;
        const auto group=sceneryGroups_.find(key);if(group==sceneryGroups_.end())continue;
        for(auto index:group->second.records){
            if(index>=sceneryFlags_.size())return Fail(error,"scenery group override index exceeds table");
            // Retag72B9C0 clears hidden and toggles only the mirror bit.
            sceneryFlags_[index]=request.enabled?
                (sceneryFlags_[index]&0xfbefu)|(request.hasPrefix?0x400u:0u):sceneryFlags_[index]|0x10u;
        }
    }
    return true;
}
void NativeTrackArchive::ApplySceneryGroups(NativeTrackInstance& instance)const{
    const auto record=sceneryRecordIndices_.find((instance.section<<16)|instance.leaf);
    if(record==sceneryRecordIndices_.end())return;
    const unsigned flags=sceneryFlags_[record->second];
    // AssignOverrides728850 mirrors X before replacing the whole low half.
    if((instance.flags&0x800000u)&&((instance.flags^flags)&0x400u)){
        // Shuffle45ECF0 swaps its operands: the original product is flipX*M.
        for(unsigned col=0;col<3;++col)instance.transform[col]=-instance.transform[col];
        const SolidModel* model=nullptr;for(auto key:instance.models)if((model=Find(key)))break;
        if(model){
            instance.minimum.fill(std::numeric_limits<float>::infinity());instance.maximum.fill(-std::numeric_limits<float>::infinity());
            for(unsigned corner=0;corner<8;++corner)for(unsigned axis=0;axis<3;++axis){
                float value=instance.transform[12+axis];
                for(unsigned row=0;row<3;++row)value+=((corner&(1u<<row))?model->maximum[row]:model->minimum[row])*instance.transform[row*4+axis];
                instance.minimum[axis]=std::min(instance.minimum[axis],value);instance.maximum[axis]=std::max(instance.maximum[axis],value);
            }
        }
    }
    instance.flags=(instance.flags&0xffff0000u)|flags;
}
const NativeTrackArchive::Region* NativeTrackArchive::RegionAt(const float position[3])const{
    // FindRegion72CA00/WhatSectionsShouldWeDraw731870. Serialized ring links
    // remain opaque; matching uses their original boundary/region keys.
    const Region* chosen=nullptr;
    for(auto region=regions_.begin();region!=regions_.end();++region){
        const auto boundary=std::find_if(boundaries_.begin(),boundaries_.end(),[&](const auto& b){return b.key==region->key;});
        if(boundary==boundaries_.end())continue;
        const auto* p=boundary->bytes.data();
        if(position[0]<Float(p+12)||position[1]<Float(p+16)||position[0]>Float(p+20)||position[1]>Float(p+24))continue;
        if(!math::PointInsideRingOnStack(position,p+36,int(static_cast<signed char>(p[10]))))continue;
        std::rotate(regions_.begin(),region,region+1);chosen=&regions_.front();break;
    }
    const Boundary* nearest=nullptr;float distance=.1f;
    if(!chosen)
    for(const auto& boundary:boundaries_){const auto* p=boundary.bytes.data();
        const auto quotient=boundary.key/100,remainder=boundary.key%100;
        if(quotient<1||quotient>20||remainder<1||remainder>=sectionBand_)continue;
        const float value=math::geometry::OutlineDistance(reinterpret_cast<const float*>(p+12),reinterpret_cast<const float*>(p+20),reinterpret_cast<const signed char*>(p+10),p+36,position,true,distance);
        if(value<distance||(nearest&&value==distance&&boundary.key<nearest->key)){nearest=&boundary;distance=value;if(value==0)break;}
    }
    if(nearest)for(const auto& region:regions_)if(region.key==nearest->key){chosen=&region;break;}
    return chosen;
}
unsigned NativeTrackArchive::SectionAt(const float position[3])const {
    const auto* region=RegionAt(position);
    return region?region->key:0;
}
bool NativeTrackArchive::IconSectionResident(unsigned key)const {
    if(!key)return false;
    const auto findSection=[&](unsigned id){
        return std::find_if(sections_.begin(),sections_.end(),[&](const auto& owner){return owner->identifier==id;});
    };
    auto section=findSection(key);
    if(section==sections_.end() && key/100>=1 && key/100<=20 && key%100>=1 && key%100<sectionBand_)
        section=findSection(key+sectionBand_);
    return section!=sections_.end()&&(*section)->loaded;
}
std::vector<unsigned> NativeTrackArchive::VisibleSections(const float position[3])const{
    if(const auto* chosen=RegionAt(position)){
        auto result=panoramaSections_;
        for(auto id:chosen->identifiers)if(result.size()<128)result.push_back(id);
        return result;
    }
    return fallbackSections_;
}
bool NativeTrackArchive::UseFineVisibility(const float position[3])const{
    // LoadPrecullerBooBooScript728A30: SET disables the fine PVS lookup.
    const auto index=((unsigned(int(position[1])>>5)&127)<<7)+(unsigned(int(position[0])>>5)&127);
    return (coarseVisibility_[index>>3]&(1u<<(index&7)))==0;
}
bool NativeTrackArchive::ReadSection(unsigned identifier,std::vector<unsigned char>& bytes,
                                    std::size_t& fileOffset,std::string& error) const {
    for(const auto& section:sections_) if(section->identifier==identifier) {
        fileOffset=section->offset;
        return ReadSection(*section,bytes,error);
    }
    return Fail(error,"unknown track section identifier");
}
}
