#if defined(__x86_64__)
#include "game/camera/views/camera_track_filter.h"
#include "game/camera/controllers/camera_track_point.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/scalar/sine.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cmath>
#include <cstring>
namespace nfs::camera {
void* InvertRigidTransform_6bde60(void*,const void*);
namespace {
CameraTrackFilterEnvironment* environment;
template<class T>T Read(const void* data,unsigned offset) {
    T value;std::memcpy(&value,static_cast<const char*>(data)+offset,sizeof value);return value;
}
template<class Real>struct Filter {
    using Wide=math::Calculation;
    static Wide R(Wide x){return math::RoundCalculation<Real>(x);}
    static Wide Mul(Wide a,Wide b){return R(a*b);}
    static Wide Add(Wide a,Wide b){return R(a+b);}
    static float Store(Wide x){return math::StoreCalculation32(x);}
    static void Difference(float* out,const float* a,const float* b) {
        for(unsigned i=0;i<3;++i)out[i]=Store(R(Wide(a[i])-b[i]));
        out[3]=0;
        math::NormaliseThree(out,out);
    }
    static Wide LengthSquared(const float* a) {
        return Add(Add(Mul(a[2],a[2]),Mul(a[1],a[1])),Mul(a[0],a[0]));
    }
    static void Point(float* out,const void* candidate,unsigned offset,unsigned kind) {
        for(unsigned i=0;i<3;++i)out[i]=Read<float>(candidate,offset+4*i);
        out[3]=0;
        if(environment->directionFlip)out[1]=Store(-Wide(out[1]));
        if(Read<unsigned char>(candidate,kind)==3) {
            float* volatile held=out;
            AdjustCameraTrackPoint(CurrentCameraTrackPointEnvironment(),held);
        }
    }
    static bool Run(const void* candidate,const void* placement) {
        CameraTrackFilterView* const view=environment->view;
        if(!view)return false;
        float composed[16]{},inverted[16]{},nearPlace[4]{},farPlace[4]{},along[4]{},upward[4]{};
        math::ComposeTransform(composed,static_cast<const char*>(placement)+16,static_cast<const float*>(placement));
        InvertRigidTransform_6bde60(inverted,composed);
        math::eMulVector3(nearPlace,inverted,view->nearPlace);
        math::eMulVector3(farPlace,inverted,view->farPlace);
        Difference(along,farPlace,nearPlace);
        math::eMulVector3(upward,inverted,view->upward);
        math::NormaliseThree(upward,upward);
        float origin[4],target[4],other[4],toTarget[4],toOther[4],unused[4]{};
        Point(origin,candidate,28,4);
        Point(target,candidate,52,5);
        Difference(toTarget,target,origin);
        Point(other,candidate,40,4);
        Difference(toOther,other,origin);
        math::eMulVector3(unused,composed,origin);
        const Wide yProduct=Mul(along[1],toTarget[1]);
        if(!(yProduct>=0))return false;
        const Wide dotAlong=Add(Add(Mul(along[0],toTarget[0]),Mul(along[2],toTarget[2])),yProduct);
        const float dotUpward=Store(Add(Add(Mul(toOther[2],upward[2]),Mul(toOther[1],upward[1])),Mul(toOther[0],upward[0])));
        if(!(dotAlong>Wide(-0.5f)))return false;
        if(dotAlong>=Wide(std::bit_cast<float>(0x3f5db22du))) {
            const float spread=Store(shape26::TangentOfPackedAngle(*view->fieldOfView>>1));
            const float nearSquared=Store(LengthSquared(nearPlace));
            const int angle=math::TableAngle(Read<float>(candidate,84),std::bit_cast<float>(0x417f5c2au));
            const Wide tangent=shape26::TangentOfPackedAngle(unsigned(angle)&0x7fffu);
            const float nearScale=Store(R(Wide(1)/Mul(R(std::sqrt(Wide(nearSquared))),spread)));
            const float farScale=Store(R(Wide(1)/Mul(R(std::sqrt(LengthSquared(origin))),tangent)));
            const Wide maximum=nearScale>farScale?nearScale:farScale;
            Wide difference=R(Wide(farScale)-nearScale);
            if(difference<0)difference=-difference;
            if(!(R(difference/maximum)>Wide(0.5f)))return false;
        } else if(!(dotAlong>0))return true;
        return dotUpward>0;
    }
};
}
void SetCameraTrackFilterEnvironment(CameraTrackFilterEnvironment& value){environment=&value;}
bool TestCameraTrackView(const void* candidate,const void* placement) {
    return math::WithPrecision([&]<class Real>(){return Filter<Real>::Run(candidate,placement);});
}
}
#endif
