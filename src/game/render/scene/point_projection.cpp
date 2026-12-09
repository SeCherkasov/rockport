#include "game/render/scene/point_projection.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"
#include "game/math/vectors/vector_middle.h"
#include "game/math/precision_arithmetic.h"
#include "platform/render/math.h"

namespace nfs::render {
int ScenePointVisible(const SceneView& view, const float* point) {
    const auto* const projection=static_cast<const ViewProjectionPrefix*>(view.platform);
    return math::VisibleStateForPlanes(
        const_cast<const float*>(projection->planes[0].coefficients),point);
}
void ProjectScenePoint(const SceneView& view,float* output,const float* point,int width,int height) {
    const float vector[4]{point[0],point[1],point[2],1};
    const auto* const projection=static_cast<const ViewProjectionPrefix*>(view.platform);
    float transformed[4];
    platform::render::Vec4Transform(transformed,vector,
        const_cast<const float*>(projection->viewProjection.elements));
    math::WithPrecision([&]<class Real>() {
        using math::Calculation;
        const auto round=[](Calculation value){return math::RoundCalculation<Real>(value);};
        const Calculation reciprocal=round(Calculation(1)/transformed[3]);
        const float x=math::StoreCalculation32(round(Calculation(transformed[0])*reciprocal));
        const float y=math::StoreCalculation32(round(Calculation(transformed[1])*reciprocal));
        const Calculation z=round(Calculation(transformed[2])*reciprocal);
        const Calculation horizontal=round(Calculation(x)+1);
        output[0]=math::StoreCalculation32(round(math::IntegerCalculationProduct<Real>(width,horizontal)*0.5f));
        const Calculation vertical=round(Calculation(y)-1);
        output[1]=math::StoreCalculation32(round(math::IntegerCalculationProduct<Real>(height,vertical)*-0.5f));
        output[2]=math::StoreCalculation32(z);
    });
}
}
