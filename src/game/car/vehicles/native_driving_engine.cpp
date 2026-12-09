#include "game/car/vehicles/native_driving_engine.h"
#include "game/car/powertrain/native_engine_runtime.h"
#include "game/car/powertrain/native_automatic_runtime.h"
#include "game/car/powertrain/native_engine_controls.h"
#include "game/car/suspension/suspension_wheel.h"
#include "game/car/suspension/wheel_force_values.h"
#include "game/sim/clock.h"
#include "game/math/precision_arithmetic.h"
#include <algorithm>
#include <bit>
#include <cmath>

namespace nfs::car {
std::optional<DrivingSoundEngine> NativeDrivingEngine::SoundPublication() const {
    if(traffic_||!engine_.rpmLimits)return {};
    return DrivingSoundEngine{engine_.displayRpm,engine_.rpmLimits->minimum,
        engine_.rpmLimits->maximum,input_.shiftTimerScale};
}
bool NativeDrivingEngine::HasInduction() const {
    return !traffic_ && engine_.nosCollection.base && InductionState(&engine_.nosCollection)!=0;
}
RacerSimulationOwnerTable NativeDrivingEngine::ownerTable_ = [] {
    RacerSimulationOwnerTable table{};
    table.blocked = [](RacerSimulationOwner* face) -> unsigned char {
        const auto* owner=static_cast<Port<RacerSimulationOwner>*>(face)->owner;
        return owner->staging_||owner->dragLaunchLocked_;
    };
    table.lean = [](RacerSimulationOwner*) -> math::Calculation { return 0; };
    table.speed = [](RacerSimulationOwner* face) -> math::Calculation {
        const auto& state=static_cast<Port<RacerSimulationOwner>*>(face)->owner->body_;
        return math::WithPrecision([&]<class Real>()->math::Calculation {
            return std::sqrt(Real(state.linearVelocity[0])*state.linearVelocity[0]+
                Real(state.linearVelocity[1])*state.linearVelocity[1]+
                Real(state.linearVelocity[2])*state.linearVelocity[2]);
        });
    };
    table.mode = [](RacerSimulationOwner* face) -> std::uintptr_t {
        return reinterpret_cast<std::uintptr_t>(static_cast<Port<RacerSimulationOwner>*>(face)->owner->tunings_);
    };
    // EngineTorque's owner interface observes the same mode through +58.
    table.unk_2c[11] = reinterpret_cast<void*>(+[](RacerTorqueModeSource*) -> int { return 0; });
    return table;
}();
RacerControlSourceTable NativeDrivingEngine::controlTable_ = [] {
    RacerControlSourceTable table{};
    table.record = [](RacerControlSource* face) -> RacerControlRecord* {
        return &static_cast<Port<RacerControlSource>*>(face)->owner->input_;
    };
    table.canDecideShift = [](RacerControlSource* face) -> unsigned char {
        return !static_cast<Port<RacerControlSource>*>(face)->owner->manual_;
    };
    return table;
}();
RacerWheelSetTable NativeDrivingEngine::wheelTable_ = [] {
    RacerWheelSetTable table{};
    table.kind = [](RacerWheelSet*) { return 4; };
    table.grounded = [](RacerWheelSet* face, int index) -> unsigned char {
        const auto& words = static_cast<Port<RacerWheelSet>*>(face)->owner->wheels_[index];
        return reinterpret_cast<const wheel_forces::Wheel*>(words.data())->compression.value > 0;
    };
    table.load = [](RacerWheelSet* face, int index) -> math::Calculation {
        const auto& words = static_cast<Port<RacerWheelSet>*>(face)->owner->wheels_[index];
        const auto* owner=static_cast<Port<RacerWheelSet>*>(face)->owner;
        return std::bit_cast<float>(words[(owner->simpleWheels_?0xe8:0xf0)/4]);
    };
    table.count = [](RacerWheelSet* face) {
        return int(static_cast<Port<RacerWheelSet>*>(face)->owner->loadedWheels_);
    };
    table.angularVelocity = [](RacerWheelSet* face, int index) -> math::Calculation {
        const auto& words = static_cast<Port<RacerWheelSet>*>(face)->owner->wheels_[index];
        // Simple ISuspension +50 is the direct D0 getter (6AC1C0).
        if(static_cast<Port<RacerWheelSet>*>(face)->owner->simpleWheels_)
            return std::bit_cast<float>(words[0xd0/4]);
        // ISuspension::GetWheelAngularVelocity (68E570) distinguishes
        // locked, slipping and freely rolling tyres.
        if ((words[0x134/4] & 0xffu) != 0) return 0;
        const auto& wheel = *reinterpret_cast<const wheel_forces::Wheel*>(words.data());
        if (!(wheel.compression.value > 0) || std::bit_cast<float>(words[0x110/4]) < 1)
            return wheel.spin.value;
        return math::WithPrecision([&]<class Real>() -> math::Calculation {
            return Real(wheel.freeState.value) / wheel.placementInput.value;
        });
    };
    table.setAngularVelocity = [](RacerWheelSet* face, int index, float value) {
        auto& words = static_cast<Port<RacerWheelSet>*>(face)->owner->wheels_[index];
        words[0xd0/4]=std::bit_cast<unsigned>(value);
    };
    return table;
}();
EngineShiftDriverTable NativeDrivingEngine::driverTable_ = [] {
    EngineShiftDriverTable table{};
    table.unk_00[8] = reinterpret_cast<void*>(+[](DragsterHeatDriver*) -> DragsterHeatSubject* { return nullptr; });
    table.canGrade = [](EngineShiftDriver*) -> unsigned char { return 1; };
    return table;
}();
NativeDrivingEngine::NativeDrivingEngine(RigidBodyState& body,
    std::array<std::array<unsigned, 0x60>, 4>& wheels, const volatile unsigned& loadedWheels)
    : body_(body), wheels_(wheels), loadedWheels_(loadedWheels) {
    owner_.table = &ownerTable_; owner_.owner = this;
    controls_.table = &controlTable_; controls_.owner = this;
    wheelSet_.table = &wheelTable_; wheelSet_.owner = this;
    driver_.table = &driverTable_;
    shifts_ = {this, [](void* context, const ShiftEventPayload& event) {
        static_cast<NativeDrivingEngine*>(context)->events_.push_back(event);
    }};
    ratings_.context = this;
    ratings_.copyVehicle = [](void* context, void*, PowertrainCollection* out) {
        *out = static_cast<NativeDrivingEngine*>(context)->collections_.vehicle;
    };
    ratings_.openCurve = [](void* context, const PowertrainCollection*, unsigned key,
                           PowertrainCollection* out) {
        const auto& data = static_cast<NativeDrivingEngine*>(context)->collections_;
        // Engine and induction RefKey values used by native 691ED0.
        *out = key == 0xf1f5fbc7u ? data.engine : data.induction;
    };
    ratings_.openDefaultInduction = [](void* context, PowertrainCollection* out) {
        *out = static_cast<NativeDrivingEngine*>(context)->collections_.induction;
    };
    ratings_.release = [](void*, PowertrainCollection*) {};
}
void NativeDrivingEngine::Initialize(const Collections& collections, unsigned key, bool traffic, bool simpleWheels) {
    collections_ = collections;
    traffic_ = traffic;
    simpleWheels_ = simpleWheels;
    if (traffic_) {
        // EngineTraffic 6A3480 consumes the actual four wheel speeds and the
        // body up vector through these native interfaces.
        static TrafficEngineSourceTable sourceTable = [] {
            TrafficEngineSourceTable table{};
            table.record = [](TrafficEngineSource* p) {
                return &static_cast<Port<TrafficEngineSource>*>(p)->owner->trafficInput_;
            };
            return table;
        }();
        static TrafficEngineBodyTable bodyTable = [] {
            TrafficEngineBodyTable table{};
            table.readProbe = [](TrafficEngineBody* p, float* out) {
                const auto& body=static_cast<Port<TrafficEngineBody>*>(p)->owner->body_;
                for(unsigned i=0;i<3;++i) out[i]=body.basis[4+i];
            };
            return table;
        }();
        static TrafficEngineVehicleTable vehicleTable = [] {
            TrafficEngineVehicleTable table{};
            table.body = [](TrafficEngineVehicle* p) -> TrafficEngineBody* {
                return &static_cast<Port<TrafficEngineVehicle>*>(p)->owner->trafficBody_;
            };
            return table;
        }();
        trafficSource_.table=&sourceTable;trafficSource_.owner=this;
        trafficBody_.table=&bodyTable;trafficBody_.owner=this;
        trafficVehicle_.table=&vehicleTable;trafficVehicle_.owner=this;
        trafficWheelTable_[2]=reinterpret_cast<void*>(+[](TrafficEngineOwner*) {return 4;});
        trafficWheelTable_[20]=reinterpret_cast<void*>(+[](TrafficEngineOwner* p,int wheel)->math::Calculation {
            const auto& words=static_cast<Port<TrafficEngineOwner>*>(p)->owner->wheels_[wheel];
            return std::bit_cast<float>(words[0xd0/4]);
        });
        trafficWheels_.table=reinterpret_cast<TrafficEngineOwnerTable*>(trafficWheelTable_.data());
        trafficWheels_.owner=this;
        BindEngineNumerics(trafficEngine_);
        trafficEngine_.simulationVehicle=&trafficVehicle_;
        trafficEngine_.simulationSource=&trafficSource_;
        trafficEngine_.simulationOwner=&trafficWheels_;
        trafficEngine_.engineCollection=collections.engine;
        trafficEngine_.transmissionCollection=collections.transmission;
        trafficEngine_.inductionCollection=collections.tires;
        trafficEngine_.ratingServices=&ratings_;
        trafficEngine_.constructionOwner=this;
        trafficEngine_.Reset();
        return;
    }
    engine_.engineCollection = collections.engine;
    engine_.transmissionCollection = collections.transmission;
    engine_.inductionCollection = collections.tires;
    engine_.nosCollection = collections.induction;
    engine_.tireCollection = collections.nitrous;
    engine_.simulationOwner = &owner_;
    engine_.shiftDriver = &driver_;
    driver_.ownerKey = key;
    engine_.controlSource = &controls_;
    engine_.wheelSet = &wheelSet_;
    engine_.ratingServices = &ratings_;
    BindEngineNumerics(static_cast<EngineRacer&>(engine_), shifts_);
    engine_.ResetRuntimeState();
    // EngineRacer::SelectConstructionTireMode (6B3AF3..6B3B01) starts an
    // installed nitrous system full; ResetRuntimeState does not set charge.
    const auto* nitrous=static_cast<const PowertrainNitrousRecord*>(collections.nitrous.base);
    engine_.nitrousCharge=nitrous && nitrous->duration>0.f ? 1.f : 0.f;
}
void NativeDrivingEngine::EnableDragster(bool enabled,bool human) {
    if(traffic_)return;
    dragster_=enabled;dragHuman_=human;
    if(enabled) {
        // EngineDragster6B3B30 retains EngineRacer's body/wheel/attribute
        // interfaces and replaces only the numerical engine protocol.
        BindEngineNumerics(engine_,shifts_);
        engine_.shiftGradeWheels=&wheelSet_;
        engine_.ResetShiftBoost();engine_.Repair();
        if(human)manual_=true;
    } else BindEngineNumerics(static_cast<EngineRacer&>(engine_),shifts_);
}
void NativeDrivingEngine::MatchRoadSpeed(float metresPerSecond) {
    // The pursuit vehicles use EngineRacer. Their transmission speed setter
    // is MatchRoadSpeed6A0890; traffic engines retain their own speed flow.
    if (traffic_) return;
    engine_.ResetRuntimeState();
    const unsigned speedWord = std::bit_cast<unsigned>(metresPerSecond);
    volatile unsigned pendingSpeed = speedWord;
    const int gear = engine_.MatchGear(pendingSpeed);
    EngineGearArguments arguments{speedWord, static_cast<unsigned>(gear)};
    engine_.selectedGear = gear;
    math::WithPrecision([&]<class Real>() {
        const Real rpm = engine_.GuessRPM(arguments);
        engine_.displayRpmBits = std::bit_cast<unsigned>(float(rpm));
        const Real angular = rpm * Real(std::bit_cast<float>(0x3dd67750u));
        engine_.angularVelocity = float(angular);
        engine_.wheelAngularVelocity = float(angular);
    });
    if (engine_.simulationClutch.mode == 2) {
        engine_.simulationClutch.mode = 0;
        engine_.simulationClutch.remainingTime.bits = 0;
        engine_.simulationClutch.duration.bits = 0;
    }
}

void NativeDrivingEngine::ShiftPlayerGear(int gear) {
    // ITransmission::Shift (6AF440) publishes the result of the engine's
    // own selector, including drag grades and EPlayerShift.
    if(traffic_)trafficEngine_.transmission.Select(gear);
    else EngineRacer::CommitGearEntry(&engine_,gear,0);
}

void NativeDrivingEngine::PublishPlayerControls(const DrivingControls& controls) {
    input_.shiftTimerScale=controls.throttle;
    input_.nitrousLevel=controls.nitrous?1:0;
}
void NativeDrivingEngine::PreparePlayerShift(int direction,bool afterDynamics) {
    dragLaunchLocked_=false;
    // A pre-dynamics Fetch owns the forthcoming Step's notices. Post-dynamics
    // Fetch appends to this Step's notices; the next Step retires that batch.
    if(!afterDynamics)events_.clear();
    playerInputPrepared_=!afterDynamics;
    if(!direction || traffic_ || engine_.selectedGear==0)return;
    const int current=engine_.selectedGear;
    const int target=std::clamp(current+direction,1,engine_.gearbox.Count());
    if(target==current || (staging_ && target>2))return;
    // InputPlayer::ShiftBy (69CE20) selects the sport-shift interface only
    // under automatic transmission. The manual path can select neutral.
    if(manual_)ShiftPlayerGear(target);
    else engine_.RequestSportShift(target);
}

void NativeDrivingEngine::Step(float dt, const DrivingControls& controls,bool launchLocked) {
    if(!playerInputPrepared_)events_.clear();
    playerInputPrepared_=false;
    dragLaunchLocked_=dragster_&&launchLocked;
    if(traffic_) {
        trafficInput_.throttleBits=std::bit_cast<unsigned>(controls.throttle);
        volatile unsigned step=std::bit_cast<unsigned>(dt);
        trafficEngine_.Simulate(step);
        return;
    }
    // The actual control packet exposes throttle at +14 and NOS at +21.
    input_.shiftTimerScale = controls.throttle;
    input_.nitrousLevel = controls.nitrous&&!dragLaunchLocked_ ? 1 : 0;
    if (controls.shift&&!dragLaunchLocked_)
        engine_.RequestSportShift(engine_.selectedGear + controls.shift);
    volatile unsigned step = std::bit_cast<unsigned>(dt);
    // 6AF740 already calls 6AF670 before solving torque and requesting the
    // next gear. Preserve that single shift decision for this simulation step.
    if(dragster_)engine_.Simulate(step);
    else engine_.EngineRacer::Simulate(step);
}
float NativeDrivingEngine::MaximumSpeed() {
    if(traffic_) {
        const unsigned top=trafficEngine_.transmissionRecord->gearRatios.count-1;
        return float(DrivetrainSpeedometerRead(&trafficEngine_.transmissionCollection,
            &trafficEngine_.engineCollection,&trafficEngine_.inductionCollection,
            std::bit_cast<unsigned>(float(trafficEngine_.simulationRecord->redlineRpm)),top,0));
    }
    const unsigned top = unsigned(engine_.gearbox.Count());
    return float(DrivetrainSpeedometerRead(&engine_.transmissionCollection, &engine_.engineCollection,
        &engine_.inductionCollection, std::bit_cast<unsigned>(float(engine_.rpmLimits->maximum)), top, 0));
}
void NativeDrivingEngine::SelectGear(int gear) {
    if(traffic_) trafficEngine_.transmission.Select(gear);
    else {volatile int requested=gear;engine_.SelectGear(requested);}
}
bool NativeDrivingEngine::Sabotage(float delay) {
    // Sabotage691CE0: the existing RPM wobble task owns the countdown and
    // publishes EngineBlown when its deadline is reached. No separate timer.
    if(traffic_||!(engine_.wobbleEndTime<=0)||!(delay>0.000001f)||engine_.blown)return false;
    engine_.wobbleEndTime=math::WithPrecision([&]<class Real>() {
        return float(math::RoundCalculation<Real>(math::Calculation(sim::SimulationClock::ElapsedSeconds())+delay));
    });
    return true;
}
} // namespace nfs::car
