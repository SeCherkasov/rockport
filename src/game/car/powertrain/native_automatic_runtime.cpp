#if defined(__x86_64__)
#include "game/car/powertrain/native_automatic_runtime.h"
#include "game/car/powertrain/native_spline.h"
#include "game/car/powertrain/native_traffic.h"
#include <cstddef>
namespace nfs::car {
namespace {
template<class Engine> Engine& Owner(AutomaticTransmission* face) {
    return *reinterpret_cast<Engine*>(reinterpret_cast<unsigned char*>(face) - offsetof(Engine, transmission));
}
template<class Engine> int Current(AutomaticTransmission* face) { return Owner<Engine>(face).selectedGear; }
template<class Engine> int Count(AutomaticTransmission* face) {
    auto& engine = Owner<Engine>(face);
    return int(static_cast<const attrib::Array*>(engine.transmissionCollection.base)->count) - 1;
}
template<class Engine> void Select(AutomaticTransmission* face, int gear) {
    Engine::SelectGearEntry(face, unsigned(gear));
}
template<class Engine> AutomaticTransmissionTable Table() {
    AutomaticTransmissionTable result{};
    result.unk_00[1] = reinterpret_cast<void*>(&Current<Engine>);
    result.count = Count<Engine>;
    result.select = Select<Engine>;
    return result;
}
AutomaticTransmissionTable splineTable = Table<EngineSpline>(), trafficTable = Table<EngineTraffic>();
math::Calculation Redline(TrafficRpmMeter* face) {
    const auto* engine = reinterpret_cast<EngineTraffic*>(reinterpret_cast<unsigned char*>(face) - offsetof(EngineTraffic, torqueListener));
    // Original traffic torque slot8 is 6A2D40 (record redline), while slot4
    // is display RPM. Keep the actual slot used by ReadSpeedometer.
    return engine->simulationRecord->redlineRpm;
}
TrafficRpmMeterTable trafficTorque{{}, Redline};
} // namespace
void BindEngineNumerics(EngineSpline& engine) { engine.transmission.table = &splineTable; }
void BindEngineNumerics(EngineTraffic& engine) {
    engine.transmission.table = &trafficTable;
    engine.torqueListener.table = &trafficTorque;
}
} // namespace nfs::car
#endif
