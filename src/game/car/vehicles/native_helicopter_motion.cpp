#include "game/car/vehicles/native_helicopter_motion.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/native_collision_body.h"
#include "game/car/physics/rigidbody_primitives.h"
#include "game/world/collision/native_track_collision.h"
#include "game/car/physics/rigidbody_frame.h"
#include "game/car/physics/collision_frame.h"
#include "game/car/physics/inertia_tensor.h"
#include "game/car/physics/drag_force.h"
#include "game/math/transforms/transform.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/file/archives/resource_bundle.h"
#include "game/file/archives/shared_immutable_resource.h"
#include "game/file/archives/resource_block.h"
#include "platform/game_directory.h"
#include "core/hash.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>
#include <unordered_map>
namespace nfs::car {
namespace {
using Bytes=std::span<const unsigned char>;
unsigned Word(const void* p){unsigned v;std::memcpy(&v,p,4);return v;}
short Short(const void* p){short v;std::memcpy(&v,p,2);return v;}
float Float(const void* p){return std::bit_cast<float>(Word(p));}
float Length(const float* v){return math::WithPrecision([&]<class Real>{volatile float sum=Real(v[2])*v[2]+Real(v[0])*v[0]+Real(v[1])*v[1];return float(nfs::SquareRoot(sum));});}
float Dot(const float* a,const float* b){return math::WithPrecision([&]<class Real>{return float(Real(a[2])*b[2]+Real(a[0])*b[0]+Real(a[1])*b[1]);});}
template<class F>bool Chunks(Bytes b,std::size_t offset,F&& visit,std::string& error){
    for(std::size_t p=0;p<b.size();){if(b.size()-p<8||Word(b.data()+p+4)>b.size()-p-8){error="truncated helicopter source chunk";return false;}
        const auto id=Word(b.data()+p),size=Word(b.data()+p+4);
        if(id&&!visit(id,b.subspan(p+8,size),offset+p+8))return false;p+=8+size;}return true;
}
bool CollisionBounds(Bytes b,std::size_t at,unsigned key,float* extents,float* pivot,std::vector<unsigned char>& records,std::string& error){
    bool found=false;const bool valid=Chunks(b,at,[&](unsigned id,Bytes data,std::size_t offset){
        if(id==0x8003b900u){
            return Chunks(data,offset,[&](unsigned,Bytes shape,std::size_t start){
                const auto pad=(0-start)&15;if(pad>shape.size())return true;shape=shape.subspan(pad);
                if(shape.size()>=0x40&&Word(shape.data())==key&&Word(shape.data()+4)>0){
                    for(unsigned i=0;i<3;++i){extents[i]=Short(shape.data()+0x20+i*2)*.001f;pivot[i]=Short(shape.data()+0x28+i*2)*.001f;}const unsigned count=Word(shape.data()+4);if(count>(shape.size()-16)/0x30){error="invalid helicopter collision run";return false;}
                    records.assign(shape.begin()+16,shape.begin()+16+count*0x30);found=true;}return true;},error);
        }if(id&0x80000000u)found=CollisionBounds(data,offset,key,extents,pivot,records,error)||found;return error.empty();},error);return valid&&found;
}
struct SheetCache {bool valid=false;float height=0;std::array<std::array<float,4>,3> vertices{};};
struct SheetMesh {int section;std::vector<unsigned char> triangles;};
struct Section {unsigned id,file,offset,plain,stored;bool loaded=false;};
struct Sheets {
    unsigned sectionBand=0;
    std::vector<std::vector<unsigned char>> boundaries;
    std::vector<SheetMesh> meshes;
    std::vector<Section> sections;
    std::unordered_map<unsigned,std::filesystem::path> streams;
    bool Register(Bytes b,std::size_t offset,std::string& error){
        return Chunks(b,offset,[&](unsigned id,Bytes data,std::size_t at){
            if(id==0x34151u){if(data.size()<4){error="missing helicopter section band";return false;}sectionBand=Word(data.data());}
            else if(id==0x34152u)while(!data.empty()){
                if(data.size()<36||static_cast<signed char>(data[10])<0){error="invalid helicopter section boundary";return false;}
                const auto size=36+std::size_t(data[10])*8;if(size>data.size()){error="truncated helicopter section boundary";return false;}
                boundaries.emplace_back(data.begin(),data.begin()+size);data=data.subspan(size);
            } else if(id==0x34110u){
                if(data.size()%92){error="invalid helicopter section directory";return false;}
                for(std::size_t p=0;p<data.size();p+=92){const auto* row=data.data()+p;sections.push_back({unsigned(static_cast<unsigned short>(Short(row+8))),Word(row+16),Word(row+20),Word(row+24),Word(row+28)});}
            } else if(id==0x34159u){
                // AdoptTaggedBlock74B3A0: align the serialized mesh header,
                // +08 section, +0C triangle count, +18 packed triples.
                const auto pad=(0-at)&15;if(pad>data.size())return true;data=data.subspan(pad);
                if(data.size()<24||Word(data.data()+12)>(data.size()-24)/18){error="truncated authored helicopter sheet";return false;}
                const auto count=Word(data.data()+12);meshes.push_back({std::bit_cast<int>(Word(data.data()+8)),{data.begin()+24,data.begin()+24+count*18}});
            } else if(id&0x80000000u)return Register(data,at,error);
            return true;},error);
    }
    bool Initialize(const std::filesystem::path& root,Bytes track,std::string& error){
        std::ifstream manifest(platform::BundledAssetPath("manifests/race-world.txt"));if(!manifest){error="cannot open helicopter stream manifest";return false;}
        std::string line;while(std::getline(manifest,line)){std::istringstream row(line);std::string verb,path;unsigned slot;if(row>>verb&&verb=="stream"){if(!(row>>slot>>path)){error="invalid helicopter stream manifest";return false;}streams[slot]=root/path;}}
        return Register(track,0,error);
    }
    bool Load(int id,std::string& error){
        // Near geometry lives in the +band resource owner (RebindScenery72BF80).
        for(auto& section:sections)if(int(section.id)==id+int(sectionBand)&&!section.loaded){
            const auto path=streams.find(section.file);if(path==streams.end()){error="unknown helicopter sheet stream";return false;}
            std::ifstream file(path->second,std::ios::binary|std::ios::ate);const auto size=file.tellg();
            if(size<0||section.offset>static_cast<unsigned long long>(size)||section.stored>static_cast<unsigned long long>(size)-section.offset){error="helicopter sheet section exceeds stream";return false;}
            std::vector<unsigned char> data(section.stored);
            if(!file.seekg(section.offset)||!file.read(reinterpret_cast<char*>(data.data()),data.size())){error="cannot read helicopter sheet section";return false;}
            if(section.plain!=section.stored){std::vector<unsigned char> decoded;if(!file::DecodeResourceBlock(data,decoded)||decoded.size()!=section.plain){error="cannot decode helicopter sheet section";return false;}data=std::move(decoded);}
            // Section resources retain their original file alignment.
            if(!Register(data,section.offset,error))return false;section.loaded=true;break;
        }return true;
    }
    bool Elevation(SheetCache& cache,const float* point,float* normal,bool& covered,std::string& error){
        covered=false;
        if(!cache.valid||!math::PointInsideWideRing(point,cache.vertices.data(),3)){
            const std::vector<unsigned char>* boundary=nullptr;float closest=.1f;
            for(unsigned index=0;index<boundaries.size();++index){const auto& row=boundaries[index];const auto* p=row.data();
                const int key=Short(p+8);if(key/100<1||key/100>20||key%100<1||unsigned(key%100)>=sectionBand)continue;
                if(point[0]>=Float(p+12)&&point[1]>=Float(p+16)&&point[0]<=Float(p+20)&&point[1]<=Float(p+24)&&
                   math::PointInsideRingOnStack(point,p+36,int(static_cast<signed char>(p[10])))){
                    std::rotate(boundaries.begin(),boundaries.begin()+index,boundaries.begin()+index+1);boundary=&boundaries.front();break;}
                const float distance=math::geometry::OutlineDistance(reinterpret_cast<const float*>(p+12),reinterpret_cast<const float*>(p+20),
                    reinterpret_cast<const signed char*>(p+10),p+36,point,true,closest);
                if(distance<closest||(boundary&&distance==closest&&Short(p+8)<Short(boundary->data()+8))){closest=distance;boundary=&row;}
            }
            if(!boundary){cache.valid=false;return true;}const int id=Short(boundary->data()+8);
            if(!Load(id,error))return false;cache.valid=false;
            const int x=math::IntegerConversion::ToInt32(math::Calculation(point[0])*4),y=math::IntegerConversion::ToInt32(math::Calculation(point[1])*4);
            for(const auto& mesh:meshes)if(mesh.section==id){
                for(std::size_t at=0;at<mesh.triangles.size();at+=18){const auto* p=mesh.triangles.data()+at;
                    const int xs[]{Short(p),Short(p+2),Short(p+4)},ys[]{Short(p+6),Short(p+8),Short(p+10)};
                    if(x<*std::min_element(xs,xs+3)||x>*std::max_element(xs,xs+3)||y<*std::min_element(ys,ys+3)||y>*std::max_element(ys,ys+3))continue;
                    std::array<std::array<float,4>,3> triangle{};for(unsigned i=0;i<3;++i)triangle[i]={xs[i]*.25f,ys[i]*.25f,Short(p+12+i*2)*.0625f,0};
                    if(!math::PointInsideWideRing(point,triangle.data(),3))continue;cache.vertices=triangle;cache.valid=true;break;
                }break;
            }if(!cache.valid)return true;
        }
        const auto& a=cache.vertices[0];const auto& b=cache.vertices[1];const auto& c=cache.vertices[2];float first[3],second[3],cross[3];
        math::WithPrecision([&]<class Real>{
            for(unsigned i=0;i<3;++i){first[i]=Real(c[i])-a[i];second[i]=Real(b[i])-a[i];}
            cross[0]=Real(second[1])*first[2]-Real(second[2])*first[1];
            cross[1]=Real(second[2])*first[0]-Real(second[0])*first[2];
            cross[2]=Real(second[0])*first[1]-Real(second[1])*first[0];});
        math::NormaliseIntoGated(cross,cross);
        cache.height=math::WithPrecision([&]<class Real>{
            const Real over=Real(cross[1])*point[1]+Real(cross[0])*point[0];
            const Real below=(Real(cross[2])*a[2]+Real(cross[1])*a[1])+Real(cross[0])*a[0];
            return float((over-below)*(-Real(1)/cross[2]));});
        if(normal)std::copy_n(cross,3,normal);covered=true;return true;
    }
};
}
struct NativeHelicopterMotion::Impl {
    RigidBody body{};RigidBodyState physical{},*current=&physical;
    struct Shape {RigidBodyPrimitive primitive{};unsigned surfaceKey=0;};
    std::vector<Shape> shapes;
    std::vector<WorldCollisionEvent> impacts;
    std::array<std::uintptr_t,14> frameMethods{};
    static RigidBody& FrameBody(void* p){return *reinterpret_cast<RigidBody*>(static_cast<unsigned char*>(p)-offsetof(RigidBody,articulationSecondaryTable));}
    struct Services final:WorldCollisionServices {
        Impl& owner;BoundCollisionSurface shared{};
        explicit Services(Impl& p):owner(p){}
        const float* Coefficient(RigidBody&,unsigned offset,unsigned index)override {
            const auto* base=owner.policy.data()+offset;const unsigned count=static_cast<unsigned short>(Short(base+2));
            return reinterpret_cast<const float*>(base+8+4*(index<count?index:0));
        }
        BoundCollisionSurface BindSurface(const void* collection)override {
            const auto* p=static_cast<const unsigned char*>(collection);return {collection,Float(p+0xe0),Float(p+0xe8),nullptr};
        }
        BoundCollisionSurface& SharedSurface()override{return shared;}
        void ReleaseSurface(BoundCollisionSurface&)override{}
        void PlaceContact(RigidBody&,BoundCollisionSurface&,WorldContact&,CollisionFrame& out)override{
            out.SetInertiaDiagonal(owner.policy.data()+0x20);
        }
        std::uintptr_t Identity(RigidBody& b)override{return reinterpret_cast<std::uintptr_t>(&b);}
        void ReportOffset(RigidBody& b,float* p)override{b.Motion().TransformWorldPoint(p,0);}
        void Publish(const WorldCollisionEvent& event)override{owner.impacts.push_back(event);}
    }services{*this};
    bool DecodeShapes(Bytes records,std::string& error) {
        if(records.size()<0x30){error="truncated helicopter collision root";return false;}
        const auto offer=[&](const unsigned char* node,bool expanded) {
            const unsigned flags=static_cast<unsigned short>(Short(node+0x0e));
            if((expanded&&(flags&0x20))||!(flags&0x0e))return;
            const unsigned kind=(flags&0x40)?1u:(flags&0x80)?2u:0u;if(!kind)return;
            unsigned mask=(flags&1)?8u:0u;if(flags&8)mask|=4;if(flags&2)mask|=1;if(flags&4)mask|=2;
            float dimensions[3],offset[3];unsigned orientation[4];
            math::WithPrecision([&]<class Real>{
                for(unsigned i=0;i<3;++i){dimensions[i]=Real(Short(node+0x10+i*2))*.001f;offset[i]=expanded?float(Real(Short(node+8+i*2))*.001f):0.f;}
                for(unsigned i=0;i<4;++i)orientation[i]=std::bit_cast<unsigned>(expanded?float(Real(Short(node+i*2))*.00003051851f):float(i==3));
                if(kind==1)for(unsigned i=0;i<3;++i)dimensions[i]=Real(dimensions[i])+Float(policy.data()+i*4);
            });
            if(kind==2){std::fill_n(dimensions,3,Float(node+0x20));std::fill_n(orientation,3,0u);orientation[3]=0x3f800000u;mask|=0x10;}
            const unsigned surface[2]{},context[]{Word(node+0x28)};Shape shape;
            shape.primitive.Initialize({dimensions,offset,surface,kind,orientation,mask,context});
            shape.surfaceKey=Word(node+0x24);if(!shape.surfaceKey)shape.surfaceKey=Word(policy.data()+0xa8);
            if(kind==2)shapes.insert(shapes.begin(),shape);else shapes.push_back(shape);
        };
        const auto* root=records.data();const unsigned count=root[0x16];const int first=Short(root+0x1e);
        if(count&&first>=0){if(std::size_t(first)>records.size()/0x30||count>records.size()/0x30-std::size_t(first)){error="helicopter collision children exceed run";return false;}
            for(unsigned i=0;i<count;++i)offer(root+(unsigned(first)+i)*0x30,true);}
        if(shapes.empty())offer(root,false);return true;
    }
    void LinkShapes(){
        auto* sentinel=reinterpret_cast<RigidBodyPrimitive*>(&body.geometryList);
        body.geometryList.next=body.geometryList.previous=sentinel;body.broadphaseRadius=0;body.primitiveCount=0;
        for(auto& shape:shapes){auto& p=shape.primitive;auto* tail=static_cast<RigidBodyPrimitive*>(body.geometryList.previous);
            p.previous=tail;p.next=sentinel;if(tail==sentinel)body.geometryList.next=&p;else tail->next=&p;body.geometryList.previous=&p;
            body.broadphaseRadius=std::max(body.broadphaseRadius,float(math::Calculation(Length(p.offset))+Length(p.dimensions)));++body.primitiveCount;
            reinterpret_cast<const math::Matrix4*>(physical.basis)->Rotate(p.offset,p.previousCenter);
            for(unsigned i=0;i<3;++i)p.previousCenter[i]=float(math::Calculation(p.previousCenter[i])+physical.position[i]);}
    }
    alignas(4) std::array<unsigned char,0x100> policy{};
    std::array<float,3> inertiaScale{},halfExtents{},pivot{},offset{},previousVelocity{},filteredAcceleration{},keptSpin{},desiredVelocity{},desiredFacing{};
    std::vector<unsigned char> specs;
    Sheets sheets;SheetCache altitude,ahead,target;
    DrivingState published{};
    bool ready=false,brake=false;
    float Spec(unsigned offset)const{return Float(specs.data()+offset);}
    void Publish(){std::copy_n(physical.basis,16,published.body.begin());std::copy_n(physical.position,3,published.body.begin()+12);
        std::copy_n(physical.linearVelocity,3,published.velocity.begin());std::copy_n(physical.angularRate,3,published.angularVelocity.begin());
        published.modelPivot=pivot;published.speed=Length(physical.linearVelocity);published.heading=std::atan2(physical.basis[8],physical.basis[10]);}
    void Tilt(float* motion,float* spin){
        // TiltTwoAxesFromSines6A2030 uses the real body transforms.
        body.Motion().TransformWorldPoint(motion,0);
        math::WithPrecision([&]<class Real>{for(unsigned i=0;i<3;++i){filteredAcceleration[i]=Real(filteredAcceleration[i])*4;motion[i]=(Real(filteredAcceleration[i])+motion[i])*.2f;}});
        float angle=math::WithPrecision([&]<class Real>{return float(-((Real(9)/80.f)*motion[2]*Spec(0x38)));});
        if(motion[1]>0&&published.speed>15&&physical.linearVelocity[1]>0)angle=float(math::Calculation(motion[1])*.035f+angle);
        angle=std::clamp(angle,-.1f,.1f);
        float axis[3],given[3],turned[3],carried[3];std::copy_n(physical.basis+8,3,axis);std::copy_n(axis,3,given);
        axis[1]=float(nfs::Sine(math::Calculation(angle)*6.2831855f));math::NormaliseIntoGated(axis,axis);
        const auto cross=[](float* out,const float* a,const float* b){math::WithPrecision([&]<class Real>{
            out[0]=Real(b[2])*a[1]-Real(b[1])*a[2];out[1]=Real(a[2])*b[0]-Real(a[0])*b[2];out[2]=Real(b[1])*a[0]-Real(b[0])*a[1];});};
        cross(turned,axis,given);std::copy_n(physical.angularRate,3,carried);body.Motion().TransformWorldPoint(carried,0);carried[1]=carried[2]=0;
        body.Motion().TransformWorldPoint(turned,0);carried[0]=std::clamp(float(-math::Calculation(turned[0])*Spec(0x1c)),-1.f,1.f);
        angle=math::WithPrecision([&]<class Real>{return float(-((Real(12)/80.f)*motion[0]*Spec(0x40)));});angle=std::clamp(angle,-.1f,.1f);
        std::copy_n(physical.basis,3,given);std::copy_n(given,3,axis);axis[1]=float(nfs::Sine(math::Calculation(angle)*6.2831855f));math::NormaliseIntoGated(axis,axis);
        cross(turned,axis,given);body.Motion().TransformWorldPoint(turned,0);carried[2]=std::clamp(float(-math::Calculation(turned[2])*Spec(0x60)),-1.f,1.f);
        body.Motion().TransformLocalVector(carried,0);std::copy_n(carried,3,spin);const float zero[3]{};body.Dynamics().AddTorque(zero);
    }
};
NativeHelicopterMotion::NativeHelicopterMotion():impl_(std::make_unique<Impl>()){}
NativeHelicopterMotion::~NativeHelicopterMotion()=default;
bool NativeHelicopterMotion::Ready()const{return impl_->ready;}
const DrivingState& NativeHelicopterMotion::State()const{return impl_->published;}
bool NativeHelicopterMotion::Initialize(const std::filesystem::path& root,const attrib::NativeAttributeAccess& attributes,Bytes track,std::string& error){
    auto next=std::make_unique<Impl>();const auto& image=attributes.image;
    const auto* vehicle=image.Find(nfs::HashString("pvehicle"),nfs::HashString("copheli"));
    if(!vehicle||!image.Range(vehicle->base,0x3c)){error="missing helicopter vehicle attributes";return false;}
    const auto record=[&](const char* name,unsigned minimum)->Bytes{const auto at=attributes.Value(*vehicle,nfs::HashString(name));
        const auto* c=image.Find(image.Word(at),image.Word(at+4));if(!c||!image.Range(c->base,minimum))return {};return std::span(image.bytes).subspan(c->base,minimum);};
    const auto rigid=record("rigidbodyspecs",0x100),specs=record("chopperspecs",0x64);
    if(rigid.empty()||specs.empty()){error="missing helicopter physics attributes";return false;}
    std::copy(rigid.begin(),rigid.end(),next->policy.begin());next->specs.assign(specs.begin(),specs.end());
    const auto bounds=file::ShareImmutableResource<file::ResourceBundle>(root/"GLOBAL/GLOBALB.BUN",
        [&](auto& value,std::string& why){return value.Read(root/"GLOBAL/GLOBALB.BUN",why);},error);
    if(!bounds)return false;
    std::vector<unsigned char> collisionRecords;
    if(!CollisionBounds(bounds->Bytes(),0,image.Word(vehicle->base+0x18),next->halfExtents.data(),next->pivot.data(),collisionRecords,error)){if(error.empty())error="missing helicopter collision bounds";return false;}
    if(!next->sheets.Initialize(root,track,error))return false;
    auto& p=next->physical;auto& b=next->body;b.state=&next->current;b.collisionPolicy=reinterpret_cast<BodyCollisionPolicy*>(next->policy.data());
    p.mass=Float(image.bytes.data()+vehicle->base+0x38);p.inverseMass=float(math::Calculation(1)/p.mass);
    std::copy_n(next->halfExtents.data(),3,b.extents);std::memcpy(b.pivotOffset,rigid.data()+0x90,12);
    std::memcpy(next->inertiaScale.data(),image.bytes.data()+vehicle->base,12);
    b.geometryList.next=b.geometryList.previous=&b.geometryList;b.ownedList.next=b.ownedList.previous=&b.ownedList;
    b.worldDimensions[1]=1;p.collisionFlags=0x40;p.participationFlags=2;
    math::ComputeBoxInertia(reinterpret_cast<float*>(p.referenceVector),p.mass,b.extents[0],b.extents[1],b.extents[2],next->inertiaScale.data());
    if(!next->DecodeShapes(collisionRecords,error))return false;
    if(next->shapes.empty()) {
        // CreateGeometries6A6E30 falls back after the collection submits no
        // eligible nodes. COPHELI's root has flags40, no contact bits.
        const unsigned surface[2]{},quaternion[4]{0,0,0,0x3f800000u},context[1]{};
        const float offset[3]{};float dimensions[3];
        for(unsigned i=0;i<3;++i)dimensions[i]=next->halfExtents[i]+Float(rigid.data()+i*4);
        next->shapes.emplace_back();
        next->shapes.back().primitive.Initialize({dimensions,offset,surface,1,quaternion,7,context});
        next->shapes.back().surfaceKey=Word(rigid.data()+0xa8);
    }
    const auto address=[](auto fn){return reinterpret_cast<std::uintptr_t>(fn);};
    auto& table=next->frameMethods;
    table[0]=address(+[](void* p)->const float*{return Impl::FrameBody(p).state[0]->position;});
    table[2]=address(+[](void* p)->const float*{return Impl::FrameBody(p).state[0]->angularRate;});
    table[4]=address(+[](void* p)->const float*{return Impl::FrameBody(p).state[0]->linearVelocity;});
    table[6]=address(+[](void* p)->const void*{return Impl::FrameBody(p).state[0]->basis;});
    table[10]=address(+[](void* p)->const float*{return reinterpret_cast<const float*>(Impl::FrameBody(p).state[0]->referenceVector);});
    table[11]=address(+[](void* p)->math::Calculation{return Impl::FrameBody(p).state[0]->mass;});
    table[12]=address(+[](void* p)->const float*{return Impl::FrameBody(p).pivotOffset;});
    table[13]=address(+[](void* p)->unsigned char{return Impl::FrameBody(p).IsImmobile();});
    b.articulationSecondaryTable=reinterpret_cast<std::uintptr_t>(table.data());b.kind=1;
    next->LinkShapes();next->ready=true;impl_=std::move(next);return true;
}
void NativeHelicopterMotion::Place(const DrivingMatrix& pose){
    auto& s=*impl_;s.physical.modelingState=0;std::copy_n(pose.data()+12,3,s.physical.position);s.body.Motion().SetOrientation(pose.data());
    std::fill_n(s.physical.linearVelocity,3,0.f);std::fill_n(s.physical.angularRate,3,0.f);std::fill_n(s.physical.accumulatedForce,3,0.f);std::fill_n(s.physical.accumulatedMoment,3,0.f);
    s.offset={};s.previousVelocity={};s.filteredAcceleration={};s.keptSpin={};s.desiredVelocity={};s.desiredFacing={};s.altitude={};s.ahead={};s.target={};s.LinkShapes();s.impacts.clear();s.Publish();
}
void NativeHelicopterMotion::ClearCollisionEvents(){impl_->impacts.clear();}
std::span<const WorldCollisionEvent> NativeHelicopterMotion::CollisionEvents()const{return impl_->impacts;}
bool NativeHelicopterMotion::ResolveContact(NativeDrivingVehicle& vehicle){
    auto& s=*impl_;if(!s.ready||s.shapes.empty())return false;
    const bool hit=vehicle.ResolveContact({s.body,s.physical,s.shapes.front().primitive,s.policy,s.services});
    if(hit)s.Publish();return hit;
}
void NativeHelicopterMotion::BindCollisionWorld(const DrivingWorld& world){
    auto& s=*impl_;
    if(world.collision)for(auto& shape:s.shapes)
        shape.primitive.surfaceCollection=reinterpret_cast<std::uintptr_t>(world.collision->SurfaceCollection(shape.surfaceKey));
    if(world.scene&&world.scene->defaultSurface)s.services.shared=s.services.BindSurface(world.scene->defaultSurface);
}
void NativeHelicopterMotion::BeginFrame(float dt){
    auto& s=*impl_;if(!s.ready)return;RigidBodyFrameCycle(s.body).BeginFrame(std::bit_cast<unsigned>(dt));s.Publish();
}
bool NativeHelicopterMotion::OnDriving(const float* destination,float requestedSpeed,const float* reference,
        const float* look,const float* eye,const float* cameraDirection,std::string& error){
    auto& s=*impl_;if(!s.ready)return false;
    return math::WithPrecision([&]<class Real>{
        auto& p=s.physical;float aim[3],probe[3],ceiling[3],push[3]{},step[3],normal[3],drift[3];
        for(unsigned i=0;i<3;++i){aim[i]=Real(p.linearVelocity[i])*.45f+p.position[i];probe[i]=Real(p.linearVelocity[i])*.65f+p.position[i];}
        ceiling[0]=Real(reference[0])*.45f+destination[0];ceiling[1]=destination[1];ceiling[2]=Real(reference[2])*.45f+destination[2];
        // AvoidCamera417790, in the native world's equivalent of (-Y,Z,X).
        if(eye&&cameraDirection){float centre[3],predicted[3],difference[3],crossing[3];
            for(unsigned i=0;i<3;++i){centre[i]=Real(cameraDirection[i])*4+eye[i];predicted[i]=Real(p.linearVelocity[i])*.2f+p.position[i];difference[i]=Real(p.position[i])-centre[i];}
            const float distance=Length(difference);float radius=7;if(distance<7&&distance>2)radius=Real(distance)-.5f;
            if(math::geometry::SegmentSphere(p.position,predicted,centre,radius,crossing)){
                for(unsigned i=0;i<3;++i)normal[i]=Real(crossing[i])-centre[i];math::NormaliseIntoGated(normal,normal);
                const Real depth=(Real(crossing[2])-predicted[2])*normal[2]+(Real(crossing[1])-predicted[1])*normal[1]+(Real(crossing[0])-predicted[0])*normal[0];
                for(unsigned i=0;i<3;++i)ceiling[i]=Real(normal[i])*depth+predicted[i];
                const Real along=Real(normal[0])*p.linearVelocity[0]+Real(normal[2])*p.linearVelocity[2]+Real(normal[1])*p.linearVelocity[1];
                const float scale=(Real(7)-radius)*.5f+1.2f;const Real amount=std::abs(along)*scale;
                for(unsigned i=0;i<3;++i)p.linearVelocity[i]=Real(normal[i])*amount+p.linearVelocity[i];
            }
        }
        // CheckHeightSheets417580: independent caches for the destination,
        // prediction and near aim, preserving the authored no-coverage paths.
        bool covered=false;float point[]{ceiling[2],-ceiling[0]};
        if(!s.sheets.Elevation(s.altitude,point,nullptr,covered,error))return false;
        if(covered&&s.altitude.height>ceiling[1])ceiling[1]=s.altitude.height;
        point[0]=probe[2];point[1]=-probe[0];float surface[3];
        if(!s.sheets.Elevation(s.ahead,point,surface,covered,error))return false;
        if(covered&&s.ahead.height>probe[1]){
            for(unsigned i=0;i<3;++i)step[i]=Real(probe[i])-p.position[i];step[1]=Real(s.ahead.height)-p.position[1];
            math::NormaliseIntoGated(step,step);const float across=-Real(surface[1]);
            const Real side=std::abs(Real(step[2])*across-Real(step[0])*surface[0]);
            push[1]=step[1];const float forward=side*surface[0]*.4f;
            push[0]=Real(step[0])+Real(across)*side*.4f;push[2]=Real(step[2])+forward;
        }
        point[0]=aim[2];point[1]=-aim[0];
        if(!s.sheets.Elevation(s.target,point,surface,covered,error))return false;
        if(covered&&s.target.height>aim[1]){
            for(unsigned i=0;i<3;++i)step[i]=Real(aim[i])-p.position[i];step[1]=Real(s.target.height)-p.position[1];
            const float length=Length(step);float reach[3];for(unsigned i=0;i<3;++i)reach[i]=Real(ceiling[i])-p.position[i];
            const Real reachLength=Length(reach);float raised[3];std::copy_n(step,3,raised);
            if(length>.2f){const float scale=reachLength/length;for(unsigned i=0;i<3;++i)raised[i]=Real(step[i])*scale+p.position[i];}
            else {std::copy_n(aim,3,raised);raised[1]=s.target.height;}
            if(raised[1]>ceiling[1])ceiling[1]=raised[1];
            math::NormaliseIntoGated(step,step);const float across=-Real(surface[1]);
            const float twist=Real(step[2])*across-Real(step[0])*surface[0];
            const Real size=std::abs(Real(twist));const Real lateral=Real(across)*size*.3f;
            const float forward=size*surface[0]*.3f;
            step[0]=Real(step[0])+lateral;step[2]=Real(step[2])+forward;
            const Real speed=s.published.speed;for(unsigned i=0;i<3;++i)p.linearVelocity[i]=Real(step[i])*speed;
        }
        for(unsigned i=0;i<3;++i)step[i]=Real(ceiling[i])-aim[i];const float length=Length(step),climb=step[1];step[1]=0;
        drift[0]=Real(p.linearVelocity[0])-reference[0];drift[1]=p.linearVelocity[1];drift[2]=Real(p.linearVelocity[2])-reference[2];
        math::NormaliseIntoGated(step,normal);
        const float closing=Real(normal[2])*drift[2]+Real(normal[1])*drift[1]+Real(drift[0])*normal[0];
        const float along=Real(normal[0])*p.linearVelocity[0]+Real(normal[2])*p.linearVelocity[2]+Real(normal[1])*p.linearVelocity[1];
        s.brake=false;float speed=requestedSpeed;
        if(closing>3){const float cap=std::min(float(Real(s.published.speed)*.2f+30),80.f);
            const Real braking=std::min(Real(2)*closing,Real(cap));const Real reachable=Real(closing)*closing/(braking*1.55f);
            if(reachable>=length){speed=Real(speed)*.4f;s.brake=true;}}
        else if(along<-1&&length<15)s.brake=true;
        if(length>2){const Real ratio=Real(speed)/length;step[0]=Real(step[0])*ratio;step[2]=Real(step[2])*ratio;}
        Real rise=climb;
        if(climb>=0&&climb<7){rise=Real(climb)*5;if(reference[1]>0)rise+=Real(reference[1])+reference[1];}
        else if(climb<0&&climb>-5){rise=Real(climb)*3;if(reference[1]<0)rise+=reference[1];}
        step[1]=rise;const Real pushLength=Length(push);
        if(pushLength>.1f){const Real scale=Real(speed)/pushLength*.3f;for(unsigned i=0;i<3;++i)step[i]=Real(step[i])*.7f+Real(push[i])*scale;}
        std::copy_n(step,3,s.desiredVelocity.begin());
        for(unsigned i=0;i<3;++i)s.desiredFacing[i]=Real(look[i])-p.position[i];
        return true;
    });
}
void NativeHelicopterMotion::Simulate(float dt){
    auto& s=*impl_;if(!s.ready)return;
    math::WithPrecision([&]<class Real>{
        auto& p=s.physical;auto& b=s.body;
        // SimpleChopper6A2430 removes the preceding body offset, rotates the
        // new half-height displacement, then applies it in world space.
        for(unsigned i=0;i<3;++i)p.position[i]=Real(p.position[i])-s.offset[i];
        const float down[]{0,-b.extents[1],0};reinterpret_cast<const math::Matrix4*>(p.basis)->Rotate(down,s.offset.data());
        for(unsigned i=0;i<3;++i)p.position[i]=Real(p.position[i])+s.offset[i];
        const Real length=Length(s.desiredVelocity.data()),maximum=s.Spec(0x44);
        if(length>maximum){const Real scale=maximum/length;for(auto& v:s.desiredVelocity)v=Real(v)*scale;}
        const Real reach=Real(s.published.speed)*.6f+30.f;float maximumAcceleration=std::min(float(reach),80.f);if(s.brake)maximumAcceleration=80;
        float delta[3];for(unsigned i=0;i<3;++i)delta[i]=Real(s.desiredVelocity[i])-p.linearVelocity[i];
        const Real ratio=Real(Length(delta))*2;const float roundedRatio=ratio;float force[3];
        if(ratio>1&&(roundedRatio>maximumAcceleration||s.brake)){
            const Real scale=Real(maximumAcceleration)/roundedRatio;for(unsigned i=0;i<3;++i)force[i]=Real(delta[i])*scale;
        }else for(unsigned i=0;i<3;++i)force[i]=Real(delta[i])*2;
        for(auto& value:force)value=Real(value)*p.mass;
        force[1]=Real(force[1])-Real(p.mass)*Float(s.policy.data()+0xf0);
        b.Dynamics().AddLinearForce(force);
        float spin[3]{};
        if(dt>.005f){float measured[3];for(unsigned i=0;i<3;++i)measured[i]=(Real(p.linearVelocity[i])-s.previousVelocity[i])/dt;s.Tilt(measured,spin);}
        float ideal[3]{s.desiredFacing[0],0,s.desiredFacing[2]};math::NormaliseIntoGated(ideal,ideal);
        const float crossY=Real(ideal[2])*p.basis[8]-Real(p.basis[10])*ideal[0];
        const float yaw=std::clamp(float(Real(crossY)*-8.f),-1.3f,1.3f);
        for(unsigned i=0;i<3;++i){s.keptSpin[i]=Real(s.keptSpin[i])*7;
            s.keptSpin[i]=(Real(i==1?yaw:spin[i])+s.keptSpin[i])*.125f;p.angularRate[i]=s.keptSpin[i];s.previousVelocity[i]=p.linearVelocity[i];}
        // RigidBody6972D0: the authored helicopter has zero linear/angular
        // drag; retain the shared force law for nonzero external coefficients.
        for(unsigned angular=0;angular<2;++angular){
            const auto offset=angular?0x60u:0x10u;float coefficients[3],areas[3],motion[3],drag[3];
            bool nonzero=false;for(unsigned i=0;i<3;++i){coefficients[i]=Float(s.policy.data()+offset+i*4);nonzero|=coefficients[i]!=0;motion[i]=angular?p.angularRate[i]:p.linearVelocity[i];
                if(angular){const unsigned a=(i+1)%3,c=(i+2)%3;areas[i]=Real(nfs::SquareRoot(Real(b.extents[a])*b.extents[a]+Real(b.extents[c])*b.extents[c]))*b.extents[i]*4;}
                else areas[i]=Real(b.extents[i])*b.extents[i]*4;}
            if(!nonzero)continue;b.Motion().TransformWorldPoint(motion,0);
            reinterpret_cast<DragForce*>(drag)->Calculate(motion,coefficients,areas,1.225f);b.Motion().TransformLocalVector(drag,0);
            if(angular)b.Dynamics().AddTorque(drag);else b.Dynamics().AddLinearForce(drag);
        }
        p.participationFlags&=~4u;s.Publish();
    });
}
}
