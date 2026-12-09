#pragma once
#include "game/ai/pursuit/pursuit_state_cost.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/math/calculation.h"
#include <filesystem>
#include <span>
#include <string>
#include <vector>
namespace nfs::car {struct WorldCollisionEvent;}
namespace nfs::attrib {class NativeDrivingAttributes;}
namespace nfs::ai {
struct NativePursuitCarChoice {std::string name;unsigned weight=0,selectionWeight=0;};
struct NativePursuitTimers {
    float cooldown=60,bustSpeed=0,hiddenRate=0;
    float meterFar=0,meterClose=0,meterEscape=0;
    unsigned durationPoints=0;
    float destroyedCopBonusTime=0;
};
struct NativeRoadblockTuning {
    float minimumDelay=0,chance=0,spikesChance=0,distanceScale=0,maximumDistance=0;
};
struct NativeHelicopterTuning {
    float minimumDelay=0,chance=0,retryDelay=0,fuelDuration=0,sightRange=250;
    bool attackAvailable=false;
};
enum class NativePursuitPhase { Idle, Pursuit, Cooldown, Busted, Evaded };
struct NativePursuitSnapshot {
    NativePursuitPhase phase=NativePursuitPhase::Idle;
    // Shared 4338C0 duration: advances outside state 2 (cooldown), then resumes.
    float duration=0,timeSinceSeen=-5,bustProgress=0,cooldownProgress=0,cooldownRemaining=0;
    float heat=1,escapeBias=0,pursuitMeter=0;
    unsigned bounty=0,infractions=0;
    unsigned copsDamaged=0,trafficCarsHit=0;
    unsigned roadblocksDodged=0,spikeStripsDodged=0;
    unsigned ordinaryGroundAttached=0,specialGroundAttached=0,helicoptersAttached=0;
    unsigned propertyDamageCount=0,propertyDamageTotal=0;
    bool resultReady=false;
    unsigned copsDestroyed=0;
    // 40AA00 includes 423DF0's attachment counts before collision damage.
    unsigned CostToState() const {return ComputePursuitStateCost(copsDestroyed,ordinaryGroundAttached+helicoptersAttached*8u+copsDamaged+trafficCarsHit*2u,specialGroundAttached*2u,propertyDamageTotal);}
};
// Native 443B90 task clocks. Input distances come from physical pursuit cars;
// the owner retains the result until the session consumes it once.
class NativePursuitState final {
public:
    void Start(float heat);
    void Step(float elapsed,const NativePursuitTimers&,float closestSightingAge,float nearestFlat,
              float speed,float nearest,bool locked=false,bool suppressBust=false,float hiddenRate=0);
    const NativePursuitSnapshot& Snapshot() const {return state_;}
    void ObserveHeat(float heat) {state_.heat=heat;}
    bool InfractionReporting() const {return infractionReporting_;}
    void SetInfractionReporting(bool allowed) {infractionReporting_=allowed;}
    void ReportInfraction(unsigned kind) {if(infractionReporting_)state_.infractions|=kind;}
    void RecordGroundAttachment(bool special);
    void RecordHelicopterAttachment() {++state_.helicoptersAttached;}
    void RecordDestroyedCop(unsigned authoredPoints,float bonusTime);
    void RecordTrafficClaim() {++state_.trafficCarsHit;}
    void RecordRoadblockDodge(unsigned spikes) {++state_.roadblocksDodged;state_.spikeStripsDodged+=spikes;}
    void RecordPropertyDamage(unsigned amount) {++state_.propertyDamageCount;state_.propertyDamageTotal+=amount;}
    void ObserveCopCollision(const car::WorldCollisionEvent&,bool& damagedByPerp);
    bool TakeOutcome(NativePursuitSnapshot&);
    bool EnterSafehouse();
private:
    NativePursuitSnapshot state_;
    bool infractionReporting_=true;
    unsigned observedSpeedInfractions_=0;
    float bustStep_=0,transitionDelay_=0,sinceBusted_=0,hiddenTime_=0;
    bool delayed_=false,consumed_=false;
    float destructionResetDelay_=0;
    unsigned destructionStreak_=1;
};
// Resource owner for the free-roam branch of SetHeat409060. This does not
// create police, bypass admission, or declare a pursuit to be active.
class NativePursuitPolicy final {
public:
    bool Initialize(const std::filesystem::path&,float heat,std::string& error,unsigned careerBin=14,float maximumHeat=5,bool raceLevels=false);
    bool AdvanceHeat(float elapsed,std::string& error);
    bool LeaveRace(std::string& error);
    bool IsSpecialGroundAttachment(const std::string& vehicleName) const;
    unsigned DestroyedCopPoints(const attrib::NativeDrivingAttributes&) const;
    float Heat() const {return heat_;}
    unsigned LevelKey() const {return levelKey_;}
    int PatrolCount() const {return patrolCount_;}
    unsigned PursuitAllowance() const {return pursuitAllowance_;}
    unsigned EngagementBuffer() const {return engagementBuffer_;}
    float AttachmentDelay(unsigned attached) const {return attached<3?initialAttachmentDelay_:attachmentDelay_;}
    float DetectionRange() const {return detectionRange_;}
    float NearbyRange() const {return nearbyRange_;}
    const NativePursuitTimers& Timers() const {return timers_;}
    const NativeRoadblockTuning& Roadblocks()const{return roadblocks_;}
    const NativeHelicopterTuning& Helicopter()const{return helicopter_;}
    std::span<const NativePursuitCarChoice> Cars() const {return cars_;}
    static bool CanStart(bool copsDisabled,float refreshCountdown,bool pursuitDisabled,
                         bool cinematic,bool cinematicAllows,unsigned requested);
private:
    attrib::NativeAttributeAccess attributes_;
    std::vector<NativePursuitCarChoice> cars_;
    std::vector<unsigned> specialAttachmentKeys_;
    bool raceLevels_=false;
    float heat_=1;
    float maximumHeat_=5;
    unsigned levelKey_=0;
    int patrolCount_=0;
    float detectionRange_=150,nearbyRange_=50;
    NativePursuitTimers timers_;
    NativeRoadblockTuning roadblocks_;
    NativeHelicopterTuning helicopter_;
    unsigned careerBin_=14,pursuitAllowance_=0,engagementBuffer_=0;
    float initialAttachmentDelay_=0,attachmentDelay_=0;
    math::Calculation heatDivisor_=1;
    bool SelectHeat(float,std::string&);
};
}
