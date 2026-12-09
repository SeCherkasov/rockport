#include "game/lua/bindings/native_vehicle_measurements.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/f32_nan_selection.h"
#include <bit>
#include <cmath>

namespace nfs::lua {
namespace {
template<class Real> math::Calculation LoadedOperation(float loaded,float memory,bool subtract) {
    volatile math::Calculation wide=loaded;
    const auto result=math::RoundCalculation<Real>(subtract?wide-memory:wide*memory);
    const unsigned a=std::bit_cast<unsigned>(loaded),b=std::bit_cast<unsigned>(memory);
    if ((a&0x7fffffffu)>0x7f800000u && (b&0x7fffffffu)>0x7f800000u)
        return math::Calculation(std::bit_cast<float>(math::SelectLoadedFloatNaN(a,b,0)));
    return result;
}
template<class Real> math::Calculation Add(math::Calculation a,math::Calculation b) {
    const auto result=math::RoundCalculation<Real>(a+b);
    if (std::isnan(a) && std::isnan(b)) {
        const unsigned left=std::bit_cast<unsigned>(math::StoreCalculation32(a));
        const unsigned right=std::bit_cast<unsigned>(math::StoreCalculation32(b));
        return math::Calculation(std::bit_cast<float>(math::SelectLoadedFloatNaN(left,right,0)));
    }
    return result;
}
}
math::Calculation ScriptVehicleOperations::SpeedKmh(void* object,
                                                   const VehicleMeasurementSource& source) {
    void* const body=object?source.body(source.context,object):nullptr;
    if (!body) return 0;
    const math::Calculation speed=source.speed(source.context,body);
    return math::WithPrecision([&]<class Real> {
        return math::RoundCalculation<Real>(speed*std::bit_cast<float>(0x40666666u));
    });
}
math::Calculation ScriptVehicleOperations::ForwardAlignment(void* object,void* target,
                                                            const VehicleMeasurementSource& source) {
    if (!object || !target) return 0;
    void* const body=source.body(source.context,object);
    if (!body) return 0;
    float forward[3],direction[3];
    source.forward(source.context,body,forward);
    source.direction(source.context,target,direction);
    return math::WithPrecision([&]<class Real> {
        // 6053E5..6053FF: Z, X, Y, with a rounding at each x87 operation.
        math::Calculation answer=LoadedOperation<Real>(direction[2],forward[2],false);
        answer=Add<Real>(answer,LoadedOperation<Real>(direction[0],forward[0],false));
        return Add<Real>(answer,LoadedOperation<Real>(forward[1],direction[1],false));
    });
}
math::Calculation ScriptVehicleOperations::DistanceToRuntimeObject(void* object,void* target,
                                                                  const VehicleMeasurementSource& source) {
    if (!object || !target) return 0;
    const volatile unsigned* const position=source.positionWords(source.context,object);
    const unsigned x=position[0],y=position[1],z=position[2];
    float destination[3];
    source.position(source.context,target,destination);
    return math::WithPrecision([&]<class Real> {
        const auto r=[](math::Calculation value) {return math::RoundCalculation<Real>(value);};
        const auto dx=LoadedOperation<Real>(std::bit_cast<float>(x),destination[0],true);
        const auto dy=LoadedOperation<Real>(std::bit_cast<float>(y),destination[1],true);
        const auto dz=LoadedOperation<Real>(std::bit_cast<float>(z),destination[2],true);
        auto squared=Add<Real>(r(dz*dz),r(dx*dx));
        squared=Add<Real>(squared,r(dy*dy));
        // 60ABF2 publishes binary32 before the separate FSQRT leaf.
        return math::SquareRootRaw(math::StoreCalculation32(squared));
    });
}
int InvokeVehicleMeasurement(numeric::Stack& stack,const VehicleMeasurementBinding& binding,
                            const VehicleMeasurementSource& source) {
    const auto function=binding.function(binding.context);
    void* const object=binding.simulationObject(binding.context,0);
    math::Calculation answer;
    if (function==VehicleMeasurement::SpeedKmh)
        answer=ScriptVehicleOperations::SpeedKmh(object,source);
    else {
        void* const target=binding.object(binding.context,1);
        answer=function==VehicleMeasurement::ForwardAlignment?
            ScriptVehicleOperations::ForwardAlignment(object,target,source):
            ScriptVehicleOperations::DistanceToRuntimeObject(object,target,source);
    }
    auto& live=*static_cast<volatile numeric::Stack*>(&stack);
    auto* const top=static_cast<volatile numeric::Value*>(live.top);
    top->payload=std::bit_cast<unsigned>(math::StoreCalculation32(answer));
    top->kind=3;
    live.top=live.top+1;
    return 1;
}
}
