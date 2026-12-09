#include "game/render/lighting/shadow_projection.h"
#include "game/render/scene/scene_view.h"
#include "game/math/geometry/bounds3.h"
#include "game/math/precision_arithmetic.h"
#include "platform/render/math.h"
#include <bit>
#include <cmath>
#include <cstring>
namespace nfs::render {
namespace {
namespace gpu=platform::render;
template<class Real> struct Scalar {
    math::Calculation value;
    Scalar(math::Calculation incoming):value(incoming){}
    static Scalar R(math::Calculation value){return math::RoundCalculation<Real>(value);}
    friend Scalar operator+(Scalar a,Scalar b){return R(a.value+b.value);}
    friend Scalar operator-(Scalar a,Scalar b){return R(a.value-b.value);}
    friend Scalar operator*(Scalar a,Scalar b){return R(a.value*b.value);}
    friend Scalar operator/(Scalar a,Scalar b){return R(a.value/b.value);}
    Scalar operator-()const{return -value;}
    Scalar Abs()const{return std::fabs(value);}
    float Store()const{return math::StoreCalculation32(value);}
};
constexpr float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
}
float* AppendShadowBoundsCorners(float* out,const float* minimum,const float* maximum){
    for(unsigned bits=0;bits<8;++bits){
        out[0]=(bits&1)?minimum[0]:maximum[0];
        out[1]=(bits&2)?minimum[1]:maximum[1];
        out[2]=(bits&4)?minimum[2]:maximum[2];
        out+=3;
    }
    return out;
}
void FitShadowProjection(const ShadowProjectionSettings& settings,const float* view,
                         const float* direction,float* first,float* last,
                         ShadowProjectionResult& result){
    math::WithPrecision([&]<class Real>(){
        using S=Scalar<Real>;
        const float near=(S(settings.nearPlane)+S(0.1f)).Store();
        float forward[3],right[3],up[3];
        gpu::Vec3TransformNormal(forward,direction,view);
        gpu::Vec3Normalize(forward,forward);
        right[0]=(S(forward[1])*S(-1)-S(forward[2])*S(0)).Store();
        right[1]=(S(forward[2])*S(0)-S(forward[0])*S(-1)).Store();
        right[2]=(S(forward[0])*S(0)-S(forward[1])*S(0)).Store();
        gpu::Vec3Normalize(right,right);
        up[0]=(S(right[2])*S(forward[1])-S(forward[2])*S(right[1])).Store();
        up[1]=(S(forward[2])*S(right[0])-S(right[2])*S(forward[0])).Store();
        up[2]=(S(right[1])*S(forward[0])-S(forward[1])*S(right[0])).Store();
        gpu::Vec3Normalize(up,up);
        std::memcpy(result.forward,forward,sizeof forward);
        auto* basis=result.basis;
        for(unsigned i=0;i<3;++i){basis[4*i]=right[i];basis[4*i+1]=forward[i];basis[4*i+2]=up[i];basis[4*i+3]=0;}
        basis[12]=basis[13]=basis[14]=0;basis[15]=1;
        const unsigned count=first?static_cast<unsigned>((last-first)/3):0;
        gpu::Vec3TransformCoordArray(first,12,first,12,basis,count);
        math::Bounds3 bounds;
        bounds.FitPointRange(first,last);
        const float sumY=(S(bounds.maximum[1])+S(bounds.minimum[1])).Store();
        const float sumX=(S(bounds.maximum[0])+S(bounds.minimum[0])).Store();
        const float centreX=(S(sumX)*S(0.5f)).Store();
        const float centreY=(S(sumY)*S(0.5f)).Store();
        const S originX=S(centreX)+S(settings.offsetX);
        const float originY=(S(centreY)+S(settings.offsetY)).Store();
        const float originZ=(S(bounds.minimum[2])-S(near)).Store();
        float widest=0,tallest=0,deepest=0;
        for(auto* point=first;point!=last;point+=3){
            const S z=S(point[2])-S(originZ),y=S(point[1])-S(originY);
            const float x=(S(point[0])-originX).Store();
            if(!(z.value>0))continue;
            const S reciprocal=S(1)/z;
            const S slopeX=(S(x)*reciprocal).Abs(),slopeY=(y*reciprocal).Abs();
            if(!(slopeX.value<widest))widest=slopeX.Store();
            if(!(slopeY.value<tallest))tallest=slopeY.Store();
            if(!(deepest>z.value))deepest=z.Store();
        }
        float translation[16],perspective[16],orthographic[16];
        gpu::MatrixTranslation(translation,std::bit_cast<unsigned>((-originX).Store()),
            std::bit_cast<unsigned>((-S(originY)).Store()),std::bit_cast<unsigned>((-S(originZ)).Store()));
        const float far=(S(deepest)*S(settings.farScale)).Store();
        const S height=S(tallest)*S(near)*S(settings.heightScale);
        const float doubledHeight=(height+height).Store();
        const S width=S(widest)*S(near)*S(settings.widthScale);
        const float doubledWidth=(width+width).Store();
        gpu::MatrixPerspectiveLH(perspective,std::bit_cast<unsigned>(doubledWidth),
            std::bit_cast<unsigned>(doubledHeight),std::bit_cast<unsigned>(near),std::bit_cast<unsigned>(far));
        gpu::MatrixMultiply(basis,basis,translation);
        gpu::MatrixMultiply(basis,basis,perspective);
        float swap[16]={1,0,0,0,0,0,-1,0,0,1,0,0,0,-0.5f,1.5f,1};
        gpu::MatrixOrthoLH(orthographic,settings.orthographicWidth,settings.orthographicHeight,
            settings.orthographicNear,settings.orthographicFar);
        gpu::MatrixMultiply(swap,swap,orthographic);
        gpu::MatrixMultiply(basis,basis,swap);
        gpu::MatrixMultiply(result.viewProjection,view,basis);
        const float halfTexel=std::bit_cast<float>(0x3f002000u);
        const float adjust[16]={0.5f,0,0,0,0,-0.5f,0,0,0,0,1,0,halfTexel,halfTexel,0,1};
        gpu::MatrixMultiply(result.textureProjection,result.viewProjection,adjust);
    });
}
void PublishShadowProjection(SceneView& view,const float* projection){
    auto* matrices=static_cast<float*>(view.platform);
    std::memcpy(matrices+16,projection,64);
    gpu::MatrixMultiply(matrices+32,matrices,matrices+16);
    matrices=static_cast<float*>(view.platform);
    std::memcpy(matrices,identity,64);
    gpu::MatrixMultiply(matrices+32,matrices,matrices+16);
}
void PublishShadowTextureProjection(SceneView& view,const ShadowProjectionResult& result){
    auto* matrices=static_cast<float*>(view.platform);
    std::memcpy(matrices+16,result.textureProjection,64);
    gpu::MatrixMultiply(matrices+32,matrices,matrices+16);
}
}
