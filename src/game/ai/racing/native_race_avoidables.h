#pragma once
#include <bit>
#include <span>
#include "game/world/roads/wroadnav.h"
#include "game/math/legacy/geometry_extra.h"
#include "game/math/scalar/interval.h"
#include "game/math/scalar/scalar_selection.h"
#include "game/math/scalar/scalar_math.h"
#include <array>
#include <vector>
#include <algorithm>
#include <cmath>
#include "game/math/native_transcendentals.h"
#include <cstring>
namespace nfs::ai::race_avoidance {
// Shared numerical road-avoidance path: CookieCutter765CC0, HolePunch775BE0
// and the visibility cone777110. Sources and lifetimes belong to the caller.
template<class Real> unsigned char CutCookie(std::span<unsigned,16> region,
    const float point[3],unsigned spanWord,unsigned char pushFar,unsigned mark,
    int navigationMode) {
 const auto f=[&](unsigned i){return std::bit_cast<float>(region[i]);};
 const auto store=[&](unsigned i,Real v){volatile float r=static_cast<float>(v);region[i]=std::bit_cast<unsigned>(float(r));};
 const float alongX=f(4),alongZ=f(5),heldNear=f(8),heldFar=f(9);
 const float across=static_cast<float>((Real(point[0])-f(12))*Real(alongZ)-
                                      (Real(point[2])-f(14))*Real(alongX));
 const float span=std::bit_cast<float>(spanWord);
 const float upper=static_cast<float>(Real(heldFar)+Real(span));
 const Real lower=Real(heldNear)-Real(span);
 Real held=Real(across)>lower?Real(across):lower;
 if(Real(upper)<held)held=Real(upper);
 if(!(Real(across)==held))return 0;
 region[10]|=mark|1u;
 const float originX=f(12),originZ=f(14);
 const float clearance=navigationMode==1?.1f:1.f;
 if(pushFar) {
  const float pushed=static_cast<float>(Real(across)-Real(span));
  const Real wanted=Real(clearance)+Real(heldNear);
  const float placed=wanted>Real(pushed)?static_cast<float>(wanted):pushed;
  const float y=Real(placed)*Real(-alongX)+Real(originZ);
  store(2,Real(placed)*Real(alongZ)+Real(originX));
  region[3]=std::bit_cast<unsigned>(y);
  region[9]=std::bit_cast<unsigned>(placed);
 } else {
  const float pulled=static_cast<float>(Real(across)+Real(span));
  const Real wanted=Real(heldFar)-Real(clearance);
  const float placed=wanted<Real(pulled)?static_cast<float>(wanted):pulled;
  const float y=Real(placed)*Real(-alongX)+Real(originZ);
  store(0,Real(placed)*Real(alongZ)+Real(originX));
  region[1]=std::bit_cast<unsigned>(y);
  region[8]=std::bit_cast<unsigned>(placed);
 }
 return 1;
}
}

namespace nfs::math {
void NormalisePlanar(float*,const float*);
void Scale3(const float*,float,float*);
void UMath_ScaleAdd(const float*,float,const float*,float*);
}
namespace nfs::ai::race_avoidance {
using Nav=nfs::world::WRoadNav;
struct Self {std::array<float,3> position{},velocity{},facing{},extent{};float speed=0;bool drag=false;};
struct Object {std::array<float,16> matrix{};std::array<float,3> extent{},velocity{};bool hasVehicle=true,player=false;unsigned driverClass=0;};

struct Participant {
    const void* identity=nullptr;
    const void* registry=nullptr;
    const void* driver=nullptr;
    bool enabled=true,hasBody=true,hasBodyInterface=true,hasVehicleAI=true;
    bool pursuitEngaged=false;
    Object body{};
    std::array<float,3> position{};
    float radius=20.f;
};
struct FetchFilter {
    bool ownerPursuitEngaged=false,hasOwnComponent=false,ownPeerEngaged=false;
    const void* driver=nullptr;
    const void* pointedRegistry=nullptr;
    const void* ownPeerRegistry=nullptr;
};
// Typed AIAvoidable43A810/SweepSpace enumeration. Endpoint order survives
// updates, including the original committed-key insertion sort.
class OverlapLists {
    struct Endpoint {const void* identity;float key,committed;bool minimum;};
    struct List {const void* identity;std::vector<const void*> values;};
    std::array<std::vector<Endpoint>,2> endpoints_;
    std::vector<List> lists_;
    static bool Contains(std::span<const Participant> population,const void* identity) {
        return std::any_of(population.begin(),population.end(),
            [&](const Participant& p){return p.enabled&&p.identity==identity;});
    }
    static void Insert(std::vector<Endpoint>& endpoints,Endpoint endpoint) {
        const auto place=std::find_if(endpoints.begin(),endpoints.end(),
            [&](const Endpoint& existing){return !(existing.key<endpoint.key);});
        endpoints.insert(place,endpoint);
    }
    // SweepEndpoint::Sort captures following before it relinks a node.
    // Comparisons use already committed keys, including on equal new bounds.
    static void Sort(std::vector<Endpoint>& endpoints) {
        if(endpoints.empty())return;
        const void* identity=endpoints.front().identity;
        bool minimum=endpoints.front().minimum;
        for(;;) {
            const auto found=std::find_if(endpoints.begin(),endpoints.end(),
                [&](const Endpoint& endpoint){return endpoint.identity==identity&&endpoint.minimum==minimum;});
            const std::size_t index=static_cast<std::size_t>(found-endpoints.begin());
            const bool hasFollowing=index+1<endpoints.size();
            const Endpoint following=hasFollowing?endpoints[index+1]:Endpoint{};
            endpoints[index].committed=endpoints[index].key;
            const Endpoint current=endpoints[index];
            std::size_t before=index;
            while(before>0&&current.key<endpoints[before-1].committed)--before;
            if(before<index) {
                endpoints.erase(endpoints.begin()+index);
                endpoints.insert(endpoints.begin()+before,current);
            } else {
                std::size_t after=index;
                while(after+1<endpoints.size()&&current.key>endpoints[after+1].committed)++after;
                if(after>index) {
                    endpoints.erase(endpoints.begin()+index);
                    endpoints.insert(endpoints.begin()+after,current);
                }
            }
            if(!hasFollowing)break;
            identity=following.identity;minimum=following.minimum;
        }
    }
    void Record(const void* first,const void* second) {
        for(auto& list:lists_) {
            if(list.identity==first)list.values.push_back(second);
            else if(list.identity==second)list.values.push_back(first);
        }
    }
public:
    void Update(std::span<const Participant> population) {
        for(auto& axis:endpoints_)
            std::erase_if(axis,[&](const Endpoint& endpoint){return !Contains(population,endpoint.identity);});
        lists_.clear();
        std::array<unsigned,2> active{};
        for(const auto& participant:population) {
            if(!participant.enabled)continue;
            lists_.push_back({participant.identity,{}});
            for(unsigned axis=0;axis<2;++axis) {
                auto& endpoints=endpoints_[axis];
                const auto minimum=std::find_if(endpoints.begin(),endpoints.end(),
                    [&](const Endpoint& endpoint){return endpoint.identity==participant.identity&&endpoint.minimum;});
                const unsigned coordinate=axis==0?0:2;
                const float low=participant.position[coordinate]-participant.radius;
                const float high=participant.position[coordinate]+participant.radius;
                if(minimum==endpoints.end()) {
                    Insert(endpoints,{participant.identity,low,low,true});
                    Insert(endpoints,{participant.identity,high,high,false});
                } else {
                    const auto next=minimum+1;
                    if(next==endpoints.end()||next->identity!=participant.identity||next->minimum)++active[axis];
                    minimum->key=low;
                    const auto maximum=std::find_if(endpoints.begin(),endpoints.end(),
                        [&](const Endpoint& endpoint){return endpoint.identity==participant.identity&&!endpoint.minimum;});
                    maximum->key=high;
                }
            }
        }
        for(auto& axis:endpoints_)Sort(axis);
        const unsigned axis=active[0]<active[1]?0:1;
        const auto& endpoints=endpoints_[axis];
        for(auto first=endpoints.begin();first!=endpoints.end();++first) {
            if(!first->minimum)continue;
            const auto owner=std::find_if(population.begin(),population.end(),
                [&](const Participant& p){return p.identity==first->identity;});
            const unsigned otherCoordinate=axis==0?2:0;
            const float low=owner->position[otherCoordinate]-owner->radius;
            const float high=owner->position[otherCoordinate]+owner->radius;
            for(auto second=first+1;second!=endpoints.end();++second) {
                if(second->identity==first->identity&&!second->minimum)break;
                if(!second->minimum)continue;
                const auto other=std::find_if(population.begin(),population.end(),
                    [&](const Participant& p){return p.identity==second->identity;});
                const float begin=other->position[otherCoordinate]-other->radius;
                const float end=other->position[otherCoordinate]+other->radius;
                if((begin>=low&&begin<=high)||(end>=low&&end<=high)||(begin<low&&end>high))
                    Record(first->identity,second->identity);
            }
        }
    }
    void GetAvoidables(const void* identity,std::vector<const void*>& output) const {
        output.clear();
        const auto list=std::find_if(lists_.begin(),lists_.end(),
            [&](const List& value){return value.identity==identity;});
        if(list!=lists_.end())output=list->values;
    }
};
// FetchAvoidables775A20 retains Body4039D0, ArticulatedVehicle4040D0,
// PursuitAI4038E0 and VehicleAI403700 filters in their original order.
// Overlap identities refer to the current packet, not a copied old body pose.
inline unsigned FetchAvoidables(const FetchFilter& filter,std::span<const void* const> overlaps,
    std::span<const Participant> population,std::span<Object> output) {
    unsigned written=0;
    for(const void* identity:overlaps) {
        if(written>=output.size())break;
        const auto match=std::find_if(population.begin(),population.end(),
            [&](const Participant& p){return p.identity==identity;});
        if(match==population.end()||!match->hasBody||!match->hasBodyInterface)continue;
        if(filter.hasOwnComponent&&filter.ownPeerRegistry&&
           match->registry==filter.ownPeerRegistry&&filter.ownPeerEngaged)continue;
        if(filter.ownerPursuitEngaged&&filter.driver&&match->hasVehicleAI&&match->driver==filter.driver) {
            if(filter.pointedRegistry&&filter.pointedRegistry==match->registry)continue;
            if(match->pursuitEngaged)continue;
        }
        output[written++]=match->body;
    }
    return written;
}
struct Input {
    Self self{};
    std::span<const Object> objects{};
    // Borrowed only for the synchronous Navigate call.
    std::span<world::NavCookie> visibilityScratch{};
};
template<class Real>float Store(Real value){volatile float result=value;return result;}
inline float Float(unsigned value){return std::bit_cast<float>(value);}
struct Vector4 {float at[4];};struct Matrix4 {float at[16];};
inline float Field(const void* p,unsigned offset) {float value;std::memcpy(&value,static_cast<const unsigned char*>(p)+offset,4);return value;}
inline void CopyWord(void*to,const void*from){memcpy(to,from,4);}
inline unsigned ReadWord(const float&v){return std::bit_cast<unsigned>(v);}
inline float Clamp(float v,float a,float b){return math::LargerThenCapped(v,a,b);}
inline float Maximum(float a,float b){return math::Larger(a,b);}
template<class Real> float Ramp(float v,float a,float b){return math::InverseLerp_401ae0(v,a,b);}
template<class Real>void Scale(const float*a,float v,float*out){math::Scale3(a,v,out);}
template<class Real>void ScaleAdd(const float*a,float v,const float*b,float*out){math::UMath_ScaleAdd(a,v,b,out);}
template<class Real>void NormalisePlanar(float*out,const float*in){math::NormalisePlanar(out,in);}
// ClosestCookieAhead76EED0, contiguous temporary records.
template<class Real>int Closest(const float* point,void* records,int count) {
    int found=-1;
    float best=-1,previous=0;
    for(int index=0;index<count;++index) {
        const auto* record=static_cast<unsigned char*>(records)+64*index;
        const float x=Real(point[0])-Real(Field(record,0x30));
        const float z=Real(point[2])-Real(Field(record,0x38));
        const Real along=Real(z)*Real(Field(record,0x14))+
                         Real(x)*Real(Field(record,0x10));
        const Real distance=Real(x)*Real(x)+Real(z)*Real(z);
        if((index==0&&along<Real(0)) ||
           (index>0&&along*Real(previous)<Real(0)&&(found<0||distance<Real(best)))) {
            found=index;
            best=Store(distance);
        }
        previous=Store(along);
    }
    return found;
}
template<class Real>Real TimeToClosest(float*c,const float*a,const float*b,const float*av,const float*bv){return Real(math::TimeToClosestApproach(a,b,av,bv,c));}
template<class Real>void ClampCentres(Nav&,void* records,int count) {
    for(int index=0;index<count;++index) {
        auto* record=static_cast<unsigned char*>(records)+64*index;
        unsigned flags;std::memcpy(&flags,record+0x28,4);
        if(!(flags&1u))continue;
        const float x=(Real(Field(record,0))+Real(Field(record,8)))*.5f;
        const float z=(Real(Field(record,4))+Real(Field(record,12)))*.5f;
        const float span=(Real(Field(record,0x24))-Real(Field(record,0x20)))*.5f;
        const float negative=-span;
        CopyWord(record+0x30,&x);CopyWord(record+0x38,&z);
        CopyWord(record+0x24,&span);CopyWord(record+0x20,&negative);
    }
}
template<class Real> void HolePunch(Nav& nav,void* cookies,int count,unsigned leadWord,unsigned scaleWord,const Self& self,std::span<const Object> objects) {
    if(count==0 || objects.empty())return;
    const auto Wide=[](float v)->Real{return Real(v);};
    const auto Narrow=[](Real v){volatile float r=static_cast<float>(v);return float(r);};
    const float* position=self.position.data();
    const int first = Closest<Real>(position, cookies, count);
    if (first < 0) {
        return;
    }
    unsigned char* const records = static_cast<unsigned char*>(cookies);
    const unsigned char* cookie = records + first * 0x40;
    const float* velocity=self.velocity.data();
    Vector4 facing{},extent{};
    std::copy_n(self.facing.data(),3,facing.at);
    std::copy_n(self.extent.data(),3,extent.at);
    const float speed=self.speed;

    float heading[2];
    CopyWord(&heading[0], &nav.field_bc);
    CopyWord(&heading[1], &nav.field_c4);
    NormalisePlanar<Real>(heading, heading);
    int best = count;
    const int kind = nav.field_7c;
    const bool chasing = kind == 2 || kind == 4;
    const bool trailing = nav.navigationMode == 1;
    const bool drag = self.drag;

    const float zero = 0.f;
    for (const auto& object : objects) {
        Matrix4 frame;
        std::copy_n(object.matrix.data(),16,frame.at);
        Vector4 spot;
        CopyWord(&spot.at[1], &frame.at[13]);
        CopyWord(&spot.at[2], &frame.at[14]);
        CopyWord(&spot.at[0], &frame.at[12]);

        const Real rise = Wide(spot.at[1]) - Field(cookie, 0x34);
        Real kept;
        if (rise > -5.f) {
            kept = 5.f < rise ? Wide(5.f)
                                                : rise;
        } else {
            kept = -5.f;
        }
        if (!(rise == kept)) {
            continue;
        }

        Vector4 spread{};
        std::copy_n(object.extent.data(),3,spread.at);
        const bool vehicle=object.hasVehicle && (object.driverClass==1 || object.driverClass==4);
        if (chasing && vehicle) {
            const float across =
                Narrow(Wide(frame.at[0]) * Field(cookie, 0x10) +
                       Wide(frame.at[2]) * Field(cookie, 0x14));
            if (std::fabs(across) >
                    .707f &&
                object.player) {
                ScaleAdd<Real>(
                    &frame.at[8], -6.0f, spot.at, spot.at);
                // Two `mov DWORD PTR, 0x3fe66666` (1.8f): as words.
                const unsigned widened = 0x3fe66666u;
                CopyWord(&spread.at[0], &widened);
                CopyWord(&spread.at[2], &widened);
            }
        }

        const Real rx = Wide(spot.at[0]) - position[0];
        const Real ry = Wide(spot.at[1]) - position[1];
        const Real rz = Wide(spot.at[2]) - position[2];
        Real side = Wide(frame.at[8]) * Field(cookie, 0x10) +
                           Wide(frame.at[10]) * Field(cookie, 0x14);
        if (side < zero) {
            side = -side;
        }
        Real front = Wide(frame.at[0]) * Field(cookie, 0x10) +
                            Wide(frame.at[2]) * Field(cookie, 0x14);
        if (front < zero) {
            front = -front;
        }
        const float lateral =
            Narrow(((front + 1.f) * spread.at[0] +
                    side * spread.at[2]) +
                   .5f);
        const float reach = Narrow((Wide(extent.at[2]) + extent.at[0]) +
                                   .5f);
        const float ahead =
            Narrow(rz * Field(cookie, 0x14) + rx * Field(cookie, 0x10));
        Real deep = (Wide(frame.at[10]) * facing.at[2] +
                            Wide(frame.at[9]) * facing.at[1]) +
                           Wide(frame.at[8]) * facing.at[0];
        if (deep < zero) {
            deep = -deep;
        }
        Real wide = (Wide(frame.at[1]) * facing.at[1] +
                            Wide(frame.at[2]) * facing.at[2]) +
                           Wide(frame.at[0]) * facing.at[0];
        if (wide < zero) {
            wide = -wide;
        }
        float depth =
            Narrow((deep * spread.at[2] + wide * spread.at[0]) + extent.at[0]);
        Real apart = (Wide(facing.at[2]) * rz +
                             Wide(facing.at[0]) * rx) +
                            Wide(facing.at[1]) * ry;
        if (apart < zero) {
            apart = -apart;
        }
        float offset = Narrow(apart);

        unsigned mode = 0;
        if (!trailing && !(speed < 20.f)) {
            if (Wide(ahead) - lateral <= reach) {
                mode = 2;
            }
        } else {
            if (Wide(ahead) + lateral < reach) {
                mode = 2;
            }
        }
        const Real total = Wide(reach) + lateral;
        const float span = Narrow(total);
        if (-total > ahead) {
            continue;
        }
        if (Wide(ahead) + lateral < zero && offset < depth) {
            continue;
        }

        Vector4 motion;
        std::copy_n(object.velocity.data(),3,motion.at);
        Real gap = Wide(ahead) - span;
        if (!(gap > zero)) {
            gap = zero;
        }
        Vector4 to;
        CopyWord(&to.at[0], &position[0]);
        CopyWord(&to.at[1], &position[1]);
        CopyWord(&to.at[2], &position[2]);
        const Real near = reach < gap ? Wide(reach) : gap;
        Vector4 from;
        CopyWord(&from.at[1], &spot.at[1]);
        CopyWord(&from.at[0], &spot.at[0]);
        CopyWord(&from.at[2], &spot.at[2]);
        to.at[0] = Narrow(near * Field(cookie, 0x10) + to.at[0]);
        to.at[2] = Narrow(near * Field(cookie, 0x14) + to.at[2]);
        const Real back = lateral < gap ? Wide(lateral) : gap;
        float crossed = 0.0f;
        from.at[0] = Narrow(Wide(from.at[0]) - back * Field(cookie, 0x10));
        from.at[2] = Narrow(Wide(from.at[2]) - back * Field(cookie, 0x14));
        float when = Narrow(TimeToClosest<Real>(
            &crossed, from.at, to.at, motion.at, velocity));

        bool timed = true;
        if (!(mode & 2)) {
            if (crossed <= zero) {
                Real limit = span;
                if (trailing) {
                    limit = Wide(span) + ((Wide(reach) + reach) +
                                          Wide(speed) * .5f);
                }
                if (Wide(ahead) > limit) {
                    continue;
                }
                if (trailing) {
                    if (Wide(depth) + 1.f < offset) {
                        continue;
                    }
                    timed = false;
                }
            } else if (trailing) {
                timed = false;
            }
        }
        if (timed && when >= 3.f) {
            continue;
        }

        const Real closing = Wide(motion.at[0]) * Field(cookie, 0x10) +
                                    Wide(motion.at[2]) * Field(cookie, 0x14);
        Vector4 probe;
        CopyWord(&probe.at[0], &spot.at[0]);
        CopyWord(&probe.at[2], &spot.at[2]);
        depth = Narrow(closing);
        const Real shift = closing * when - span;
        CopyWord(&probe.at[1], &spot.at[1]);
        probe.at[0] = Narrow(shift * Field(cookie, 0x10) + probe.at[0]);
        probe.at[2] = Narrow(shift * Field(cookie, 0x14) + probe.at[2]);
        const int next = Closest<Real>(probe.at, cookies, count);
        if (next <= -1) {
            continue;
        }
        const unsigned char* target = records + next * 0x40;
        Vector4 left;
        Scale<Real>(&frame.at[0], spread.at[0],
                                                  left.at);
        Vector4 right;
        Scale<Real>(&frame.at[8], spread.at[2],
                                                  right.at);
        const float lowX = Narrow(Wide(right.at[0]) - left.at[0]);
        const float lowZ = Narrow(Wide(right.at[2]) - left.at[2]);
        const float highX = Narrow(Wide(left.at[0]) + right.at[0]);
        const float highZ = Narrow(Wide(left.at[2]) + right.at[2]);
        offset = Narrow(Wide(motion.at[0]) * Field(target, 0x14) -
                        Wide(motion.at[2]) * Field(target, 0x10));
        if (next < best && ahead > span) {
            best = next;
            CopyWord(&nav.unk_64, &depth);
        }

        when = Narrow(Clamp(when, 0.0f,
                                                                 1.0f));
        Vector4 aim;
        CopyWord(&aim.at[0], &probe.at[0]);
        CopyWord(&aim.at[2], &probe.at[2]);
        const Real drift = Wide(offset) * when;
        offset = Narrow(drift);
        CopyWord(&aim.at[1], &spot.at[1]);
        aim.at[0] = Narrow(drift * Field(target, 0x14) *
                               .8f +
                           aim.at[0]);
        aim.at[2] = Narrow(Wide(aim.at[2]) - Wide(offset) *
                                                 Field(target, 0x10) *
                                                 .8f);
        const float aimX = Narrow(Wide(aim.at[0]) - Field(target, 0x30));
        const float aimZ = Narrow(Wide(aim.at[2]) - Field(target, 0x38));
        const Real hereX = Wide(position[0]) - Field(target, 0x30);
        const Real hereZ = Wide(position[2]) - Field(target, 0x38);
        const Real aimAlong = Wide(aimZ) * Field(target, 0x14) +
                                     Wide(aimX) * Field(target, 0x10);
        const Real hereAlong =
            hereZ * Field(target, 0x14) + hereX * Field(target, 0x10);
        const float ramp = Narrow(Ramp<Real>(
            Narrow(aimAlong - hereAlong), -6.0f, 6.0f));
        const float aimAcross = Narrow(Wide(aimX) * Field(target, 0x14) -
                                       Wide(aimZ) * Field(target, 0x10));
        const float widest = Maximum(
            Narrow(std::fabs(Wide(lowX) * Field(target, 0x14) -
                                   Wide(lowZ) * Field(target, 0x10))),
            Narrow(std::fabs(Wide(highX) * Field(target, 0x14) -
                                   Wide(highZ) * Field(target, 0x10))));
        const Real half =
            Wide(widest) + Wide(offset) * .19999999f * ramp;
        const Real turn = Wide(heading[0]) * Field(target, 0x14) -
                                 Wide(heading[1]) * Field(target, 0x10);
        // Native inputs remain raw through all earlier callbacks.
        const volatile unsigned scaleCapture = scaleWord;
        const volatile unsigned leadCapture = leadWord;
        const Real centre =
            (turn + turn) + ((((Wide(ramp) * when) * __builtin_bit_cast(float, scaleCapture)) *
                              .2f) +
                             __builtin_bit_cast(float, leadCapture));
        const float pick =
            drag != 0 ? .8f : 1.f;
        depth = Narrow(Wide(pick) * ramp);
        const Real outer =
            (Wide(aimAcross) - half) - Field(target, 0x20);
        const Real margin = Wide(depth) + nav.field_88;
        depth = Narrow(margin);
        const Real inner =
            (Wide(Field(target, 0x24)) - aimAcross) - half;
        const bool inner_clear = inner > margin;
        const bool outer_clear = outer > margin;
        unsigned char push_far = centre < aimAcross ? 1 : 0;
        if (outer_clear != inner_clear) {
            push_far = outer_clear;
        }
        depth = Narrow(half + depth);

        for (int j = next; j < count; ++j) {
            unsigned char* each = records + j * 0x40;
            std::array<unsigned,16> words;
            std::memcpy(words.data(),each,sizeof(words));
            const unsigned char cut=CutCookie<Real>(words,aim.at,ReadWord(depth),
                                                    push_far,mode,nav.navigationMode);
            std::memcpy(each,words.data(),sizeof(words));
            if (cut == 0 && j == next) {
                break;
            }
            const Real past =
                ((Wide(probe.at[1]) - Field(each, 0x34)) * Field(each, 0x14) +
                 (Wide(probe.at[0]) - Field(each, 0x30)) * Field(each, 0x10)) +
                (Wide(span) + span);
            if (past < zero) {
                break;
            }
        }
    }
    ClampCentres<Real>(nav,cookies,count);
}

// 777110..777644, after the temporary cookies have been punched.
template<class Real>void VisibilityCone(Nav& nav,const float* point,
    std::span<const world::NavCookie> visible,const Self* self) {
    const int count=static_cast<int>(visible.size());
    if(count==0)return;
    int n=0;
        const int first=n;int lastVisible=n,occluding=n,leftIndex=n,rightIndex=n;
        float leftLimit[2]{},rightLimit[2]{};const float* occluder=nullptr;bool leftOcclusion=false;
        nav.trailMinimum[0]=nav.trailMinimum[1]=std::numeric_limits<float>::max();
        nav.trailMaximum[0]=nav.trailMaximum[1]=-std::numeric_limits<float>::max();
        for(;;) {
            const world::NavCookie empty{};
            const auto& record=n<count?visible[n]:empty;
            const float toLeft[]{Store(Real(Float(record.words[0]))-Real(point[0])),
                                 Store(Real(Float(record.words[1]))-Real(point[2]))};
            const float toRight[]{Store(Real(Float(record.words[2]))-Real(point[0])),
                                  Store(Real(Float(record.words[3]))-Real(point[2]))};
            if(n<count)for(unsigned i=0;i<2;++i) {
                nav.trailMinimum[i]=std::min({nav.trailMinimum[i],Float(record.words[i]),Float(record.words[2+i])});
                nav.trailMaximum[i]=std::max({nav.trailMaximum[i],Float(record.words[i]),Float(record.words[2+i])});
            }
            if(n==first) {std::copy_n(toLeft,2,leftLimit);std::copy_n(toRight,2,rightLimit);}
            else {
                const float centreX=Store(Real(n==count?nav.position[0]:Float(record.words[12]))-Real(point[0]));
                const Real centreZ=Real(n==count?nav.position[2]:Float(record.words[14]))-Real(point[2]);
                if(n<count) {
                    if(Real(toLeft[1])*Real(leftLimit[0])-Real(leftLimit[1])*Real(toLeft[0])<Real(0)) {
                        std::copy_n(toLeft,2,leftLimit);leftIndex=n;
                    }
                    if(Real(toRight[1])*Real(rightLimit[0])-Real(rightLimit[1])*Real(toRight[0])>Real(0)) {
                        std::copy_n(toRight,2,rightLimit);rightIndex=n;
                    }
                }
                if(Real(leftLimit[1])*Real(centreX)-centreZ*Real(leftLimit[0])<Real(0)) {
                    occluding=leftIndex;occluder=leftLimit;leftOcclusion=true;
                } else if(Real(rightLimit[1])*Real(centreX)-centreZ*Real(rightLimit[0])>Real(0)) {
                    occluding=rightIndex;occluder=rightLimit;leftOcclusion=false;
                } else lastVisible=n;
            }
            if(Real(rightLimit[1])*Real(leftLimit[0])-Real(leftLimit[1])*Real(rightLimit[0])>Real(0))break;
            if(++n>count)break;
        }
        if(lastVisible<count&&occluder) {
            const auto& apex=visible[occluding];
            nav.occlusionApex[0]=Store(Real(occluder[0])+Real(point[0]));
            nav.occlusionApex[1]=Store((Real(Float(apex.words[13]))-Real(point[1]))+Real(point[1]));
            nav.occlusionApex[2]=Store(Real(occluder[1])+Real(point[2]));
            const unsigned flags=apex.words[10];
            const int side=leftOcclusion?-1:1;
            nav.occlusionSide[0]=(flags&1u)?0:side;
            nav.occlusionSide[1]=(flags&1u)?side:0;
            nav.field_60=nav.occlusionSide[1]&&(flags&2u)?1:0;
            const float width=Store(std::fabs(Real(Float(apex.words[9]))-Real(Float(apex.words[8]))));
            const float fromCar[]{Store(Real(nav.occlusionApex[0])-Real(point[0])),
                                  Store(Real(nav.occlusionApex[2])-Real(point[2]))};
            const float fromNav[]{Store(Real(nav.occlusionApex[0])-Real(nav.position[0])),
                                  Store(Real(nav.occlusionApex[2])-Real(nav.position[2]))};
            float toCar[2],toNav[2];math::NormalisePlanar(toCar,fromCar);math::NormalisePlanar(toNav,fromNav);
            const Real distance=nfs::SquareRoot(Real(fromCar[0])*Real(fromCar[0])+Real(fromCar[1])*Real(fromCar[1]));
            const float desiredX=Store(Real(Store(Real(toNav[0])*distance))+Real(nav.occlusionApex[0]));
            const float desiredZ=Store(Real(nav.occlusionApex[2])+Real(Store(Real(toNav[1])*distance)));
            const float bisector[]{Store(Real(toCar[0])+Real(toNav[0])),Store(Real(toCar[1])+Real(toNav[1]))};
            float across[2];math::NormalisePlanar(across,bisector);
            const Real projected=(Real(desiredZ)-Real(nav.occlusionApex[2]))*Real(across[1])+
                                 (Real(desiredX)-Real(nav.occlusionApex[0]))*Real(across[0]);
            float projection=projected<Real(width)?Store(projected):width;
            if(nav.occlusionSide[1]&&self) {
                const auto& velocity=self->velocity;
                const Real trailing=Real(toCar[0])*Real(velocity[0])+Real(toCar[1])*Real(velocity[2]);
                const Real ratio=math::InverseLerp_401ae0(Store(trailing-Real(Float(nav.unk_64))),0,Store(trailing+trailing));
                const Real scaled=(ratio+ratio)*Real(projection);
                projection=Store(scaled);
                if(!(scaled<Real(width)))projection=width;
            }
            nav.occludedPosition[0]=Store(Real(across[0])*Real(projection)+Real(nav.occlusionApex[0]));
            nav.occludedPosition[1]=nav.occlusionApex[1];
            nav.occludedPosition[2]=Store(Real(across[1])*Real(projection)+Real(nav.occlusionApex[2]));
        }
        if(!nav.occlusionSide[1]) {nav.unk_64=0;nav.field_60=0;}
}

}
