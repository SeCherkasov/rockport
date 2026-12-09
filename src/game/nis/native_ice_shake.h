#pragma once
#include "game/camera/motion/camera_shake_rig.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/string/string.h"
#include "platform/render/math.h"
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <span>
#include <string>
#include <vector>

namespace nfs::nis {
// ICE pool nodes are serialized as a32-byte prefix followed by six-float
// records. No serialized link/owner word is published as a host pointer.
class NativeIceShake {
public:
    using Bytes=std::span<const unsigned char>;
    static_assert(sizeof(std::array<float,6>)==24);
    struct Track {unsigned key;std::vector<std::array<float,6>> frames;};
    bool AddNodeBlock(Bytes bytes,std::span<const unsigned> wanted,std::string& error){
        if(wanted.empty())return true;
        if(bytes.size()<4){error="truncated ICE shake node block";return false;}
        const unsigned count=Word(bytes,0);std::size_t p=4;
        for(unsigned i=0;i<count;++i){
            if(p>bytes.size()||bytes.size()-p<32){error="truncated ICE shake node";return false;}
            short entries;std::memcpy(&entries,bytes.data()+p+12,2);
            if(entries<0||std::size_t(entries)>(bytes.size()-p-32)/24){error="invalid ICE shake node count";return false;}
            const char* name=reinterpret_cast<const char*>(bytes.data()+p+15);
            if(!std::memchr(name,0,17)){error="unterminated ICE shake node name";return false;}
            const unsigned key=str::Hash(name);
            bool used=false;for(unsigned value:wanted)used|=value==key;
            if(used&&!Find(key)){
                if(entries==0){error="empty referenced ICE shake track";return false;}
                Track track{key,{}};track.frames.resize(unsigned(entries));
                if(entries)std::memcpy(track.frames.data(),bytes.data()+p+32,unsigned(entries)*24);
                tracks_.push_back(std::move(track));
            }
            p+=32+unsigned(entries)*24;
        }
        return true;
    }
    const Track* Find(unsigned key)const {for(const auto& track:tracks_)if(track.key==key)return &track;return nullptr;}
    void Apply(float* view,unsigned fieldOfView,float duration,float progress,
               float amplitude,float frequency,unsigned namedHash)const{
        if(!(amplitude>0))amplitude=0;
        if(!(frequency>0))frequency=0;
        if(namedHash){
            // FindByHash478290: a named hash without a resident pool node
            // performs no shake; it never falls back to procedural noise.
            const auto* track=Find(namedHash);if(!track||track->frames.empty())return;
            ApplyNamed(view,*track,duration,progress,amplitude,frequency);
            return;
        }
        camera::CameraShakeRig rig{};
        rig.angularSpan=std::bit_cast<float>(fieldOfView&0xffffu);
        math::WithPrecision([&]<class Real>{
            rig.first.rates[2]=math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(frequency)*1.618f));
            rig.first.rates[3]=math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(frequency)*1.382f));
        });
        rig.first.amplitudes[2]=amplitude;rig.first.amplitudes[3]=amplitude;
        const volatile float phase=math::WithPrecision([&]<class Real>{return math::StoreCalculation32(
            math::RoundCalculation<Real>(math::Calculation(duration)*progress));});
        const volatile float spread=1;
        // data008EDF1C is initialized to2AAA and has no writers. This is the
        // original camera projection calibration, not an authored track value.
        static const volatile unsigned short reference=0x2aaa;
        float* volatile destination=view;
        rig.ApplyWithAngularLimit(destination,phase,spread,reference);
    }
private:
    static unsigned Word(Bytes b,std::size_t p){unsigned value;std::memcpy(&value,b.data()+p,4);return value;}
    static void ApplyNamed(float* view,const Track& track,float duration,float progress,float amplitude,float frequency){
        math::WithPrecision([&]<class Real>{
            const auto r=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
            const auto f=[&](math::Calculation value){return math::StoreCalculation32(r(value));};
            const auto sample=r(r(r(math::Calculation(duration)*progress)*frequency)*30.f);
            int index=math::IntegerConversion::ToInt32(sample);
            const int count=int(track.frames.size());
            // Modulo469330 folds a signed index into the positive node count.
            index%=count;if(index<0)index+=count;
            const auto& input=track.frames[unsigned(index)];
            float quaternion[4],move[3],shake[16]{};
            const auto y=r(math::Calculation(input[1])*amplitude),z=r(math::Calculation(input[2])*amplitude);
            quaternion[0]=f(math::Calculation(input[0])*amplitude);
            quaternion[1]=math::StoreCalculation32(y);quaternion[2]=math::StoreCalculation32(z);
            const auto square=r(r(r(math::Calculation(quaternion[0])*quaternion[0])+r(y*y))+r(z*z));
            // 4837B7 retains sqrt(length-squared), then sqrt(1-length).
            // Do not replace this with conventional unit-quaternion math.
            const auto length=r(std::sqrt(square));
            quaternion[3]=f(std::sqrt(r(1.f-length)));
            math::QuaternionToAffine_471960(shake,quaternion);
            for(unsigned i=0;i<3;++i)move[i]=f(math::Calculation(input[3+i])*amplitude);
            math::ComposeTransform(shake,shake,move);
            platform::render::MatrixMultiply(view,view,shake);
        });
    }
    std::vector<Track> tracks_;
};
}
