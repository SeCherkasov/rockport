#include "game/render/lighting/light_context.h"
#include "game/render/lighting/directional_lights.h"
#include "game/render/lighting/lighting_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "core/fill.h"
#include "core/field.h"
#if defined(__x86_64__)
#include <emmintrin.h>
#endif
namespace nfs::math {
void CopyMatrix4x4_444fe0(void*,const void*);
void* eInvertRotationMatrix(void*,const void*);
void* eMulVector(void*,const void*,const void*);
void NormaliseFourIntoThree(float*,const float*);
}
namespace nfs::world {void* eMulMatrix(void*,const void*,const void*);}
namespace nfs::render {
namespace {
using namespace lighting_detail;
unsigned* Words(volatile unsigned* p) {return const_cast<unsigned*>(p);}
const unsigned* Words(const volatile unsigned* p) {return const_cast<const unsigned*>(p);}
const volatile float& Float(const void* object,unsigned offset) {return *reinterpret_cast<const volatile float*>(static_cast<const unsigned char*>(object)+offset);}
float Quiet(const volatile float& value) {
#if defined(__x86_64__)
    const __m128 input=_mm_castsi128_ps(_mm_cvtsi32_si128(Bits(value)));
    return _mm_cvtss_f32(_mm_cvtsd_ss(_mm_setzero_ps(),_mm_cvtss_sd(_mm_setzero_pd(),input)));
#else
    float result;
    asm volatile("flds %1\n\tfstps %0":"=m"(result):"m"(value):"st");
    return result;
#endif
}
}
void LightContext::Reset() {FillWords(this,0,0x4c);}
LightContext& LightContext::CopyFrom(const LightContext& source) {
    disabled=source.disabled;
    math::CopyMatrix4x4_444fe0(Words(colourWords[0]),Words(source.colourWords[0]));
    math::CopyMatrix4x4_444fe0(Words(directionWords[0]),Words(source.directionWords[0]));
    math::CopyMatrix4x4_444fe0(Words(viewWords),Words(source.viewWords));
    const float y=Quiet(source.offsetValues[1]),z=Quiet(source.offsetValues[2]);
    const unsigned w=source.offsetWords[3],x=source.offsetWords[0];
    offsetValues[1]=y;offsetWords[0]=x;offsetValues[2]=z;offsetWords[3]=w;
    for(unsigned i=0;i<4;++i) unk_e0[i]=source.unk_e0[i];
    math::CopyMatrix4x4_444fe0(Words(environmentWords),Words(source.environmentWords));
    return *this;
}
void LightContext::RotateFrom(LightContext& source,const void* basis) {
    CopyFrom(source);
    alignas(16) float inverse[16];math::eInvertRotationMatrix(inverse,basis);
    alignas(16) unsigned groups[3][4];
    for(unsigned i=0;i<3;++i) {groups[i][0]=source.directionWords[0][i];groups[i][1]=source.directionWords[1][i];groups[i][2]=source.directionWords[2][i];groups[i][3]=0;}
    for(auto& group:groups) math::eMulVector(group,inverse,group);
    for(unsigned i=0;i<3;++i) {directionWords[0][i]=groups[i][0];directionWords[1][i]=groups[i][1];directionWords[2][i]=groups[i][2];}
}
int LightContext::Place(const void* basis,const void* second,const float* point,const LightContextPlacement& placement) {
    alignas(16) unsigned local[16];math::eInvertRotationMatrix(local,basis);
    if(point!=nullptr) math::WithPrecision([&]<class Real>() {
        using Op=Arithmetic<Real>;
        float placed[4];
        for(unsigned i=0;i<3;++i) placed[i]=math::StoreCalculation32(Op::SubtractMemory(Load(point[i]),Float(basis,0x30+i*4)));
        placed[3]=1;
        math::eMulVector(placed,local,placed);
        const Value limit=Load(placement.worldMode==3?placement.farLimit:placement.nearLimit);
        Value squared=Op::MultiplyMemory(Load(placed[3]),placed[3]);
        for(int i=2;i>=0;--i) squared=Op::Add(squared,Op::MultiplyMemory(Load(placed[i]),placed[i]));
        const Value wide=math::RoundCalculation<Real>(::nfs::SquareRoot(squared));
        const float measured=math::StoreCalculation32(wide);
        float reach;
        if(wide<Load(placement.nearLimit)) reach=std::bit_cast<float>(0x4031eb85u);
        else if(Load(measured)>limit) reach=math::StoreCalculation32(limit);
        else reach=measured;
        placed[3]=0;math::NormaliseFourIntoThree(placed,placed);
        const float along=math::StoreCalculation32(Op::MultiplyMemory(Load(reach),placed[2]));
        offsetWords[3]=0x3f800000;
        StoreWord(this,0xd8,along);
        StoreWord(this,0xd0,math::StoreCalculation32(Op::MultiplyMemory(Load(reach),placed[0])));
        StoreWord(this,0xd4,math::StoreCalculation32(Op::MultiplyMemory(Load(reach),placed[1])));
    });
    if(second!=nullptr&&point!=nullptr) {
        world::eMulMatrix(Words(environmentWords),basis,second);
        environmentWords[3]=0;environmentWords[7]=0;environmentWords[11]=0;
        environmentWords[12]=offsetWords[0];environmentWords[13]=offsetWords[1];environmentWords[14]=offsetWords[2];environmentWords[15]=0;
    }
    return 1;
}
int LightContext::Clone(LightContext& context,const void* basis,const void* view,const float* point,LightContext& source,const LightContextPlacement& placement) {
    context.RotateFrom(source,basis);context.Place(basis,view,point,placement);return 1;
}
int LightContext::Initialize(LightContext* context,LightRig* rig,const void* basis,
        const void* view,const float* point,const void* lightBasis,
        const LightContextPlacement& placement,DirectionalLightRuntime& runtime) {
    if(context==nullptr||basis==nullptr||rig==nullptr) return 0;
    context->Reset();
    context->Place(basis,view,point,placement);
    DirectionalLights::Build(context,*rig,reinterpret_cast<const float*>(static_cast<const unsigned char*>(basis)+0x30),basis,lightBasis,runtime);
    return 1;
}
} // namespace nfs::render
