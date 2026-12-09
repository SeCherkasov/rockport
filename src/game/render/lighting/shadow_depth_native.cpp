#include "game/render/lighting/shadow_depth_native.h"
#include "game/render/scene/scene_view.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/matrices/matrix.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/sine.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/render/math.h"
#include <bit>
#include <cmath>
#include <cstring>
#include <xmmintrin.h>
namespace nfs::render {
namespace {
template<class Real> struct Scalar {
    math::Calculation value;
    Scalar(math::Calculation incoming):value(incoming){}
    static Scalar R(math::Calculation value){return math::RoundCalculation<Real>(value);}
    friend Scalar operator+(Scalar a,Scalar b){return R(a.value+b.value);}
    friend Scalar operator-(Scalar a,Scalar b){return R(a.value-b.value);}
    friend Scalar operator*(Scalar a,Scalar b){return R(a.value*b.value);}
    friend Scalar operator/(Scalar a,Scalar b){return R(a.value/b.value);}
    Scalar operator-()const{return -value;}
    float Store()const{return math::StoreCalculation32(value);}
};
float* Eye(camera::CameraFrame& frame){return reinterpret_cast<float*>(frame.unknown00+0x40);}
__attribute__((target("sse"))) void NormalizeXbox(float* out,const float* direction){
    const __m128 x=_mm_set_ss(direction[0]),y=_mm_set_ss(direction[1]),z=_mm_set_ss(direction[2]);
    const __m128 length=_mm_sqrt_ss(_mm_add_ss(_mm_add_ss(_mm_mul_ss(y,y),_mm_mul_ss(x,x)),_mm_mul_ss(z,z)));
    float adjusted[3];
    if(_mm_cvtss_f32(length)!=0){
        const __m128 reciprocal=_mm_div_ss(_mm_set_ss(1),length);
        adjusted[0]=_mm_cvtss_f32(_mm_mul_ss(reciprocal,x));
        adjusted[1]=_mm_cvtss_f32(_mm_mul_ss(reciprocal,y));
        adjusted[2]=std::fmax(0.7f,_mm_cvtss_f32(_mm_mul_ss(reciprocal,z)));
    }else{adjusted[0]=1;adjusted[1]=0;adjusted[2]=0.7f;}
    math::NormaliseThreeBody(out,adjusted);
}
}
void BuildShadowFrustum(const ShadowFrustumSettings& settings,const camera::CameraFrame& camera,
                        float aspect,float angle,float* projection,Frustum& frustum){
    math::WithPrecision([&]<class Real>(){
        using S=Scalar<Real>;
        const S acrossProduct=S(math::IntegerFloatProduct<Real>(camera.projectionAngle,angle))*S(0.5f);
        const int across=math::IntegerConversion::ToInt32(acrossProduct.value);
        const float sineAcross=math::StoreCalculation32(math::SineOfPackedAngle(static_cast<unsigned short>(across)));
        const S tangentAcross=S(sineAcross)/S(math::CosineOfPackedAngle(across));
        const float scaleX=(S(settings.horizontalScale)/tangentAcross).Store();
        const S downProduct=S(math::IntegerFloatProduct<Real>(camera.projectionAngle,aspect))*S(0.5f);
        const int down=math::IntegerConversion::ToInt32(downProduct.value);
        const float sineDown=math::StoreCalculation32(math::SineOfPackedAngle(static_cast<unsigned short>(down)));
        const S tangentDown=S(sineDown)/S(math::CosineOfPackedAngle(down));
        for(unsigned i=0;i<16;++i)projection[i]=0;
        projection[0]=scaleX;projection[11]=1;
        const S scaleY=S(1)/tangentDown;
        const S depth=S(settings.farPlane)/(S(settings.farPlane)-S(settings.nearPlane));
        projection[5]=(-scaleY).Store();projection[10]=depth.Store();
        projection[14]=(-(S(settings.nearPlane)*depth)).Store();
        frustum.Build(projection);
    });
}
void PrepareShadowView(SceneView& view,unsigned index,const ShadowViewSettings& settings){
    auto& camera=*static_cast<camera::CameraFrame*>(view.camera);
    if(settings.gate==0){
        const int whole=math::WithPrecision([&]<class Real>(){
            return math::IntegerConversion::ToInt32(
                math::RoundCalculation<Real>(math::Calculation(settings.viewAngles[index])*65536.0f));
        });
        camera.projectionAngle=static_cast<unsigned short>(whole/360);
    }
    camera.projectionBC=std::bit_cast<float>(settings.nearWord);
    camera.projectionC0=std::bit_cast<float>(settings.farWord);
#if defined(__x86_64__)
    ViewProjection::Configure(*static_cast<ViewProjectionPrefix*>(view.platform),view,{},settings.projection);
#else
    ViewProjection::Configure(*static_cast<ViewProjectionPrefix*>(view.platform),view,{});
#endif
}
void RenderShadowDepth(ShadowDepthEnvironment& environment,ShadowDepthArguments& arguments){
    auto& e=environment;auto& state=e.state;auto& services=e.services;
    const int select=e.selectTarget,index=arguments.index;
    auto& record=e.shadowViews[index];
    state.activeIndex=index;state.busy=1;
    services.PrepareDepthTarget();
    if(select!=0)services.SelectTarget(record,1);
    SceneView* const initial=arguments.view;
    auto& camera=*static_cast<camera::CameraFrame*>(initial->camera);
    std::memcpy(state.cameraEye,Eye(camera),12);
    float direction[3],frame[16];
    if(e.xboxProfile)NormalizeXbox(direction,e.skyDirection);
    else math::NormaliseThreeBody(direction,e.skyDirection);
    math::WithPrecision([&]<class Real>(){
        using S=Scalar<Real>;
        const S reachX=S(direction[0])*S(e.reach);
        const float reachY=(S(direction[1])*S(e.reach)).Store(),reachZ=(S(direction[2])*S(e.reach)).Store();
        state.cameraTarget[2]=(S(reachZ)+S(state.cameraEye[2])).Store();
        state.cameraTarget[0]=(reachX+S(state.cameraEye[0])).Store();
        state.cameraTarget[1]=(S(reachY)+S(state.cameraEye[1])).Store();
    });
    const float up[3]={0,0,1};
    math::BuildLookAtMatrix(frame,state.cameraTarget,state.cameraEye,up);
    camera::PublishCameraFrame(*static_cast<camera::CameraFrame*>(record.camera),frame,e.cameraStep,e.cameraPublication);
    PrepareShadowView(record,static_cast<unsigned>(index),e.viewSettings);
    services.ClearBounds();
    BuildShadowFrustum(e.frustumSettings,camera,e.frustumSettings.lightAspect,e.frustumSettings.lightAngle,state.cameraProjection,state.lightFrustum);
    state.sourcePlatform=arguments.view->platform;
    BuildShadowFrustum(e.frustumSettings,camera,e.frustumSettings.worldAspect,e.frustumSettings.worldAngle,state.cameraProjection,state.worldFrustum);
    services.SetAlphaBlend(0,5,2);
    state.unknownDepthState=0;
    // Storage is acquired only after camera/frustum preparation. The owner
    // receives the same release on normal completion and on a drawing throw.
    const auto bounds=services.Bounds();
    const std::size_t count=8+bounds.size()*8;
    float* points=nullptr;
    services.BeginDepthPass();
    struct Release {
        ShadowDepthServices& services;float*& points;std::size_t count;bool active=true;
        ~Release(){if(active){services.EndDepthPass(false);if(points)services.ReleasePoints(points,count);}}
    } release{services,points,count};
    points=services.ReservePoints(count);
    float* output=points;
    for(const auto& corner:state.lightFrustum.corners){std::memcpy(output,corner,12);output+=3;}
    for(const auto& bound:services.Bounds())output=AppendShadowBoundsCorners(output,bound.minimum,bound.maximum);
    ShadowProjectionResult projection;
    FitShadowProjection(e.fitSettings,static_cast<const float*>(arguments.view->platform),direction,points,output,projection);
    std::memcpy(state.forward,projection.forward,12);
    PublishShadowProjection(record,projection.viewProjection);
    state.worldPass=1;services.SetShadowInteger(e.selectTarget!=0?0:15);state.tintMode=1;
    services.RenderWorld(record);services.SortAndFlush();
    const int scenery=e.sceneryEnabled;
    if(scenery>0){
        const unsigned request=e.detailedScenery?(scenery==1?0u:0x200u):(e.sceneryFlags|0x100u);
        services.RenderScenery(arguments.culling,record,request);services.SortAndFlush();
    }
    const int vehicles=e.vehiclesEnabled;state.vehiclePass=1;
    if(vehicles!=0){
        if(e.selectTarget!=0)services.SetShadowInteger(1);
        void* const selected=services.PreferredVehicle(*arguments.view);
        if(selected){services.RenderVehicle(selected,record);services.SortAndFlush();}
        for(std::size_t i=0;;++i){
            const auto live=services.Vehicles();if(i>=live.size())break;
            const auto vehicle=live[i];
            if(vehicle.owner&&vehicle.owner!=selected&&*vehicle.detail>=2)services.RenderVehicle(vehicle.owner,record);
        }
        services.SortAndFlush();
    }
    state.vehiclePass=1;services.DrawPending();
    const bool meshes=e.detailedScenery;services.ResetBatchMarker();
    if(meshes)services.DrawMeshBuffers(record);
    PublishShadowTextureProjection(record,projection);
    services.EndDepthPass(true);
    // The original closes the pass after freeing its point storage.
    services.EndDepthPass(false);services.ReleasePoints(points,count);
    release.active=false;
    state.worldPass=0;services.SetShadowInteger(7);state.busy=0;state.tintMode=2;
}
}
