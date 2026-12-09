#include "native_siren_stereo.h"
#include "game/math/scalar/scalar_math.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cmath>
namespace nfs::audio {
NativeSirenStereo::NativeSirenStereo(){
    math::WithPrecision([&]<class Real>{
        using math::Calculation;
        const auto R=[](Calculation x){return math::RoundCalculation<Real>(x);};
        const auto F=[](Calculation x){return math::StoreCalculation32(x);};
        const float radians=std::bit_cast<float>(0x3c8efa35u);
        const float halfPi=std::bit_cast<float>(0x3fc90fdbu);
        for(unsigned i=0;i<256;++i){
            const float degrees=F(R(Calculation(i*256u)*0.0054931640625f));
            const bool front=degrees<=90 || degrees>=270;
            const float high=90,low=front?-90.f:270.f;
            const float position=degrees>=270?F(R(Calculation(degrees)-360)):degrees;
            const float span=F(R(R(Calculation(position)*radians)-R(Calculation(low)*radians)));
            const float whole=F(R(R(Calculation(high)*radians)-R(Calculation(low)*radians)));
            const float angle=F(R(R(Calculation(span)/whole)*halfPi));
            const float first=F(R(math::Sine_8243c5(angle)));
            const float second=F(R(math::CosineOfAngle(angle)));
            rows_[0][i]=std::uint8_t(std::lrint(F(R(Calculation(first)*255.f))));
            rows_[1][i]=std::uint8_t(std::lrint(F(R(Calculation(second)*255.f))));
        }
    });
}
std::array<float,2> NativeSirenStereo::Levels(unsigned angle)const{
    const unsigned column=(angle>>8)&255;
    return {rows_[0][column]*(1.f/255.f),rows_[1][column]*(1.f/255.f)};
}
}
