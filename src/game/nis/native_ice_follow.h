#pragma once

#include "game/camera/controllers/camera_motion_curves.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/vectors/vector_middle.h"
#include <algorithm>
#include <array>
#include <bit>

namespace nfs::nis {
// Separate source player packet, kept sequence frame, and acceleration
// histories, as NISCameraMover's +80/+D0/+110/+120/+B0 owners. The caller
// commits this value only after presenting the camera evaluation.
struct NativeIceFollow {
    std::array<float,16> initial{};
    std::array<float,3> position{},axis{};
    camera::CameraMotionCurves3 motion{};
    bool initialized=false;
    NativeIceFollow(){for(auto& channel:motion.axis){channel.tag=1;channel.valueWord=0x3f800000u;}}
    void Restart(const std::array<float,16>& player){
        initial=player;
        std::copy_n(player.data()+12,3,position.begin());
        std::copy_n(player.data(),3,axis.begin());
        initialized=true;
    }
    std::array<float,16> CarFrame(const std::array<float,16>& player,
            bool keepFrame,bool followEased,float progress){
        if(!initialized)Restart(player);
        auto result=player;
        if(keepFrame)std::copy_n(initial.data(),12,result.begin());
        else if(followEased){
            // BuildCarFrame483204: the fraction belongs to the whole track,
            // not the current cut. Normalize only the retained first axis.
            const float fraction=math::WithPrecision([&]<class Real>{return math::StoreCalculation32(
                math::RoundCalculation<Real>(math::RoundCalculation<Real>(math::Calculation(progress)*.9f)+.1f));});
            math::LerpThree(position.data(),position.data(),player.data()+12,fraction);
            math::LerpThree(axis.data(),axis.data(),player.data(),fraction);
            math::NormaliseThree(axis.data(),axis.data());
            result={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
            std::copy(axis.begin(),axis.end(),result.begin());
            math::CrossIntoFirst(result.data()+4,result.data()+8,result.data());
            math::CrossIntoFirst(result.data()+8,result.data(),result.data()+4);
            std::copy(position.begin(),position.end(),result.begin()+12);
        }
        return result;
    }
    void Smooth(float* eye,float* look,const float* acceleration,float step,float scale){
        // SmoothPoints4834B5: the native motion packet is independent of
        // the composed frame. Retain the three channel histories across cuts.
        motion.PublishTargetVector(acceleration);
        const float elapsed=math::WithPrecision([&]<class Real>{return math::StoreCalculation32(
            math::RoundCalculation<Real>(math::Calculation(step)*scale));});
        motion.Step(std::bit_cast<unsigned>(elapsed),0,0);
        constexpr float gain[]{.05f,.05f,.02f};
        constexpr float minimum[]{-1,-1,-.2f},maximum[]{1,1,1};
        math::WithPrecision([&]<class Real>{for(unsigned i=0;i<3;++i){
            const float offset=std::clamp(math::StoreCalculation32(math::RoundCalculation<Real>(
                math::Calculation(std::bit_cast<float>(unsigned(motion.axis[i].currentValueWord)))*gain[i])),minimum[i],maximum[i]);
            eye[i]=math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(eye[i])-offset));
            look[i]=math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(look[i])-offset));
        }});
    }
};
}
