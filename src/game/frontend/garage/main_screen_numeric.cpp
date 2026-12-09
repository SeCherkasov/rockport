#include "game/frontend/garage/main_screen_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include <bit>
namespace nfs::frontend {
namespace {
using Word = unsigned __attribute__((may_alias));
bool AtRest(const volatile unsigned& bits) {
    const math::Calculation value=std::bit_cast<float>(static_cast<unsigned>(bits));
    return value==0;
}
struct ReleaseLease {
    GarageMainRuntime& runtime;
    GarageCameraLease& lease;
    ~ReleaseLease() noexcept(false) { runtime.Release(lease); }
};
void Seed(camera::CameraTransitionState& camera,const volatile GarageCameraRecord& data) {
    float place[3],angles[3];
    const volatile math::Calculation y=data.positionY,z=data.positionZ;
    *reinterpret_cast<Word*>(place)=data.positionX;
    // 7BA07C..8D deliberately publishes Z to the second coordinate.
    place[1]=math::StoreCalculation32(z);
    place[2]=math::StoreCalculation32(y);
    const volatile math::Calculation az=data.auxiliary[2],ay=data.auxiliary[1];
    *reinterpret_cast<Word*>(angles)=*reinterpret_cast<const volatile Word*>(data.auxiliary);
    angles[1]=math::StoreCalculation32(ay);
    angles[2]=math::StoreCalculation32(az);
    const unsigned after=data.after,before=data.before;
    const unsigned last=*reinterpret_cast<const volatile Word*>(&data.countdown);
    const unsigned second=data.second,first=data.first;
    camera::SeedCameraTransitionState(&camera,place,first,second,angles,last,before,after);
}
}
bool GarageMainNumeric::UpdateIdleCountdown() {
    int current;
    if(AtRest(firstAxis)&&AtRest(secondAxis)&&AtRest(pairedAxis)) {
        current=countdown;
        if(current>0) {
            if(!paused) countdown=std::bit_cast<int>(std::bit_cast<unsigned>(static_cast<int>(countdown))-1u);
            current=countdown;
        }
    } else current=countdown;
    if(current!=0||!inputEnabled||transitionPending) return false;
    if(!presetPending) return true;
    camera.Preset(presetKey);
    presetPending=0;
    transitionPending=1;
    return false;
}
void GarageMainNumeric::RefreshCameraCollection(bool fresh) {
    unsigned selectedKey,baseKey;
    if(!runtime.CollectionKeys(variant,selectedKey,baseKey)) return;
    GarageCameraLease base{},selected{};
    runtime.Acquire(baseKey,base);
    ReleaseLease baseCredit{runtime,base};
    runtime.Acquire(selectedKey,selected);
    ReleaseLease selectedCredit{runtime,selected};
    const unsigned old=collectionKey;
    if(selectedKey!=old||fresh) {
        const auto* const data=base.record;
        const int steps=math::WithPrecision([&]<class Real>() {
            return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(math::Calculation(data->countdown)*60));
        });
        if(selectedKey!=old) { presetPending=0;transitionPending=0; }
        else presetPending=1;
        countdown=steps;
        const auto* const own=selected.record;
        collectionKey=selectedKey;
        const unsigned char enabled=own->inputEnabled;
        const unsigned char pending=posesPending;
        inputEnabled=enabled;
        if(!pending) Seed(camera,*data);
    }
}
void GarageMainNumeric::Update() {
    runtime.RefreshPendingCar(screen);
    runtime.DrainInputAxes(screen);
    const bool fresh=UpdateIdleCountdown();
    RefreshCameraCollection(fresh);
    runtime.NotifyPreviewFrame();
    UpdateCarDisplayPoseNative(pose.rig,pose.blocked,pose.runtime,pose.globals);
    runtime.ReloadResources(screen);
}
#if defined(__x86_64__)
namespace { void UpdateGarageMain(GarageMainNumeric* screen,unsigned) { screen->Update(); } }
NFS_BIND_CODE(0x007b9ea0,UpdateGarageMain);
#endif
} // namespace nfs::frontend
