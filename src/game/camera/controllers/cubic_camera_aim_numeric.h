#pragma once
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/vectors/vector_middle.h"
#include <bit>
#include <cstring>

namespace nfs::camera {
// Linked receiver math from 46B1F0. The caller owns the aim receiver and
// refreshes requestStamp from anchor+C0 before entering this numeric part.
inline void BlendLinkedAim(float direction[3],const float velocity[3],
        const float axis[3],float speed,const math::KeyedFloatTableView& blendGraph,
        unsigned worldTicks,unsigned requestStamp) {
    math::WithPrecision([&]<class Real>() {
        using math::Calculation;
        const auto r=[](Calculation value){return math::RoundCalculation<Real>(value);};
        const auto f=[](Calculation value){return math::StoreCalculation32(value);};
        direction[0]=velocity[0];direction[1]=f(velocity[1]);direction[2]=f(velocity[2]);
        const auto yz=r(r(Calculation(direction[2])*axis[2])+r(Calculation(direction[1])*axis[1]));
        const auto dot=r(yz+r(Calculation(direction[0])*axis[0]));
        if(dot<0)math::MultiplyAdd3IntoFirst(direction,direction,axis,f(r(dot*-2.0)));
        const float blend=f(math::InterpolateKeyedTable(&blendGraph,speed));
        math::NormaliseThree(direction,direction);
        for(unsigned i=0;i<3;++i)direction[i]=f(r(Calculation(direction[i])*blend));
        const float remainder=f(r(1.0-Calculation(blend)));
        math::MultiplyAdd3IntoFirst(direction,direction,axis,remainder);
        const int ticks=std::bit_cast<int>(worldTicks-requestStamp);
        const auto seconds=math::IntegerFloatProduct<Real>(ticks,std::bit_cast<float>(0x3983126fu));
        const auto left=r(1.0-r(seconds*.5));
        float fraction=f(left);
        if(!(left>0))fraction=0;
        else if(fraction>1)fraction=1;
        direction[2]=f(r(Calculation(fraction)*direction[2]));
        const auto z=Calculation(axis[2]);
        const auto lateral=r(1.0-r(z*z));
        direction[2]=f(r(lateral*direction[2]));
    });
}
// Linked receiver transform from 46B410, consumed by RefreshReceivers47CF00.
// The two cross products deliberately keep their original magnitudes.
inline void BuildLinkedAimTransform(float matrix[16],const float direction[3],
        const float position[3]) {
    for(unsigned i=0;i<16;++i)matrix[i]=0;
    matrix[0]=matrix[5]=matrix[10]=matrix[15]=1;
    math::NormaliseThree(matrix,direction);
    math::CrossIntoFirst(matrix+4,matrix+8,matrix);
    math::CrossIntoFirst(matrix+8,matrix,matrix+4);
    const float y=math::StoreCalculation32(position[1]);
    unsigned x;std::memcpy(&x,position,4);
    const float z=math::StoreCalculation32(position[2]);
    matrix[13]=y;std::memcpy(matrix+12,&x,4);matrix[15]=1;matrix[14]=z;
}
}
