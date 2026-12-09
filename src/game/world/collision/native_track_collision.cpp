#include "game/world/collision/native_track_collision.h"
#include "game/render/resources/native_track_archive.h"
#include "game/attrib/images/native_attribute_image.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/transforms/transform.h"
#include "core/hash.h"
#include "game/world/collision/collision_computations.h"
#include "game/math/precision_arithmetic.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <functional>
#include <limits>
#include <unordered_map>
#include <unordered_set>

namespace nfs::world {
namespace {
using Bytes=std::span<const unsigned char>;
template<class T> T Read(Bytes bytes,std::size_t at){T value;std::memcpy(&value,bytes.data()+at,sizeof(value));return value;}
unsigned Word(Bytes b,std::size_t p){return Read<unsigned>(b,p);}
unsigned Half(Bytes b,std::size_t p){return Read<unsigned short>(b,p);}
bool Range(Bytes b,std::size_t p,std::size_t n){return p<=b.size()&&n<=b.size()-p;}
bool Fail(std::string& error,const char* text){error=text;return false;}
std::size_t Group(Bytes b,std::size_t at,unsigned tag){
    if(!Range(b,at,16)||(Word(b,at+4)&2)==0)return 0;
    const auto offset=std::size_t(Word(b,at+12))*16;
    const auto count=std::size_t(Word(b,at+4)>>5)+Word(b,at+8);
    if(offset>b.size()-at||count>(b.size()-at-offset)/16)return 0;
    for(std::size_t i=0;i<count;++i){const auto row=at+offset+i*16;if(Word(b,row)==tag)return row;}
    return 0;
}
Bytes Payload(Bytes b,std::size_t row){
    if(!row||!Range(b,row,16)||(Word(b,row+4)&2)==0)return {};
    const auto offset=Word(b,row+12),size=Word(b,row+4)>>8;
    return offset<=b.size()-row&&Range(b,row+offset,size)?b.subspan(row+offset,size):Bytes{};
}
}
struct NativeTrackCollision::Query::State final:ColliderRefreshServices {
    std::shared_ptr<NativeTrackCollision::State> source;
    std::vector<const CollisionQueryInstance*> instances;
    std::vector<CollisionBarrier> barriers;
    std::vector<CollisionTriangle> triangles;
    std::vector<CollisionTriangleGroup> triangleGroups;
    ColliderBounds bounds{};
    unsigned char armed=0;
    unsigned wanted=0x1c,filter=0;
    WCollider collider{instances,barriers,&triangleGroups};
    ColliderRefreshContext refresh{bounds,armed,wanted,*this};
    void Invalidate(){instances.clear();barriers.clear();triangles.clear();triangleGroups.clear();bounds={};armed=0;}
    bool WorldHasCollision() const override;
    void ClearDormantLists() override{Invalidate();}
    void ClearSelectedLists(unsigned char mask) override{
        if(mask&0xc)instances.clear();
        if(mask&4)barriers.clear();
        if(mask&8){triangles.clear();triangleGroups.clear();}
    }
    void RefreshPrimaryLists(unsigned) override{}
    void RefreshSecondaryLists(unsigned mask) override;
    void GatherTriangles(const CollisionQueryInstance&);
};
struct NativeTrackCollision::State {
    struct Article{unsigned section=0;std::vector<unsigned char> bytes;std::vector<const void*> surfaces;};
    struct Instance{
        unsigned section=0;
        alignas(4) std::array<unsigned char,64> bytes;
        Article* article=nullptr;
        CollisionQueryInstance query{};
        std::array<float,16> world{};
        std::array<float,3> centre{};
        float radius=0;
        unsigned ordinal=0;
        std::vector<CollisionTriangle> triangles;
        std::vector<CollisionBarrier> barriers;
    };
    attrib::NativeAttributeImage attributes;
    unsigned surfaceSize=0;
    const void* fallback=nullptr;
    std::unordered_map<unsigned,const void*> surfaces;
    std::vector<std::unique_ptr<Article>> articles;
    std::vector<std::unique_ptr<Instance>> owners;
    std::vector<const CollisionQueryInstance*> instances;
    std::vector<Instance*> spatial;
    float largestRadius=0;
    std::vector<std::weak_ptr<Query::State>> queries;
    void InvalidateQueries(){
        std::erase_if(queries,[](const auto& query){
            if(auto live=query.lock()){live->Invalidate();return false;}
            return true;
        });
    }
    std::vector<CollisionTriangleGroup> groups;
    std::vector<CollisionBarrier> barriers;
    struct Object{unsigned section=0;std::array<unsigned char,0x70> bytes;};
    std::vector<std::unique_ptr<Object>> objects;
    std::vector<const void*> boxes;
    std::unordered_set<unsigned> loaded;
    std::unordered_set<unsigned> detailedSections;
    std::vector<const CollisionQueryInstance*> detailedInstances;
    std::vector<CollisionTriangleGroup> detailedGroups;
    WorldQueryScene detailedScene{};
    std::unordered_map<unsigned,unsigned> sectionPacks;
    unsigned parsingSection=0;
    std::array<unsigned char,4096> activeGroups{1};
    unsigned packs=0,triangles=0;
    WorldQueryScene scene{};
    const void* Surface(unsigned key)const{auto it=surfaces.find(key);return it==surfaces.end()?fallback:it->second;}
    bool LoadAttributes(const std::filesystem::path& root,std::string& error){
        if(!attributes.Load(root/"GLOBAL/attributes.bin","db",error))return false;
        // SimSurface_InitSystem 6E9790 and lookup 6E95E0.
        constexpr unsigned owner=0xfb111fef;
        for(const auto& type:attributes.classes)if(type.key==owner)surfaceSize=attributes.Word(type.header+16)&65535;
        if(surfaceSize<0xf8)return Fail(error,"invalid simsurface numeric layout");
        for(const auto& collection:attributes.collections)if(collection.owner==owner){
            if(!attributes.Range(collection.base,surfaceSize))return Fail(error,"truncated simsurface numeric base");
            surfaces.emplace(collection.key,attributes.bytes.data()+collection.base);
        }
        auto unknown=surfaces.find(nfs::HashString("unknown"));
        if(unknown==surfaces.end())return Fail(error,"missing simsurface unknown collection");
        fallback=unknown->second;return true;
    }
    bool MakeInstance(Bytes source,Article& article,std::string& error){
        auto instance=std::make_unique<Instance>();
        instance->section=parsingSection;
        std::copy_n(source.data(),64,instance->bytes.data());instance->article=&article;
        auto& data=instance->bytes;
        // FlagInstanceSurfaces 76C6A0: dynamic owners carry C0 in edge flags.
        const unsigned mask=Half(source,0x18)?0xc0:0;
        if(!Half(article.bytes,0))data[0x12]|=mask;
        instance->query={data.data(),reinterpret_cast<const std::byte*>(article.bytes.data()),article.surfaces,data[0x12]};
        CalculateCollisionInstancePosition(data.data(),instance->centre.data());
        instance->radius=Read<float>(data,0x3c);
        if(data[0x12]&3)for(unsigned at:{0x2cu,0x14u,0xcu}){
            const float next=Read<float>(data,at);
            if(!(instance->radius>next))instance->radius=next;
        }
        if(!std::isfinite(instance->radius)||instance->radius<0||
           !std::isfinite(instance->centre[0])||!std::isfinite(instance->centre[2]))
            return Fail(error,"invalid collision instance bounds");
        float frame[16];BuildCollisionInstanceFrame(instance->query,frame,true);
        for(unsigned i=0;i<16;++i)if(!std::isfinite(frame[i]))return Fail(error,"non-finite collision instance frame");
        math::InvertRigidTransform(frame,instance->world.data());
        const Bytes a=article.bytes;
        const auto strips=Half(a,0),edges=Half(a,4),edgeOffset=16+Half(a,2);
        if(!Range(a,16,std::size_t(strips)*16)||!Range(a,edgeOffset,std::size_t(edges)*32))return Fail(error,"collision article tables exceed payload");
        if(mask)for(unsigned i=0;i<edges;++i)article.bytes[edgeOffset+i*32+13]|=mask;
        for(unsigned i=0;i<strips;++i){
            const auto row=16+i*16,strip=16+Half(a,row+14);
            if(!Range(a,strip,24))return Fail(error,"truncated collision strip");
            const auto count=Half(a,strip+6);
            if(count<3||!Range(a,strip,std::size_t(count)*8))return Fail(error,"invalid collision strip length");
            float base[3];std::memcpy(base,a.data()+row,12);
            for(unsigned n=0;n<count-2;++n){
                const auto surface=a[strip+(n+2)*8+6];
                if(surface>=article.surfaces.size())return Fail(error,"collision triangle surface index exceeds table");
                if(a[strip+(n+2)*8+7]&8)continue;
                CollisionTriangle triangle{};float local[12];
                math::ExpandShortTriplesFromBaseBody(a.data()+strip,n,base,local);
                for(unsigned vertex=0;vertex<3;++vertex)math::TransformPoint(local+vertex*4,instance->world.data(),reinterpret_cast<float*>(triangle.words.data())+vertex*4);
                triangle.words[11]=std::bit_cast<unsigned>(local[11]);
                triangle.surface=article.surfaces[surface];instance->triangles.push_back(triangle);
            }
        }
        for(unsigned i=0;i<edges;++i){
            const auto offset=edgeOffset+i*32;const auto surface=a[offset+12];
            if(surface>=article.surfaces.size())return Fail(error,"collision barrier surface index exceeds table");
            CollisionBarrier edge{};
            for(unsigned vertex=0;vertex<2;++vertex)math::TransformPoint(reinterpret_cast<const float*>(a.data()+offset+vertex*16),instance->world.data(),reinterpret_cast<float*>(edge.points.data())+vertex*4);
            edge.points[3]=Word(a,offset+12)|(mask<<8);edge.points[7]=Word(a,offset+28);edge.surface=article.surfaces[surface];
            instance->barriers.push_back(edge);
        }
        owners.push_back(std::move(instance));return true;
    }
    bool Pack(Bytes bytes,std::size_t offset,std::string& error){
        const auto h=(0-offset)&15;
        if(!Range(bytes,h,32)||Word(bytes,h+16)!=0x43415250)return Fail(error,"invalid collision CARP group");
        const auto root=Group(bytes,h+16,0x41727469);
        const auto instancesRow=Group(bytes,root,0x63690000),objectsRow=Group(bytes,root,0x636f0000);
        if(!root)return Fail(error,"collision pack has no Arti group");
        const auto source=Payload(bytes,instancesRow);
        const unsigned count=instancesRow?Word(bytes,instancesRow+8):0;
        if(count>source.size()/64)return Fail(error,"truncated collision instance table");
        // ResolvePackedRecord 783930 uses 0x70-byte co rows. ConfigureLiftedShape
        // 7640A0 consumes their numeric origin/extents/basis directly.
        if(objectsRow){
            const auto data=Payload(bytes,objectsRow);const auto count=Word(bytes,objectsRow+8);
            if(count>data.size()/0x70)return Fail(error,"truncated collision object table");
            for(unsigned i=0;i<count;++i){
                auto object=std::make_unique<Object>();object->section=parsingSection;
                std::copy_n(data.data()+i*0x70,0x70,object->bytes.data());
                objects.push_back(std::move(object));
            }
        }
        std::unordered_map<unsigned,Article*> articleMap;
        for(unsigned i=0;i<count;++i){
            const auto instance=source.subspan(i*64,64);
            const auto tag=0x63610000u|Half(instance,0x1a);
            Article* article=nullptr;
            if(auto it=articleMap.find(tag);it!=articleMap.end())article=it->second;
            else{
                const auto payload=Payload(bytes,Group(bytes,root,tag));
                if(payload.size()<16)return Fail(error,"missing collision article");
                const auto start=16+Half(payload,2)+Half(payload,6);
                const unsigned count=payload[9];
                if(!count||!Range(payload,start,std::size_t(count)*4))return Fail(error,"invalid collision surface table");
                auto next=std::make_unique<Article>();next->section=parsingSection;next->bytes.assign(payload.begin(),payload.end());
                for(unsigned n=0;n<count;++n)next->surfaces.push_back(Surface(Word(payload,start+n*4)));
                article=next.get();articleMap.emplace(tag,article);articles.push_back(std::move(next));
            }
            if(!MakeInstance(instance,*article,error))return false;
        }
        ++sectionPacks[parsingSection];return true;
    }
    bool Chunks(Bytes bytes,std::size_t offset,unsigned depth,std::string& error){
        if(depth>12)return Fail(error,"collision resource nesting exceeds limit");
        while(!bytes.empty()){
            if(bytes.size()<8||Word(bytes,4)>bytes.size()-8)return Fail(error,"truncated collision resource chunk");
            const auto id=Word(bytes,0),size=Word(bytes,4);const auto data=bytes.subspan(8,size);
            if(id==0x3b801){if(!Pack(data,offset+8,error))return false;}
            else if(id&0x80000000u)if(!Chunks(data,offset+8,depth+1,error))return false;
            bytes=bytes.subspan(8+size);offset+=8+size;
        }
        return true;
    }
    void PublishDetailed(){
        detailedInstances.clear();detailedGroups.clear();
        for(const auto& owner:owners){
            if(!detailedSections.contains(owner->section))continue;
            const auto group=Half(owner->bytes,0x18);
            if(group&&(group>=activeGroups.size()||!activeGroups[group]))continue;
            detailedInstances.push_back(&owner->query);detailedGroups.push_back({owner->triangles});
        }
        detailedScene={detailedInstances,detailedGroups,fallback};
    }
    void Publish(){
        InvalidateQueries();
        instances.clear();spatial.clear();largestRadius=0;groups.clear();barriers.clear();boxes.clear();triangles=packs=0;
        for(const auto& [section,count]:sectionPacks)packs+=count;
        for(const auto& object:objects)boxes.push_back(object->bytes.data());
        for(const auto& owner:owners){
            const auto group=Half(owner->bytes,0x18);
            // VisitCellPieces783C77..783C89 gates the instance before any
            // filter or radius test. Loading a pack never activates its group.
            if(group&&(group>=activeGroups.size()||!activeGroups[group]))continue;
            owner->ordinal=static_cast<unsigned>(instances.size());
            spatial.push_back(owner.get());largestRadius=std::max(largestRadius,owner->radius);
            instances.push_back(&owner->query);groups.push_back({owner->triangles});triangles+=owner->triangles.size();barriers.insert(barriers.end(),owner->barriers.begin(),owner->barriers.end());
        }
        std::stable_sort(spatial.begin(),spatial.end(),[](const auto* a,const auto* b){return a->centre[0]<b->centre[0];});
        scene={instances,groups,fallback};PublishDetailed();
    }
};
void NativeTrackCollision::Query::State::GatherTriangles(const CollisionQueryInstance& instance){
    // GetTriList787710, called only for bit8 after instance selection783D70.
    // Retain its own coordinates: record centre minus ci translation, NOT
    // the separately transformed world triangles used by global queries.
    const Bytes ci{static_cast<const unsigned char*>(instance.transform),64};
    const auto* block=reinterpret_cast<const unsigned char*>(instance.geometry);
    const auto half=[&](unsigned at){unsigned short v;std::memcpy(&v,block+at,2);return unsigned(v);};
    const auto number=[&](unsigned at){float v;std::memcpy(&v,block+at,4);return v;};
    math::WithPrecision([&]<class Real>(){
        const auto narrow=[](Real value){volatile float stored=value;return stored;};
        const float reach=bounds.probeRadius;
        const float reachSquared=narrow(Real(reach)*reach);
        float frame[16],local[3];BuildCollisionInstanceFrame(instance,frame,true);
        math::TransformPoint(bounds.probe,frame,local);
        const float lowX=narrow(Real(bounds.probe[0])-reach),lowZ=narrow(Real(bounds.probe[2])-reach);
        const float highX=narrow(Real(reach)+bounds.probe[0]),highZ=narrow(Real(reach)+bounds.probe[2]);
        for(unsigned which=0;which<half(0);++which){
            const unsigned record=16+which*16;
            const float dx=narrow(Real(number(record))-local[0]);
            const float dz=narrow(Real(number(record+8))-local[2]);
            const Real radius=Real(half(record+12))*.0625f+reach;
            if(!(radius*radius>Real(dz)*dz+Real(dx)*dx))continue;
            float base[3];
            for(unsigned axis=0;axis<3;++axis)base[axis]=narrow(Real(number(record+axis*4))-Read<float>(ci,0x30+axis*4));
            const auto* strip=block+16+half(record+14);
            unsigned short count;std::memcpy(&count,strip+6,2);
            for(unsigned index=0;index+2<count;++index){
                CollisionTriangle triangle{};
                math::ExpandShortTriplesFromBaseBody(strip,index,base,triangle.words.data());
                const auto* first=reinterpret_cast<const float*>(triangle.words.data());
                const auto* second=first+4;const auto* third=first+8;
                float rectangle[4];math::BoundThreePointsXZ(rectangle,first,second,third);
                if(lowX>rectangle[2]||lowZ>rectangle[3]||highX<rectangle[0]||highZ<rectangle[1])continue;
                const Real alongZ=Real(second[2])-first[2];
                const float alongX=narrow(Real(second[0])-first[0]);
                const float winding=narrow((Real(third[0])-first[0])*alongZ-(Real(third[2])-first[2])*alongX);
                const Real side=((Real(first[0])-second[0])*(Real(bounds.probe[2])-second[2])-
                    (Real(first[2])-second[2])*(Real(bounds.probe[0])-second[0]))*winding;
                if(side<=0){
                    // 787A6B inline nearest-line differs from767640: X is
                    // rounded, Z and fraction remain wide, no segment clamp.
                    const Real lengthSquared=alongZ*alongZ+Real(alongX)*alongX;
                    Real fraction=0;
                    if(lengthSquared>.000001f)fraction=((Real(bounds.probe[2])-first[2])*alongZ+
                        (Real(bounds.probe[0])-first[0])*alongX)/lengthSquared;
                    const float x=narrow(Real(alongX)*fraction+first[0]),z=narrow(alongZ*fraction+first[2]);
                    const Real across=Real(bounds.probe[2])-z,towards=Real(bounds.probe[0])-x;
                    if(!(towards*towards+across*across<reachSquared))continue;
                }
                const auto edgeAccepted=[&](const float* a,const float* b){
                    const Real side=((Real(a[0])-b[0])*(Real(bounds.probe[2])-b[2])-
                        (Real(a[2])-b[2])*(Real(bounds.probe[0])-b[0]))*winding;
                    if(side<=0){
                        float nearest[3];math::ClosestPointOnLineXZ(bounds.probe,a,b,nearest);
                        const Real across=Real(bounds.probe[2])-nearest[2],towards=Real(bounds.probe[0])-nearest[0];
                        if(!(across*across+towards*towards<reachSquared))return false;
                    }
                    return true;
                };
                if(!edgeAccepted(second,third)||!edgeAccepted(third,first))continue;
                const unsigned surface=triangle.words[11]&255u;
                // 787BDF resolves table[span.byte2C] and places the pointer
                // at+0C. Native spans retain that full pointer separately.
                triangle.surface=instance.surfaces[surface];
                triangles.push_back(triangle);
            }
        }
    });
}

bool NativeTrackCollision::Query::State::WorldHasCollision()const{return source&&!source->instances.empty();}
void NativeTrackCollision::Query::State::RefreshSecondaryLists(unsigned mask){
    // Refresh789320 gathers after RefreshColliderQuery publishes the swept
    // probe. A 0x10-only refresh leaves the existing static lists untouched.
    if(mask&0xc){
        std::vector<NativeTrackCollision::State::Instance*> nearby;
        const double extent=std::nextafter(static_cast<float>(double(bounds.probeRadius)+source->largestRadius),std::numeric_limits<float>::infinity());
        const float low=std::nextafter(static_cast<float>(double(bounds.probe[0])-extent),-std::numeric_limits<float>::infinity());
        const float high=std::nextafter(static_cast<float>(double(bounds.probe[0])+extent),std::numeric_limits<float>::infinity());
        auto first=std::lower_bound(source->spatial.begin(),source->spatial.end(),low,
            [](const auto* instance,double low){return instance->centre[0]<low;});
        for(auto it=first;it!=source->spatial.end()&&(*it)->centre[0]<=high;++it){
            auto* instance=*it;
            if(Half(instance->bytes,0x12)&filter)continue;
            // VisitCellPieces783CC3: XZ only, strict sphere intersection;
            // no narrowing of (ci radius + probe radius) before squaring.
            const bool hit=math::WithPrecision([&]<class Real>(){
                const Real reach=Real(instance->radius)+bounds.probeRadius;
                const Real z=Real(instance->centre[2])-bounds.probe[2];
                const Real x=Real(instance->centre[0])-bounds.probe[0];
                return reach*reach>z*z+x*x;
            });
            if(hit)nearby.push_back(instance);
        }
        // The index is shared and immutable; lists retain publication order.
        std::sort(nearby.begin(),nearby.end(),[](const auto* a,const auto* b){return a->ordinal<b->ordinal;});
        for(const auto* instance:nearby)instances.push_back(&instance->query);
        if(mask&8){
            for(const auto* instance:nearby)GatherTriangles(instance->query);
            // AddTriangle787350 opens a new list after21 0x30-byte spans.
            for(std::size_t first=0;first<triangles.size();first+=21)
                triangleGroups.push_back({std::span<const CollisionTriangle>(triangles).subspan(first,
                    std::min<std::size_t>(21,triangles.size()-first))});
        }
        if(mask&4){
            barriers.reserve(0x15);
            const float reachSquared=math::WithPrecision([&]<class Real>(){
                volatile float stored=Real(bounds.probeRadius)*bounds.probeRadius;return stored;
            });
            for(const auto* instance:nearby){
                float frame[16],local[3];
                BuildCollisionInstanceFrame(instance->query,frame,true);
                math::TransformPoint(bounds.probe,frame,local);
                const Bytes article=instance->article->bytes;
                const auto edgeOffset=16+Half(article,2);
                for(unsigned i=0;i<instance->barriers.size();++i){
                    const auto item=article.subspan(edgeOffset+i*32,32);
                    if(item[13]&filter)continue;
                    // 7844F0 compares against the authored LOCAL edge. In
                    // particular, points[7] is its reciprocal length, not a
                    // world-space squared distance or a spare vertex word.
                    const auto measured=math::SquaredDistanceToSpanXZ(item.data(),local);
                    if(!(measured<reachSquared))continue;
                    const float first=Read<float>(item,4),second=Read<float>(item,20);
                    const float low=first<second?first:second,high=first>second?first:second;
                    const bool height=math::WithPrecision([&]<class Real>(){
                        return Real(local[1])+bounds.probeRadius>low&&
                               !(Real(local[1])-bounds.probeRadius>high);
                    });
                    if(!height)continue;
                    auto edge=instance->barriers[i];
                    edge.distanceBits=std::bit_cast<unsigned>(static_cast<float>(measured));
                    barriers.push_back(edge);
                }
            }
            // UpperBoundByWeight77CB70 inserts after equal distances.
            std::stable_sort(barriers.begin(),barriers.end(),[](const auto& a,const auto& b){
                return std::bit_cast<float>(a.distanceBits)<std::bit_cast<float>(b.distanceBits);
            });
        }
    }
    armed=1;
}

NativeTrackCollision::NativeTrackCollision()=default;
NativeTrackCollision::~NativeTrackCollision()=default;
bool NativeTrackCollision::Load(const std::filesystem::path& root,const render::NativeTrackArchive& archive,std::string& error){
    auto state=std::make_shared<State>();if(!state->LoadAttributes(root,error))return false;
    state_=std::move(state);SetDetailedSections(archive.LoadedSectionIdentifiers());return Sync(archive,error);
}
void NativeTrackCollision::SetDetailedSections(std::span<const unsigned> identifiers){
    if(!state_)return;
    std::unordered_set<unsigned> selected;
    for(unsigned id:identifiers)if(id<2200)selected.insert(id);
    if(selected==state_->detailedSections)return;
    state_->detailedSections=std::move(selected);state_->PublishDetailed();
}
const WorldQueryScene& NativeTrackCollision::DetailedScene()const{return state_->detailedScene;}
bool NativeTrackCollision::Sync(const render::NativeTrackArchive& archive,std::string& error){
    if(!state_)return Fail(error,"native collision owner is not loaded");
    auto identifiers=archive.LoadedSectionIdentifiers();
    identifiers.insert(identifiers.end(),state_->loaded.begin(),state_->loaded.end());
    return SetResidentSections(archive,identifiers,error);
}
bool NativeTrackCollision::ReloadResident(const render::NativeTrackArchive& archive,std::string& error){
    return SetResidentSections(archive,archive.LoadedSectionIdentifiers(),error);
}
bool NativeTrackCollision::SetActiveSceneryGroups(std::span<const unsigned> numbers,std::string& error){
    if(!state_)return Fail(error,"native collision owner is not loaded");
    std::array<unsigned char,4096> next{1};
    for(auto number:numbers){
        if(number>=next.size())return Fail(error,"scenery group number exceeds activation table");
        next[number]=1;
    }
    if(next!=state_->activeGroups){state_->activeGroups=next;state_->Publish();}
    return true;
}
bool NativeTrackCollision::SetResidentSections(const render::NativeTrackArchive& archive,std::span<const unsigned> identifiers,std::string& error){
    if(!state_)return Fail(error,"native collision owner is not loaded");
    auto& s=*state_;
    std::unordered_set<unsigned> wanted;
    for(auto id:identifiers)if(id<2200)wanted.insert(id);
    if(wanted==s.loaded)return true;
    // Invalidate borrowed spans before freeing distant section owners. The
    // collider retains the container objects, never their previous storage.
    s.InvalidateQueries();s.spatial.clear();s.instances.clear();s.groups.clear();s.barriers.clear();s.boxes.clear();
    std::erase_if(s.owners,[&](const auto& p){return !wanted.contains(p->section);});
    std::erase_if(s.articles,[&](const auto& p){return !wanted.contains(p->section);});
    std::erase_if(s.objects,[&](const auto& p){return !wanted.contains(p->section);});
    std::erase_if(s.sectionPacks,[&](const auto& p){return !wanted.contains(p.first);});
    std::erase_if(s.loaded,[&](unsigned id){return !wanted.contains(id);});
    s.scene={s.instances,s.groups,s.fallback};
    for(auto id:identifiers)if(id<2200&&!s.loaded.contains(id)){
        std::vector<unsigned char> bytes;std::size_t offset;s.parsingSection=id;
        if(!archive.ReadSection(id,bytes,offset,error)||!s.Chunks(bytes,offset,0,error)){
            // A malformed later chunk must not leave half a section behind
            // for a subsequent retry to append a second time.
            std::erase_if(s.owners,[&](const auto& p){return p->section==id;});
            std::erase_if(s.articles,[&](const auto& p){return p->section==id;});
            std::erase_if(s.objects,[&](const auto& p){return p->section==id;});
            s.sectionPacks.erase(id);s.Publish();return false;
        }
        s.loaded.insert(id);
    }
    s.Publish();return true;
}
const WorldQueryScene& NativeTrackCollision::Scene()const{return state_->scene;}
NativeTrackCollision::Query::Query()=default;
NativeTrackCollision::Query::~Query()=default;
void NativeTrackCollision::Bind(Query& query){
    if(query.state_&&query.state_->source==state_)return;
    auto next=std::make_shared<Query::State>();next->source=state_;
    state_->queries.push_back(next);query.state_=std::move(next);
}
WCollider& NativeTrackCollision::Collider(Query& query,unsigned filter){
    Bind(query);
    // RigidBody6B59F0 -> Create787580 -> Construct787420 stores this same
    // body+104 word in WCollider+94, before both broadphase gate tests.
    if(query.state_->filter!=filter){query.state_->Invalidate();query.state_->filter=filter;}
    return query.state_->collider;
}
ColliderRefreshContext& NativeTrackCollision::Refresh(Query& query){Bind(query);return query.state_->refresh;}
const std::vector<const void*>& NativeTrackCollision::WorldBoxes()const{return state_->boxes;}
const void* NativeTrackCollision::SurfaceCollection(unsigned key) const {return state_->Surface(key);}
unsigned NativeTrackCollision::SurfaceCollectionKey(const void* base)const{
    for(const auto& [key,pointer]:state_->surfaces)if(pointer==base)return key;
    return 0;
}
std::span<const unsigned char> NativeTrackCollision::SurfaceBase(const void* base)const{
    for(const auto& [key,pointer]:state_->surfaces)if(pointer==base)return {static_cast<const unsigned char*>(base),state_->surfaceSize};
    return {};
}
unsigned NativeTrackCollision::PackCount()const{return state_?state_->packs:0;}
unsigned NativeTrackCollision::TriangleCount()const{return state_?state_->triangles:0;}
unsigned NativeTrackCollision::BarrierCount()const{return state_?state_->barriers.size():0;}
}
