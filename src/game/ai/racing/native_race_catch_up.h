#pragma once
#include "game/ai/controllers/pid_error.h"
#include "game/race/status/catch_up_runtime.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/math/sampling/sample_table.h"
#include <array>
#include <string>

namespace nfs::ai {
// AIPerpVehicle's history and callback-visible outputs belong to one racer.
class NativeRaceCatchUpHistory final {
public:
    NativeRaceCatchUpHistory()=default;
    void Initialize();
    ~NativeRaceCatchUpHistory();
    NativeRaceCatchUpHistory(const NativeRaceCatchUpHistory&)=delete;
    NativeRaceCatchUpHistory& operator=(const NativeRaceCatchUpHistory&)=delete;
    float Factor(float baseSkill)const;
    float Weight()const{return weight_;}
private:
    friend class NativeRaceCatchUp;
    PidError error_{};
    float phase_=0,first_=0,weight_=0;
    bool initialized_=false;
};
// Session settings are bound to the actual selected gameplay collection.
class NativeRaceCatchUp final {
public:
    bool Initialize(const attrib::NativeAttributeAccess&,unsigned collectionKey,
                    bool career,bool enabled,float rating,unsigned raceType,std::string&);
    void Update(NativeRaceCatchUpHistory&,float elapsed,float ownCompletion,
                float averagePlayerCompletion,float raceLength,bool racing,bool simple,
                bool playerPerformanceValid,float playerPerformance,float baseSkill);
private:
    struct Settings {
        bool curveOverride=false,opponentOverride=false,enabled=false;
        int band=0;
    } settings_;
    struct Curve {std::array<float,3> samples{};math::SampleTable table{};};
    int mode_=0;
    unsigned raceType_=0;
    void* subject_=nullptr;
    race::CatchUpState state_{};
    std::array<float,3> bands_{};
    Curve positive_,negative_;
};
}
