#if defined(__x86_64__)
#include "game/camera/movers/track_camera_start.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstring>
namespace nfs::camera {
bool ProbeCameraTrackSegment(const world::WorldQueryScene& scene,const void* first,const void* second,bool flip) {
    return math::WithPrecision([&]<class Real>() {
        float segment[8]{};
        for(unsigned i=0;i<2;i++){
            const auto* source=static_cast<const unsigned*>(i?second:first);
            if(flip){
                segment[i*4]=math::StoreCalculation32(-math::Calculation(std::bit_cast<float>(source[1])));
                std::memcpy(segment+i*4+1,source+2,4);std::memcpy(segment+i*4+2,source,4);
            }else std::memcpy(segment+i*4,source,16);
            segment[i*4+1]=math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(segment[i*4+1])+0.5));
        }
        world::CollisionContact contact{};
        world::CheckWorldSegment(scene,0,segment,contact,3);
        return contact.kind!=0;
    });
}
bool FindTrackCameraTarget(TrackCameraNearestContext& context,const TrackCameraMover& mover,float* output) {
    float best=300;
    auto* cursor=context.candidates;
    if(cursor==context.candidates+context.count)return false;
    auto& services=context.services;
    do{
        void* const candidate=*cursor;
        if(!candidate||!services.Active(candidate))continue;
        if(services.Kind(candidate)!=context.kind)continue;
        void* const interface=services.Interface(candidate);
        if(!interface)continue;
        void* const record=services.Record(interface);
        if(!record||!services.RecordEnabled(record))continue;
        void* const owner=services.RecordOwner(record);
        if(!owner)continue;
        const auto* subject=static_cast<const TrackCameraTargetView*>(mover.target);
        const int wanted=std::bit_cast<int>(*subject->anchorId);
        if(services.OwnerId(owner)!=wanted)continue;
        void* part=nullptr;
        if(!services.Part(candidate,part)||!part||!services.PartActive(part))continue;
        if(!(services.PartRate(part)<=0))continue;
        const float* const position=services.Position(candidate);
        float seated[4]{};
        std::memcpy(seated,position+2,4);
        seated[1]=math::StoreCalculation32(-math::Calculation(position[0]));
        std::memcpy(seated+2,position+1,4);
        const auto* frame=static_cast<const unsigned char*>(mover.renderer);
        if(ProbeCameraTrackSegment(context.scene,frame+0x40,seated,true))continue;
        subject=static_cast<const TrackCameraTargetView*>(mover.target);
        const auto distance=math::Distance3(subject->position,seated);
        if(distance<best){best=math::StoreCalculation32(distance);std::memcpy(output,seated,12);}
    }while(++cursor!=context.candidates+context.count);
    return best<300;
}
}
#endif
