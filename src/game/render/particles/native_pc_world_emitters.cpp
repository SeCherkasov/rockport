#include "game/render/particles/native_pc_world_emitters.h"

#include "game/attrib/images/native_attribute_image.h"
#include "game/render/resources/native_track_archive.h"
#include "game/file/archives/resource_bundle.h"
#include "game/math/calculation.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/random.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/transforms/transform.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/vectors/vector_operations.h"
#include "game/math/scalar/sine.h"

#include "game/math/vectors/vector_arithmetic.h"
#include <algorithm>
#include <bit>
#include <span>
#include <utility>
#include <cmath>
#include <cstring>

namespace nfs::math {
void hermite_basis(float*,const float*,float,float,float,float);
}

namespace nfs::render {
namespace {
using Bytes=std::span<const std::uint8_t>;
unsigned Word(Bytes bytes,std::size_t p) {
    return unsigned(bytes[p]) | (unsigned(bytes[p+1])<<8) |
        (unsigned(bytes[p+2])<<16) | (unsigned(bytes[p+3])<<24);
}
unsigned Half(Bytes bytes,std::size_t p) {
    return unsigned(bytes[p]) | (unsigned(bytes[p+1])<<8);
}
bool Fail(std::string& error,const char* message) { error=message;return false; }
float Scalar(const NativePcWorldEmitters::Emitter& emitter,unsigned at) {
    return std::bit_cast<float>(Word(emitter.data,at));
}
unsigned DataWord(const NativePcWorldEmitters::Emitter& emitter,unsigned at) {
    return Word(emitter.data,at);
}
// 503AF0/4FE5E0: each owner retains its two cubic coefficient matrices.
void CalculateCurves(NativePcWorldEmitters::Emitter& emitter) {
    float colours[16],lanes[16]{};
    constexpr unsigned offsets[]{0xac,0xe4,0xb0,0xb4};
    for(unsigned row=0;row<4;++row) {
        const auto packed=DataWord(emitter,offsets[row]);
        for(unsigned lane=0;lane<4;++lane)
            colours[row*4+lane]=float((packed>>(24-lane*8))&255u)*0.003921569f;
        lanes[row*4]=Scalar(emitter,0x40+row*4)*0.5f;
        lanes[row*4+1]=Scalar(emitter,0x20+row*4)*182.04445f;
    }
    const float x=Scalar(emitter,0x50)*0.33333334f,
        y=Scalar(emitter,0x54)*0.33333334f,
        z=Scalar(emitter,0x58)*0.33333334f,
        w=Scalar(emitter,0x5c)*0.33333334f;
    math::hermite_basis(emitter.colourCurve.data(),colours,x,y,z,w);
    math::hermite_basis(emitter.sizeCurve.data(),lanes,x,y,z,w);
}
template<class Real> Real Random(float scale,std::uint32_t& seed) {
    return Real(math::RandomScaledFrom_45d9e0(scale,&seed));
}
int Integer(double value) {return math::IntegerConversion::ToInt32(value);}
template<class Real> unsigned Colour(float value) {
    const float scaled=float(Real(value)*255.0f);
    return unsigned(std::clamp(Integer(scaled),0,255));
}
template<class Real> void Sample(NativePcWorldEmitters::Emitter& emitter,
        NativePcWorldEmitters::Particle& particle,bool initial) {
    float powers[4]{0,0,0,1};
    if(!initial) {
        const Real t=Real(1)-Real(particle.life)/(Real(Scalar(emitter,0xbc))*1024.0f);
        const Real t2=t*t;
        powers[0]=float(t2*t);powers[1]=float(t2);powers[2]=float(t);
    }
    float size[4],colour[4];
    math::TransformFourVector(powers,emitter.sizeCurve.data(),size);
    math::TransformFourVector(powers,emitter.colourCurve.data(),colour);
    particle.size=size[0];
    if(initial) {
        const auto step=unsigned(Integer(size[1]));
        particle.spin=std::uint16_t((particle.spin&1)?particle.spin-step:particle.spin+step);
    } else {
        const auto spinBase=Integer(Real(particle.initialSpin)*0.003921569f*65535.0f);
        const auto jitter=Integer(Real(particle.spinJitter)*0.003921569f*size[1]+size[1]);
        particle.spin=std::uint16_t((spinBase&1)?spinBase-jitter:spinBase+jitter);
    }
    const auto r=Colour<Real>(colour[0]),g=Colour<Real>(colour[1]),
        b=Colour<Real>(colour[2]),a=Colour<Real>(colour[3]);
    particle.colour=(a<<24)|(r<<16)|(g<<8)|b;
}
// 4FEBC0 for the non-overlapping UV words owned by a native particle.
template<class Real> void SelectUv(NativePcWorldEmitters::Particle& particle,int columns,int cell) {
    if(!columns) return;
    constexpr float unit=0.000015259022f;
    const Real high=Real(particle.uvFirst>>16)*unit;
    const float low=float(Real(particle.uvFirst&65535u)*unit);
    const float step=float((Real(particle.uvLast>>16)*unit-high)/Real(columns));
    const auto pack=[&](int col,int row) {
        const auto u=unsigned(Integer((Real(col)*step+high)*65535.0f));
        const auto v=unsigned(Integer((Real(row)*step+low)*65535.0f));
        return (u<<16)|v;
    };
    const int column=cell%columns,row=cell/columns;
    particle.uvFirst=pack(column,row);particle.uvLast=pack(column+1,row+1);
}
template<class Real> void Spawn(NativePcWorldEmitters::Emitter& emitter,
        const std::array<float,16>& transform,const std::array<float,3>& inheritedVelocity,
        float seconds,float intensity,unsigned& population) {
    if(!(intensity>0) || intensity>emitter.high || intensity<emitter.low) return;
    auto& seed=emitter.seed;
    const auto field=[&](unsigned at){return Scalar(emitter,at);};
    const float lifeSpread=float(Real(field(0xe8))*field(0xbc));
    const float lifeBase=float(Real(field(0xbc))-lifeSpread);
    const float speedSpread=float(Real(field(0x100))*field(0xf0));
    const float speedBase=float(Real(field(0xf0))-speedSpread);
    const Real burst=Real(intensity)*field(0xc4),rate=burst-Real(field(0xc0))*burst;
    const bool spreads=field(0xb8)!=0 || field(0xcc)!=0;
    const Real wanted=rate*((!spreads && emitter.forced)?lifeBase:seconds);
    int count=Integer(wanted);
    if(!count) {
        const Real carried=wanted+emitter.fraction;
        emitter.fraction=float(carried);
        if(carried>1) {emitter.fraction=float(carried-1);count=1;}
    }
    const Real turnWide=Real(field(0xa4))*182.04445f;
    const float turnRange=float(turnWide),turnBase=float(turnWide*-0.5f);
    const float halfBox[]{float(Real(field(0x60))*0.5f),
        float(Real(field(0x64))*0.5f),float(Real(field(0x68))*0.5f)};
    while(count-->0) {
        NativePcWorldEmitters::Particle particle;
        const float speed=float(Random<Real>(speedSpread,seed)+speedBase);
        if(speedBase>0 || speedBase<0) {
            if(DataWord(emitter,0x10c)) {
                // GetDiscVelocity4FE930: one tilt and one azimuth draw.
                const float spread=field(0xf8);
                const float tilt=float(Random<Real>(spread,seed)-Real(spread)*.5f);
                const Real heading=Random<Real>(360.f,seed)-180.f;
                const int azimuth=Integer(heading*65536.f)/360;
                const int elevation=Integer(Real(tilt)*65536.f)/360;
                float direction[4]{float(math::CosineOfPackedAngle(unsigned(azimuth))),
                    float(math::SineOfPackedAngle(static_cast<unsigned short>(azimuth))),0,0};
                float turn[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
                math::eRotateY(turn,turn,unsigned(elevation));
                math::eMulVector(direction,turn,direction);
                math::eMulVector(direction,transform.data(),direction);
                for(unsigned c=0;c<3;++c)particle.velocity[c]=float(Real(direction[c])*speed);
            } else {
                // 4FEA70: the PC cone rotates the emitter's third axis by three
                // independently sampled packed angles, X then Y then Z.
                const float spread=field(0xf8),half=float(Real(spread)*0.5f);
                const float first=float(Random<Real>(spread,seed)-half),
                    second=float(Random<Real>(spread,seed)-half),
                    third=float(Random<Real>(spread,seed)-half);
                const auto units=[](float degrees) {return unsigned(Integer(Real(degrees)*65536.0f)/360);};
                float rotation[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
                math::eRotateX(rotation,rotation,units(first));
                math::eRotateY(rotation,rotation,units(second));
                math::eRotateZ(rotation,rotation,units(third));
                float direction[4];
                math::eMulVector(direction,rotation,transform.data()+8);
                for(unsigned c=0;c<3;++c) particle.velocity[c]=float(Real(direction[c])*speed);
            }
        } else if(emitter.data[0x114]) {
            // 509F97..50A067: the boxed branch draws Z/Y/X, spills five
            // random values to F32, then adds the authored world centres.
            const float r38=float(Random<Real>(field(0x38),seed));
            const float r34=float(Random<Real>(field(0x34),seed));
            const float r30=float(Random<Real>(field(0x30),seed));
            const float r18=float(Random<Real>(field(0x18),seed));
            const float r14=float(Random<Real>(field(0x14),seed));
            const Real r10=Random<Real>(field(0x10),seed);
            particle.velocity={float(Real(r30)+field(0)),float(Real(r34)+field(4)),float(Real(r38)+field(8))};
            particle.acceleration={float(r10+field(0x70)),float(Real(r14)+field(0x74)),float(Real(r18)+field(0x78))};
        } else {
            // 50A073..50A1E4: authored velocity box in the three emitter axes.
            for(int axis=2;axis>=0;--axis) {
                const Real r=Random<Real>(field(0x30+axis*4),seed);
                const Real along=(r+r)+(Real(field(axis*4))-field(0x30+axis*4));
                for(unsigned c=0;c<3;++c) {
                    const Real product=along*transform[axis*4+c];
                    if(axis==2) particle.velocity[c]=float(product);
                    else if(c==0) particle.velocity[c]=float(product+particle.velocity[c]);
                    else particle.velocity[c]=float(Real(float(product))+particle.velocity[c]);
                }
            }
            for(unsigned c=0;c<3;++c) {
                const Real r=Random<Real>(field(0x10+c*4),seed);
                particle.acceleration[c]=float((r+r)+(Real(field(0x70+c*4))-field(0x10+c*4)));
            }
        }
        float place[4];
        for(unsigned c=0;c<3;++c)
            place[c]=float((Random<Real>(field(0x60+c*4),seed)-halfBox[c])+field(0x80+c*4));
        place[3]=1;
        math::eMulVector(place,transform.data(),place);
        std::copy_n(place,3,particle.position.data());
        float life=float(Random<Real>(lifeSpread,seed)+lifeBase);
        const float turn=float(Random<Real>(turnRange,seed)+turnBase);
        // 50A331 adds the scaled source velocity after sampling the particle.
        const float pushSpread=float(Real(field(0x104))*field(0xec));
        const float pushBase=float(Real(field(0xec))-pushSpread);
        if(pushBase!=0) {
            const Real push=Random<Real>(pushSpread,seed)+pushBase;
            if(!DataWord(emitter,0xe0))
                math::MultiplyAdd3IntoFirst(particle.velocity.data(),particle.velocity.data(),
                    inheritedVelocity.data(),push>0?std::min(float(push),1.f):0.f);
        }
        const auto angle=unsigned(Integer(turn))&0xfffeu;
        particle.initialSpin=std::uint8_t(Integer(Real(int(angle))*0.000015259022f*255.0f));
        particle.spin=std::uint16_t(angle|(DataWord(emitter,0xfc)?seed&1u:0u));
        if(life>60) life=60;
        if(population>=0x400) continue;
        particle.life=std::uint16_t(Integer(Real(life)*1024.0f));
        const Real fade=Random<Real>(field(0xdc),seed);
        const float level=fade>0 ? std::min(float(fade),1.0f):0;
        particle.spinJitter=std::uint8_t(Integer(Real(level)*255.0f));
        const auto frames=int(DataWord(emitter,0x90));
        if(frames) {
            const float cells=float(Real(frames*frames)-1);
            const Real pick=emitter.data[0x95]?Real(math::RandomScaled(cells)):Real(0);
            particle.uvFrame=std::uint16_t(Integer(pick/cells*65535.0f));
            SelectUv<Real>(particle,frames,Integer(pick));
        }
        Sample<Real>(emitter,particle,true);
        emitter.particles.push_back(particle);++population;
    }
}
template<class Real> void Update(NativePcWorldEmitters::Emitter& emitter,float seconds) {
    const int ticks=Integer(Real(seconds)*1024.0f);
    const float drag=Scalar(emitter,0xa8),gravity=Scalar(emitter,0x108);
    const int frames=int(DataWord(emitter,0x90));
    std::erase_if(emitter.particles,[&](auto& particle) {
        if(int(particle.life)<=ticks) return true;
        if(frames) {
            const Real cells=Real(unsigned(frames)*unsigned(frames));
            const float last=float(cells-1);
            const int advance=Integer(Real(emitter.data[0x94])*seconds/cells*65535.0f);
            unsigned frame=particle.uvFrame+advance;
            if(frame+advance>0xffffu) frame-=0xffffu;
            frame&=0xffffu;
            particle.uvFirst=0;particle.uvLast=0xffffffffu;
            SelectUv<Real>(particle,frames,Integer(Real(int(frame))*0.000015259022f*last));
            particle.uvFrame=std::uint16_t(frame);
        }
        if(drag>0) {
            const auto& v=particle.velocity;
            const Real speed=std::sqrt((Real(v[0])*v[0]+Real(v[2])*v[2])+Real(v[1])*v[1]);
            const Real loss=-(speed*drag*seconds);
            const float factor=loss<-1?-1:float(loss);
            for(auto& value:particle.velocity) value=float(Real(value)+Real(value)*factor);
        }
        if(gravity<0 || gravity>0) particle.velocity[2]=float(particle.velocity[2]-Real(gravity)*seconds);
        else for(unsigned c=0;c<3;++c)
            particle.velocity[c]=float(Real(particle.velocity[c])+Real(particle.acceleration[c])*seconds);
        for(unsigned c=0;c<3;++c)
            particle.position[c]=float(Real(particle.position[c])+Real(particle.velocity[c])*seconds);
        particle.life-=std::uint16_t(ticks);
        Sample<Real>(emitter,particle,false);
        return !emitter.data[0x111] && (particle.colour>>24)<=unsigned(int(std::int8_t(emitter.data[0x110])));
    });
}
// 4FF190: original delay/emitting/rest state machine, including the signed
// leftover forwarded by 50AF90. World groups are already enabled by 50CC60.
template<class Real> bool AdvanceTimer(NativePcWorldEmitters::Emitter& emitter,
        float seconds,float& leftover,std::uint32_t& seed) {
    auto& timer=emitter.timer;
    leftover=0;
    float delay=Scalar(emitter,0xf4);
    if(emitter.data[0x113]) delay=float(math::RandomScaled(delay));
    const float a=Scalar(emitter,0xb8),as=Scalar(emitter,0xcc),
        b=Scalar(emitter,0xd8),bs=Scalar(emitter,0xd0);
    const bool halved=emitter.data[0x112]!=0 || emitter.forced;
    const auto nonzero=[](float value) {return value>0 || value<0;};
    bool hasA=nonzero(a)||nonzero(as);
    const bool hasB=nonzero(b)||nonzero(bs);
    if(!hasB && hasA && !halved) hasA=false;
    switch(timer.state) {
    case 1:
        if(nonzero(delay)) {timer.state=2;timer.remaining=float(Real(delay)-seconds);return false;}
        if(hasA) {
            timer.state=3;
            const Real raised=Random<Real>(as,seed)+a-seconds;
            timer.remaining=float(raised);
            if(raised<0) timer.remaining=0;
            return true;
        }
        timer.state=5;timer.remaining=0;return true;
    case 2: {
        const Real left=Real(timer.remaining)-seconds;
        timer.remaining=float(left);
        if(!(left<=0)) return false;
        leftover=timer.remaining;
        timer.state=hasA?3:5;
        timer.remaining=hasA?float(Random<Real>(as,seed)+a+timer.remaining):0;
        return true;
    }
    case 3: {
        const Real left=Real(timer.remaining)-seconds;
        timer.remaining=float(left);
        if(!(left<=0)) return true;
        leftover=float(left+seconds);
        timer.state=halved?6:4;
        timer.remaining=halved?0:float(Random<Real>(bs,seed)+b+timer.remaining);
        return true;
    }
    case 4: {
        const Real left=Real(timer.remaining)-seconds;
        timer.remaining=float(left);
        if(!(left<=0)) return false;
        leftover=timer.remaining;timer.state=3;
        timer.remaining=float(Random<Real>(as,seed)+a+timer.remaining);
        return true;
    }
    case 5:return true;
    default:return false;
    }
}
}

bool NativePcWorldEmitters::BuildGroup(const attrib::NativeAttributeImage& image,unsigned key,Group& group,std::string& error) {
    const auto* collection=image.Find(0xaba86e60u,key);
    // CreateGroupFromKey returns null for an absent collection.
    if(!collection) return true;
    const auto base=collection->base;
    if(!image.Range(base,0x88)) return Fail(error,"truncated PC emitter-group data");
    const auto refs=image.Word(base)>>16,pairs=image.Word(base+0x50)>>16;
    if(!refs) return true; // CreateEmitters refuses an empty array.
    if((image.Word(base+4)&0xffffu)!=12 ||
       !image.Range(base+8,std::size_t(refs)*12))
        return Fail(error,"invalid PC emitter reference array");
    const bool paired=refs==pairs;
    if(paired && ((image.Word(base+0x54)&0xffffu)!=8 ||
       !image.Range(base+0x58,std::size_t(pairs)*8)))
        return Fail(error,"invalid PC emitter range array");
    group.key=collection->key;
    for(unsigned n=0;n<refs;++n) {
        const auto ref=base+8+std::size_t(n)*12;
        const auto* data=image.Find(image.Word(ref),image.Word(ref+4));
        if(!data) continue; // CollectionRef::Resolve may refuse a ref.
        Emitter emitter;
        emitter.owner=data->owner;emitter.key=data->key;
        if(!image.Range(data->base,emitter.data.size()))
            return Fail(error,"truncated PC emitterdata record");
        std::copy_n(image.bytes.data()+data->base,emitter.data.size(),emitter.data.begin());
        // Axis expansion remains unsupported. Boxed velocity uses the
        // original 509F97 branch above, including its RNG order.
        if(DataWord(emitter,0xc8))
            return Fail(error,"unsupported PC world-emitter geometry mode");
        CalculateCurves(emitter);
        emitter.seed=unsigned(math::IntegerConversion::ToInt32(
            math::RandomScaledFrom_45d9e0(2147483648.0f,&initializeSeed_)));
        if(paired) {
            emitter.low=std::bit_cast<float>(image.Word(base+0x58+n*8));
            emitter.high=std::bit_cast<float>(image.Word(base+0x5c+n*8));
            // 50C3A6..50C3BE leaves unordered endpoints untouched.
            if(emitter.low>=emitter.high) { emitter.low=0;emitter.high=1; }
        }
        group.emitters.push_back(std::move(emitter));
    }
    return true;
}

bool NativePcWorldEmitters::Load(const std::filesystem::path& path,
        const attrib::NativeAttributeImage& image,std::string& error) {
    file::ResourceBundle bundle;
    if(!bundle.Read(path,error)) return false;
    std::vector<Group> groups;
    if(!bundle.Visit([&](unsigned kind,Bytes bytes) {
        if(kind!=0x0003bc00u) return true;
        // bChunk alignment bytes are explicit 11111111 words in the archive.
        // Consume those bytes, independently of this host vector's address.
        while(bytes.size()>=4 && Word(bytes,0)==0x11111111u) bytes=bytes.subspan(4);
        if(bytes.size()<16) return Fail(error,"truncated PC world-emitter library");
        const unsigned count=Word(bytes,8);
        std::size_t at=16;
        for(unsigned index=0;index<count;++index) {
            if(at>bytes.size() || bytes.size()-at<0x50)
                return Fail(error,"truncated PC world-emitter record");
            const unsigned tag=Half(bytes,at+8),triggers=Half(bytes,at+10);
            if(triggers>(bytes.size()-at-0x50)/0x30)
                return Fail(error,"truncated PC world-emitter triggers");
            const auto record=bytes.subspan(at,0x50);
            at+=0x50+std::size_t(triggers)*0x30;
            // 50CC60 admits these records immediately. Trigger-driven and
            // distance-admitted records belong to different update paths.
            if(tag!=0x0a28u || triggers) continue;
            Group group;
            for(unsigned n=0;n<16;++n)group.transform[n]=std::bit_cast<float>(Word(record,0x10+n*4));
            if(!BuildGroup(image,Word(record,0),group,error))return false;
            if(!group.key)continue;
            groups.push_back(std::move(group));
        }
        return true;
    },error)) return false;
    worldRanges_.clear();
    groups_=std::move(groups);
    return true;
}

bool NativePcWorldEmitters::UpdateWorld(const attrib::NativeAttributeImage& image,
        std::span<const NativeWorldEffectPlacement> placements,const std::array<float,3>& eye,
        const std::array<float,3>& forward,std::string& error) {
    // 50CFF0 and 504000 select resident effects by distance and view direction.
    // 50CC60 activates the special untriggered kind immediately on load.
    const auto matches=[](const Group& group,const NativeWorldEffectPlacement& item) {
        return group.worldPlacement && group.section==item.section && group.recordOffset==item.offset;
    };
    std::erase_if(groups_,[&](const Group& group){
        return group.worldPlacement && std::none_of(placements.begin(),placements.end(),
            [&](const auto& item){return matches(group,item);});
    });
    for(const auto& item:placements) {
        if(!item.kind || (item.kind==0xa28 && item.triggered))continue;
        bool active=item.kind==0xa28;
        if(!active) {
            auto range=worldRanges_.find(item.key);
            if(range==worldRanges_.end()) {
                const auto* collection=image.Find(0xaba86e60u,item.key);
                float reach=0;
                if(collection) {
                    if(!image.Range(collection->base,0x88))return Fail(error,"truncated world-effect range");
                    reach=std::bit_cast<float>(image.Word(collection->base+0x84))+20.f;
                }
                range=worldRanges_.emplace(item.key,reach).first;
            }
            const float reach=range->second;
            const auto* point=item.transform.data()+12;
            const auto distance=math::Distance3(point,eye.data());
            if(distance>0 && distance<reach) {
                active=math::WithPrecision([&]<class Real>() {
                    const float inverse=float(Real(1)/Real(distance));
                    const float x=float((Real(point[0])-eye[0])*inverse);
                    const Real y=(Real(point[1])-eye[1])*inverse;
                    const float z=float(Real(point[2])-eye[2]);
                    return (Real(x)*forward[0]+y*forward[1])+Real(z)*inverse*forward[2]>0.55f;
                });
            }
        }
        auto held=std::find_if(groups_.begin(),groups_.end(),[&](const Group& group){return matches(group,item);});
        if(!active) {
            if(held!=groups_.end())groups_.erase(held);
        } else if(held==groups_.end()) {
            Group group;
            group.worldPlacement=true;
            group.section=item.section;
            group.recordOffset=item.offset;
            group.creationFlags=item.kind==0xa28?0x08020000u:0x08000000u;
            group.transform=item.transform;
            if(!BuildGroup(image,item.key,group,error))return false;
            if(group.key)groups_.push_back(std::move(group));
        }
    }
    return true;
}

bool NativePcWorldEmitters::AddOneShot(const attrib::NativeAttributeImage& image,unsigned key,
        const float transform[16],float intensity,std::string& error) {
    Group group;group.transient=true;group.intensity=intensity;group.creationFlags=0x22400000u; // Smackable subject, null context (786C40).
    std::copy_n(transform,16,group.transform.begin());
    if(!BuildGroup(image,key,group,error))return false;
    for(auto& emitter:group.emitters)emitter.forced=true; // MakeOneShot503B60(1).
    if(!group.emitters.empty())groups_.push_back(std::move(group));
    return true;
}

void NativePcWorldEmitters::RemoveEffects(unsigned mask) {
    std::erase_if(groups_,[&](const Group& group){return (group.creationFlags&mask)!=0;});
}
void NativePcWorldEmitters::StopNamed(std::uintptr_t source,unsigned target) {
    for(auto& group:groups_)if(group.source==source && group.target==target) {
        group.source=0;group.target=0;group.transient=true;group.enabled=false;
        for(auto& emitter:group.emitters)emitter.timer.state=6;
    }
}

bool NativePcWorldEmitters::SetNamed(const attrib::NativeAttributeImage& image,
        std::uintptr_t source,unsigned target,unsigned key,const float transform[16],
        float intensity,const std::array<float,3>& velocity,std::string& error) {
    auto found=std::find_if(groups_.begin(),groups_.end(),[&](const Group& group){
        return group.source==source && group.target==target;
    });
    if(found!=groups_.end() && found->key!=key) {
        StopNamed(source,target);
        found=groups_.end();
    }
    if(found==groups_.end()) {
        Group group;group.source=source;group.target=target;
        group.creationFlags=0x22800000u; // WorldEffectConnection786B8F.
        if(!BuildGroup(image,key,group,error))return false;
        if(!group.key)return true;
        groups_.push_back(std::move(group));
        found=std::prev(groups_.end());
    }
    found->inheritedVelocity=velocity;found->intensity=intensity;found->enabled=intensity>0;
    std::copy_n(transform,16,found->transform.begin());
    return true;
}

bool NativePcWorldEmitters::SetVehicle(const attrib::NativeAttributeImage& image,
        std::uintptr_t source,unsigned target,unsigned key,const float transform[16],
        const std::array<float,3>& velocity,bool enabled,const std::array<float,3>& eye,
        const std::array<float,3>& forward,std::string& error) {
    constexpr unsigned flags=0x10800000u; // VehicleEmitterEffect744A50.
    auto found=std::find_if(groups_.begin(),groups_.end(),[&](const Group& group){
        return group.creationFlags==flags&&group.source==source&&group.target==target;
    });
    // DisableEmission keeps the current group and lets its particles drain.
    if(!enabled){if(found!=groups_.end())found->enabled=false;return true;}
    if(found!=groups_.end()&&found->key!=key){groups_.erase(found);found=groups_.end();}
    if(!key)return true;
    if(found==groups_.end()){
        Group group;group.source=source;group.target=target;group.creationFlags=flags;
        if(!BuildGroup(image,key,group,error))return false;
        if(!group.key){group.key=key;group.missingCollection=true;group.enabled=false;}
        groups_.push_back(std::move(group));found=std::prev(groups_.end());
    }
    // 744A50 retains heldKey even when its CollectionRef cannot resolve.
    if(found->missingCollection)return true;
    found->enabled=true;found->intensity=1;found->inheritedVelocity=velocity;
    for(auto& emitter:found->emitters)if(emitter.data[0x112])emitter.forced=true; // MakeOneShot503B60(0).
    std::copy_n(transform,16,found->transform.begin());
    const auto* collection=image.Find(0xaba86e60u,key);
    const float reach=collection?std::bit_cast<float>(image.Word(collection->base+0x84)):0;
    // 50AFE0/504000: timers advance out of view, but admission to Spawn
    // uses the authored group range and its .7 view cone.
    const auto* point=transform+12;
    const auto distance=math::Distance3(point,eye.data());
    found->visible=distance<reach&&math::WithPrecision([&]<class Real>(){
        const float height=float(Real(point[2])-eye[2]);
        const float inverse=float(Real(1)/Real(distance));
        const float across=float((Real(point[0])-eye[0])*inverse);
        const Real along=(Real(point[1])-eye[1])*inverse;
        return (Real(across)*forward[0]+along*forward[1])+Real(height)*inverse*forward[2]>0.7f;
    });
    return true;
}
void NativePcWorldEmitters::PruneVehicles(std::span<const std::pair<std::uintptr_t,unsigned>> anchors) {
    std::erase_if(groups_,[&](const Group& group){return group.creationFlags==0x10800000u&&
        std::find(anchors.begin(),anchors.end(),std::pair{group.source,group.target})==anchors.end();});
}

bool NativePcWorldEmitters::SetWorldIcon(const attrib::NativeAttributeImage& image,std::uintptr_t owner,
        unsigned collection,unsigned key,const float transform[16],bool resident,bool shown,std::string& error) {
    auto group=std::find_if(groups_.begin(),groups_.end(),[&](const Group& item){
        return item.source==owner&&item.target==collection;
    });
    if(!resident) {
        if(group!=groups_.end())groups_.erase(group);
        return true;
    }
    if(group==groups_.end()) {
        Group created;created.source=owner;created.target=collection;created.creationFlags=0x08040000u;
        if(!BuildGroup(image,key,created,error))return false;
        if(!created.key)return true;
        groups_.push_back(std::move(created));group=std::prev(groups_.end());
    }
    std::copy_n(transform,16,group->transform.begin());
    group->enabled=shown;
    return true;
}

void NativePcWorldEmitters::Advance(float seconds) {
    math::WithPrecision([&]<class Real>() {
        unsigned population=0;
        for(const auto& group:groups_) for(const auto& emitter:group.emitters)
            population+=unsigned(emitter.particles.size());
        // 50D320 spawns in every active group before it updates any particle.
        for(auto& group:groups_) for(auto& emitter:group.emitters) {
            if(!group.enabled)continue;
            float leftover;
            if(AdvanceTimer<Real>(emitter,seconds,leftover,timerSeed_)) {
                const Real elapsed=Real(leftover)+seconds;
                if(elapsed>0&&group.visible) Spawn<Real>(emitter,group.transform,group.inheritedVelocity,float(elapsed),group.intensity,population);
            }
        }
        for(auto& group:groups_) for(auto& emitter:group.emitters) Update<Real>(emitter,seconds);
        std::erase_if(groups_,[](const auto& group) {
            return group.transient && std::all_of(group.emitters.begin(),group.emitters.end(),
                [](const auto& emitter){return emitter.timer.state==6 && emitter.particles.empty();});
        });
    });
}

void NativePcWorldEmitters::BuildVertices(const Emitter& emitter,const float* view,
        std::vector<Vertex>& vertices) {
    vertices.clear();vertices.reserve(emitter.particles.size()*4);
    // 6BCC00 extracts the three columns of the view matrix. 4FEF50 rotates
    // the two corner vectors about the third, then scales them by size.
    const float right[]{view[0],view[4],view[8]},up[]{view[1],view[5],view[9]},
        axis[]{view[2],view[6],view[10]};
    for(const auto& particle:emitter.particles) {
        float rotation[16],r[3],u[3];
        math::BuildRotate(rotation,float(particle.spin)*0.0054931641f,axis[0],axis[1],axis[2]);
        math::TransformPoint(up,rotation,u);
        math::TransformPoint(right,rotation,r);
        for(unsigned c=0;c<3;++c) {r[c]*=particle.size;u[c]*=particle.size;}
        const auto& p=particle.position;
        constexpr float uvScale=0.000015259022f;
        const float low=float(particle.uvFirst>>16)*uvScale,
            left=float(particle.uvFirst&65535u)*uvScale,
            high=float(particle.uvLast>>16)*uvScale,
            edge=float(particle.uvLast&65535u)*uvScale;
        // 6C1160's corner and UV order, with the original 24-byte stride.
        vertices.push_back({(r[0]+p[0])-u[0],(p[1]+r[1])-u[1],(r[2]+p[2])-u[2],particle.colour,high,left});
        vertices.push_back({(r[0]+p[0])+u[0],(p[1]+r[1])+u[1],(r[2]+p[2])+u[2],particle.colour,high,edge});
        vertices.push_back({(p[0]-r[0])+u[0],(p[1]-r[1])+u[1],(p[2]-r[2])+u[2],particle.colour,low,edge});
        vertices.push_back({(p[0]-r[0])-u[0],(p[1]-r[1])-u[1],(p[2]-r[2])-u[2],particle.colour,low,left});
    }
}
static_assert(sizeof(NativePcWorldEmitters::Vertex)==24);
}
