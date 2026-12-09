#if defined(__x86_64__)
#include "game/car/powertrain/native_engine_runtime.h"
#include "game/car/powertrain/native_engine_controls.h"
#include "game/car/powertrain/native_dragster.h"
#include <bit>
#include <cstddef>
namespace nfs::car {
namespace {
using math::Calculation;
EngineRacer& FromGear(const EngineGearbox* face) {
    return *reinterpret_cast<EngineRacer*>(
        reinterpret_cast<unsigned char*>(const_cast<EngineGearbox*>(face)) - offsetof(EngineRacer, gearbox));
}
EngineRacer& FromTorque(const void* face) {
    return *reinterpret_cast<EngineRacer*>(reinterpret_cast<unsigned char*>(const_cast<void*>(face)) -
                                           offsetof(EngineRacer, torqueListener));
}
unsigned char Shifting(EngineRacer* self) { return self->shiftTimer > 0.0f; }
unsigned Select(EngineRacer* self, int gear) { return EngineRacer::SelectGearEntry(self, gear); }
unsigned SelectDragster(EngineRacer* self, int gear) {
    return EngineDragster::ShiftGearEntry(static_cast<EngineDragster*>(self), gear);
}
unsigned char Limiter(EngineRacer*) { return 1; }
unsigned char DragsterLimiter(EngineRacer* self) {
    return static_cast<EngineDragster*>(self)->heatControl->Limited() != 0;
}
Calculation Throttle(EngineRacer* self) { return self->ReadThrottle(); }
void Ecu(EngineRacer* self) { self->CutLaunchThrottle(); }
void Timers(EngineRacer* self, unsigned step) {
    EngineRacer::UpdateShiftTimersEntry(self, std::bit_cast<float>(step));
}
Calculation Torque(EngineRacer* self, float rpm) {
    return EngineRacer::EngineTorqueEntry(self, std::bit_cast<unsigned>(rpm));
}
Calculation DragTorque(EngineRacer* self, float rpm) {
    return EngineDragster::BoostedTorqueEntry(static_cast<EngineDragster*>(self),
                                              std::bit_cast<unsigned>(rpm));
}
int Request(EngineRacer* self, int gear, float rpm) {
    return EngineRacer::ShiftPotentialEntry(self, gear, rpm);
}
int DragRequest(EngineRacer* self, int gear, float rpm) {
    return EngineRacer::ChooseShift(self, gear, std::bit_cast<unsigned>(rpm));
}
RacerSimulationTable MakeTable(bool dragster) {
    RacerSimulationTable table{};
    table.isShifting = Shifting;
    table.unk_30 = reinterpret_cast<void*>(dragster ? SelectDragster : Select);
    table.hasLimiter = dragster ? DragsterLimiter : Limiter;
    table.updateEcu = Ecu;
    table.readThrottle = Throttle;
    table.updateInduction = EngineRacerDoInduction;
    table.updateNitrous = EngineRacerDoNitrous;
    table.advanceShift = Timers;
    table.requestGear = dragster ? DragRequest : Request;
    table.readTorque = dragster ? DragTorque : Torque;
    return table;
}
RacerSimulationTable racerTable = MakeTable(false), dragsterTable = MakeTable(true);
int Current(EngineGearbox* face) { return FromGear(face).selectedGear; }
int Count(EngineGearbox* face) { return int(FromGear(face).gearRatios->count) - 1; }
Calculation Speedometer(EngineGearbox* face) { return FromGear(face).ReadSpeedometer(); }
unsigned char Coupled(RacerClutchCoupling* face) {
    return FromGear(reinterpret_cast<EngineGearbox*>(face)).shiftTimer > 0.0f;
}
Calculation GearPoint(EngineGearbox* face, int index, int other) {
    auto& self = FromGear(face);
    if (index >= 1 && other > 1) {
        if (other > index)
            return self.upshiftRpm[unsigned(index)];
        if (other < index)
            return self.downshiftRpm[unsigned(index)];
    }
    return 0.0;
}
unsigned Pending(const EngineGearbox* face) { return FromGear(face).pendingRatio; }
int Grade(EngineGearbox* face) { return std::bit_cast<int>(unsigned(FromGear(face).shiftState)); }
EngineGearboxTable MakeGear() {
    EngineGearboxTable table{};
    table.current = Current;
    table.count = Count;
    table.unk_0c[1] = reinterpret_cast<void*>(&Coupled);
    table.unk_0c[3] = reinterpret_cast<void*>(&Speedometer);
    table.ratioChange = GearPoint;
    table.pendingRatio = Pending;
    table.shiftGrade = Grade;
    return table;
}
EngineGearboxTable gearTable = MakeGear();
Calculation Rpm(DragsterRpmTrack* face) { return FromTorque(face).displayRpm; }
Calculation Redline(DragsterRpmTrack* face) { return FromTorque(face).rpmLimits->maximum; }
Calculation Maximum(DragsterRpmTrack* face) { return FromTorque(face).rpmLimits->unlimitedMaximum; }
unsigned char Recovery(RacerChargePort* face) { return FromTorque(face).nitrousRecovery >= 1.0f; }
unsigned char HasNos(RacerChargePort* face) {
    auto* record = static_cast<const PowertrainNitrousRecord*>(FromTorque(face).nosRecord);
    return record->duration > 0.0f && record->boost > 0.0f;
}
Calculation Horsepower(DragsterRpmTrack* face) { return FromTorque(face).maxInductedPower; }
struct TorqueTable {
    void* values[14];
};
TorqueTable MakeTorque() {
    TorqueTable table{};
    table.values[1] = reinterpret_cast<void*>(&Rpm);
    table.values[2] = reinterpret_cast<void*>(&Redline);
    table.values[3] = reinterpret_cast<void*>(&Maximum);
    table.values[8] = reinterpret_cast<void*>(&Recovery);
    table.values[11] = reinterpret_cast<void*>(&HasNos);
    table.values[13] = reinterpret_cast<void*>(&Horsepower);
    return table;
}
TorqueTable torqueTable = MakeTorque();
EngineRacer& FromFailure(void* face) {
    return *reinterpret_cast<EngineRacer*>(static_cast<unsigned char*>(face) - offsetof(EngineRacer, rpmWobble));
}
unsigned char IsBlown(void* face) { return FromFailure(face).blown; }
void RepairRacer(void* face) { FromFailure(face).Repair(); }
void RepairDragster(void* face) { static_cast<EngineDragster&>(FromFailure(face)).Repair(); }
struct FailureTable { void* slots[6]; };
FailureTable racerFailure{{nullptr, reinterpret_cast<void*>(IsBlown),
    reinterpret_cast<void*>(EngineRacer::BlowEngineEntry), nullptr, nullptr, reinterpret_cast<void*>(RepairRacer)}};
FailureTable dragsterFailure{{nullptr, reinterpret_cast<void*>(IsBlown),
    reinterpret_cast<void*>(EngineDragster::BlowShiftBoostEntry), nullptr, nullptr, reinterpret_cast<void*>(RepairDragster)}};
DragsterTorqueFactorTable factorTable{
    nullptr, [](DragsterTorqueFactor* face) -> Calculation { return face->owner->CurrentShiftBoost(); }};
} // namespace
void BindEngineNumerics(EngineRacer& self, ShiftEventSink& events) {
    self.gearChangeTable = reinterpret_cast<EngineGearChangeTable*>(&racerTable);
    self.gearbox.table = &gearTable;
    self.torqueListener.table = reinterpret_cast<RacerChargeTable*>(&torqueTable);
    self.shiftEvents = &events;
    self.rpmWobble.table = reinterpret_cast<RacerRpmWobbleTable*>(&racerFailure);
    self.sportShiftPort.owner = &self;
}
void BindEngineNumerics(EngineDragster& self, ShiftEventSink& events) {
    BindEngineNumerics(static_cast<EngineRacer&>(self), events);
    self.gearChangeTable = reinterpret_cast<EngineGearChangeTable*>(&dragsterTable);
    self.torqueFactor.table = &factorTable;
    self.torqueFactor.owner = &self;
    self.rpmWobble.table = reinterpret_cast<RacerRpmWobbleTable*>(&dragsterFailure);
}
} // namespace nfs::car
#endif
