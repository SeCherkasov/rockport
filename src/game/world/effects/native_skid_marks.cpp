#include "game/world/effects/native_skid_marks.h"
#include "game/world/collision/world_queries.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/geometry/skidsegment.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <bit>
#include <cmath>
namespace nfs::world {
namespace {
void Grow(NativeSkidMarks::Point& low,NativeSkidMarks::Point& high,const NativeSkidMarks::Point& point,float radius) {
    math::GrowBoxBySphere(low.data(),high.data(),point.data(),radius);
}
}
void NativeSkidMarks::SetCapacity(unsigned capacity){capacity_=capacity;while(sets_.size()>capacity_)sets_.pop_back();}
void NativeSkidMarks::Stop(Maker maker){for(auto& set:sets_)if(set.maker==maker)set.maker=0;}
void NativeSkidMarks::StopAll(){for(auto& set:sets_)set.maker=0;}
unsigned NativeSkidMarks::FindClan(const Point& point,unsigned frame) {
    // FindOrCreate72EDB0: signed conversion before the arithmetic shift.
    const auto cell=[](float v){return math::IntegerConversion::ToInt32(math::Calculation(v)*65536.f)>>22;};
    const unsigned key=(unsigned(cell(point[1]))<<16)+(unsigned(cell(point[0]))&0xffffu);
    auto clan=std::find_if(clans_.begin(),clans_.end(),[&](const auto& value){return value.key==key;});
    if(clan==clans_.end()) {
        if(clans_.size()==40){const auto evicted=clans_.back().key;sets_.remove_if([&](const auto& set){return set.clan==evicted;});clans_.pop_back();}
        clans_.push_front({key,0,point,point});
    }else{clan->stamp=frame;clans_.splice(clans_.begin(),clans_,clan);}
    return key;
}
std::list<NativeSkidMarks::Set>::iterator NativeSkidMarks::Create(Maker maker,const Point& point,
        const Point& offset,unsigned kind,float level,unsigned frame) {
    if(sets_.size()==capacity_)sets_.pop_back();const unsigned clan=FindClan(point,frame);
    sets_.push_front({});auto set=sets_.begin();set->maker=maker;set->kind=kind;set->clan=clan;
    set->creation=nextCreation_++;
    set->low=set->high=set->centre=point;Add(*set,point,offset,level);return set;
}
bool NativeSkidMarks::Add(Set& set,const Point& point,const Point& offset,float level) {
    return math::WithPrecision([&]<class Real>() {
        using Wide=math::Calculation;
        const auto r=[](Wide v){return math::RoundCalculation<Real>(v);};
        const auto f=[](Wide v){return math::StoreCalculation32(v);};
        Point direction{};float length=0;
        if(set.count) {
            Point previous{};math::SkidSegment::ReadPointAndOffset(reinterpret_cast<const math::SkidSegment*>(set.segments[set.count-1].bytes.data()),previous.data(),nullptr);
            const auto x=r(Wide(point[0])-previous[0]),y=r(Wide(point[1])-previous[1]),z=r(Wide(point[2])-previous[2]);
            length=f(std::sqrt(r(r(r(z*z)+r(y*y))+r(x*x))));
            const Point delta{f(x),f(y),f(z)};
            math::NormaliseThree(direction.data(),delta.data());
        }
        bool merge=false;
        if(set.count>=2) {
            const auto dot=r(r(r(Wide(direction[1])*set.direction[1])+r(Wide(direction[2])*set.direction[2]))+r(Wide(direction[0])*set.direction[0]));
            const auto turn=r(Wide(1)-dot);const float carried=f(r(Wide(length)+set.carried));
            if(turn>Real(.2f)){set.maker=0;return false;}
            if(!(carried>3.f)&&(carried<.25f||turn<Real(.002f))){set.carried=carried;merge=true;}
        }
        if(!merge){if(set.count==8)return true;++set.count;if(set.count>=2)set.direction=direction;set.carried=length;}
        auto& segment=set.segments[set.count-1];
        math::SkidSegment::StorePointAndOffset(reinterpret_cast<math::SkidSegment*>(segment.bytes.data()),point.data(),offset.data());
        segment.bytes[15]=static_cast<std::uint8_t>(math::IntegerConversion::ToInt32(r(Wide(level)*255.f)));
        Grow(set.low,set.high,point,length);
        const auto clan=std::find_if(clans_.begin(),clans_.end(),[&](const auto& value){return value.key==set.clan;});
        for(unsigned i=0;i<3;++i){clan->low[i]=std::min(clan->low[i],set.low[i]);clan->high[i]=std::max(clan->high[i],set.high[i]);
            volatile float sum=f(r(Wide(set.low[i])+set.high[i]));set.centre[i]=f(r(Wide(sum)*.5f));}
        return false;
    });
}
void NativeSkidMarks::Emit(Maker maker,const Point& point,const Point& offset,unsigned kind,float level,unsigned frame) {
    if(!capacity_)return;auto set=std::find_if(sets_.begin(),sets_.end(),[&](const auto& value){return value.maker==maker;});
    if(set==sets_.end()){Create(maker,point,offset,kind,level,frame);return;}
    if(set->kind==kind&&!Add(*set,point,offset,level))return;
    Point previous{},across{};const auto& last=set->segments[set->count-1];
    math::SkidSegment::ReadPointAndOffset(reinterpret_cast<const math::SkidSegment*>(last.bytes.data()),previous.data(),across.data());
    const float previousLevel=last.bytes[15]*(1.f/255.f);set->maker=0;
    auto fresh=Create(maker,previous,across,kind,previousLevel,frame);Add(*fresh,point,offset,level);
}
void NativeSkidMarks::ObserveWheel(Maker maker,const WheelInput& input,const WorldQueryScene& scene,unsigned frame) {
    if(!input.grounded || !(input.width>0)){Stop(maker);return;}
    const Point position{input.pose[14],-input.pose[12],input.pose[13]};
    math::WithPrecision([&]<class Real>() {
        using Wide=math::Calculation;
        const auto r=[](Wide v){return math::RoundCalculation<Real>(v);};
        const auto f=[](Wide v){return math::StoreCalculation32(v);};
        const auto lateral=std::max(Wide(0),r(std::fabs(r(Wide(input.lateral)*.05f))-.1f));
        const auto forward=std::max(Wide(0),r(std::fabs(r(Wide(input.forward)*.2f))-.1f));
        const auto root=std::sqrt(Wide(f(r(r(forward*forward)+r(lateral*lateral)))));
        const float strength=f(root);
        if(!(root>0) || !(strength>.3f)){Stop(maker);return;}
        // TireState745580: heading -> horizontal across, with the
        // actual wheel axle supplying the slope/intensity projection.
        float across[]{-input.heading[1],input.heading[0],0};math::NormaliseThree(across,across);
        const Point axle{input.pose[2],-input.pose[0],input.pose[1]};
        const auto dot=r(r(r(Wide(axle[2])*across[2])+r(Wide(axle[1])*across[1]))+r(Wide(axle[0])*across[0]));
        const auto raw=std::fabs(dot);const float rawStored=f(raw);
        const auto floor=rawStored<.5f?Wide(.5f):raw;
        const float scalar=f(r(r(floor*input.width)*.5f));
        math::NormaliseThreeScaled(across,across,scalar);
        float nearEnd[]{f(r(Wide(position[0])+across[0])),f(r(Wide(position[1])+across[1])),f(r(Wide(position[2])+across[2]))};
        float farEnd[]{f(r(Wide(position[0])-across[0])),f(r(Wide(position[1])-across[1])),f(r(Wide(position[2])-across[2]))};
        const float nearPoint[]{-nearEnd[1],nearEnd[2],nearEnd[0]},farPoint[]{-farEnd[1],farEnd[2],farEnd[0]};
        world::WWorldPos ground{};float normal[4]{};

        const float centre[]{input.pose[12],input.pose[13],input.pose[14]};
        if(!world::UpdateWorldPosition(ground,scene,centre,normal,false,true,0) &&
           !world::UpdateWorldPosition(ground,scene,centre,normal,false,false,0)) {Stop(maker);return;}
        if(!(ground.field_30_bits&1)){Stop(maker);return;}
        const float nearHeight=f(world::WorldPositionHeight(ground,nearPoint));
        const auto farHeight=world::WorldPositionHeight(ground,farPoint);
        auto point=position;point[2]=f(r(r(Wide(nearHeight)+farHeight)*.5f));
        across[2]=f(r(r(Wide(nearHeight)*.5f)-r(farHeight*.5f)));
        math::NormaliseThreeScaled(across,across,scalar);
        const auto product=r(Wide(rawStored)*strength);float level=f(product);
        if(product<.3f)level=.3f;
        Emit(maker,point,{across[0],across[1],across[2]},1,level,frame);
    });
}

void NativeSkidMarks::BuildVertices(const View& view,std::vector<Vertex>& vertices) {
    vertices.clear();
    for(auto clan=clans_.begin();clan!=clans_.end();) {
        auto current=clan++;
        if(view.boundsSize(view.context,current->low,current->high)<=10||!view.visible(view.context,current->low,current->high))continue;
        if(std::bit_cast<int>(view.frame-current->stamp)>300){current->stamp=view.frame;clans_.splice(clans_.begin(),clans_,current);}
        // Clan membership is ListLinkTail72B2F0, independent of the global
        // pool's LRU ring. Rendering must not reverse alpha-overlap order.
        std::vector<std::list<Set>::iterator> members;
        for(auto set=sets_.begin();set!=sets_.end();++set)if(set->clan==current->key)members.push_back(set);
        std::sort(members.begin(),members.end(),[](auto a,auto b){return a->creation<b->creation;});
        for(auto selected:members) {
            if(!view.visible(view.context,selected->low,selected->high))continue;
            const int pixels=view.pointSize(view.context,selected->centre,1.f);if(pixels<=4)continue;
            const auto lower=pixels>10?0u:math::WithPrecision([&]<class Real>() {
                using Wide=math::Calculation;
                const auto r=[](Wide v){return math::RoundCalculation<Real>(v);};
                return unsigned(math::IntegerConversion::ToInt32(r(Wide(256)-
                    r(r(r(Wide(float(pixels))-4.f)*256.f)*(1.f/6.f)))))&255u;
            });
            for(unsigned i=0;i+1<selected->count;++i) {
                Point a{},b{},c{},d{};const auto& first=selected->segments[i];const auto& second=selected->segments[i+1];
                math::SkidSegment::BuildCorners(reinterpret_cast<const math::SkidSegment*>(first.bytes.data()),a.data(),d.data());
                math::SkidSegment::BuildCorners(reinterpret_cast<const math::SkidSegment*>(second.bytes.data()),b.data(),c.data());
                for(auto* corner:{&a,&b,&c,&d})(*corner)[2]+=.05f;
                const auto colour=[&](unsigned alpha){return 0x00808080u|((alpha>lower?alpha-lower:0u)<<24);};
                const auto ca=colour(first.bytes[15]),cb=colour(second.bytes[15]);
                const Vertex corners[]{{a[0],a[1],a[2],ca,0,0},{b[0],b[1],b[2],cb,1,0},{c[0],c[1],c[2],cb,1,1},{d[0],d[1],d[2],ca,0,1}};
                for(unsigned index:{0u,1u,2u,0u,2u,3u})vertices.push_back(corners[index]);
            }
            sets_.splice(sets_.begin(),sets_,selected);
        }
    }
}
}
