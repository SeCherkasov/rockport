#include "game/car/physics/world_collision_numerics.h"
#include "game/math/legacy/lengthof.h"
#include "game/ai/pursuit/native_pursuit_policy.h"
#include "game/attrib/images/native_driving_attributes.h"
#include <cstring>
#include "game/math/scalar/integer_conversion.h"
#include "game/math/precision_arithmetic.h"
#include "core/hash.h"
#include <bit>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <sstream>
namespace nfs::ai {
bool NativePursuitPolicy::Initialize(const std::filesystem::path& root,float heat,std::string& error,unsigned careerBin,float maximumHeat,bool raceLevels) {
    if(!std::isfinite(heat)){error="nonfinite perpetrator heat";return false;}
    NativePursuitPolicy next;
    if(!std::isfinite(maximumHeat)||maximumHeat<1){error="invalid pursuit heat ceiling";return false;}
    next.maximumHeat_=maximumHeat;
    next.raceLevels_=raceLevels;
    if(!next.attributes_.image.Load(root/"GLOBAL/attributes.bin","db",error))return false;
    next.careerBin_=std::min(careerBin,14u);
    const auto rolesPath=root.parent_path()/"assets/manifests/pursuit-cost-roles.txt";
    std::ifstream roles(rolesPath);
    if(!roles){error="cannot open pursuit attachment roles: "+rolesPath.string();return false;}
    std::string line;
    while(std::getline(roles,line)) {
        if(const auto comment=line.find('#');comment!=std::string::npos)line.resize(comment);
        std::istringstream row(line);
        std::string name,extra;
        if(!(row>>name))continue;
        if(row>>extra){error="invalid pursuit attachment role: "+line;return false;}
        next.specialAttachmentKeys_.push_back(nfs::HashString(name.c_str()));
    }
    if(roles.bad()){error="cannot read pursuit attachment roles: "+rolesPath.string();return false;}
    if(!next.SelectHeat(heat,error))return false;

    *this=std::move(next);error.clear();return true;
}
bool NativePursuitPolicy::SelectHeat(float heat,std::string& error) {
    const auto* escalation=attributes_.image.Find(0xd6d4330bu,0xeec2271au);
    if(!escalation){error="missing default pursuit escalation";return false;}
    // SetHeat409060 selects the race table in phase 1 for an ordinary race.
    const auto index=unsigned(math::IntegerConversion::ToInt32(heat))-1u;
    const auto reference=attributes_.Value(*escalation,raceLevels_?0x2283ecafu:0xd4b0cc11u,index);
    if(!attributes_.image.Range(reference,12)){error="heat has no authored pursuit level";return false;}
    const auto owner=attributes_.image.Word(reference),key=attributes_.image.Word(reference+4);
    const auto* level=attributes_.image.Find(owner,key);
    if(!level||owner!=0x551e22b3u){error="missing authored pursuit level";return false;}
    patrolCount_=std::bit_cast<int>(attributes_.Number(*level,0x24f7a1bcu)); // DesiredPatrolCount4314C0.
    const auto base=level->base;
    if(!attributes_.image.Range(base,0xbc)){error="incomplete pursuit level timers";return false;}
    pursuitAllowance_=attributes_.image.Word(base+0x70);
    engagementBuffer_=attributes_.image.Word(base+0x9c);
    initialAttachmentDelay_=std::bit_cast<float>(attributes_.Number(*level,0x9bf0f433u));
    attachmentDelay_=std::bit_cast<float>(attributes_.image.Word(base+0x80));
    if(!std::isfinite(initialAttachmentDelay_)||initialAttachmentDelay_<0||!std::isfinite(attachmentDelay_)||attachmentDelay_<0){error="invalid authored pursuit attachment delays";return false;}
    timers_.cooldown=std::bit_cast<float>(attributes_.image.Word(base+0x90));
    timers_.hiddenRate=std::bit_cast<float>(attributes_.Number(*level,0x7fcee250u));
    timers_.durationPoints=attributes_.image.Word(base+0x88);
    timers_.destroyedCopBonusTime=std::bit_cast<float>(attributes_.Number(*level,0xbef78612u));
    timers_.bustSpeed=std::bit_cast<float>(attributes_.Number(*level,0x769e8d9eu))*.2777778f;
    timers_.meterFar=std::bit_cast<float>(attributes_.Number(*level,0x8ce3219fu));
    timers_.meterClose=std::bit_cast<float>(attributes_.Number(*level,0xeda0e29cu));
    timers_.meterEscape=std::bit_cast<float>(attributes_.image.Word(base+0xb0));
    const auto scale=attributes_.Value(*level,0x80deb840u,careerBin_);
    if(!attributes_.image.Range(scale,4)){error="missing authored career heat escalation scale";return false;}
    heatDivisor_=math::WithPrecision([&]<class Real>(){
        return math::RoundCalculation<Real>(math::Calculation(std::bit_cast<float>(attributes_.image.Word(base+0x78)))*std::bit_cast<float>(attributes_.image.Word(scale)));
    });
    if(!(heatDivisor_>0)||!std::isfinite(heatDivisor_)){error="invalid authored career heat escalation time";return false;}
    if(!(timers_.cooldown>7)||!std::isfinite(timers_.cooldown)||!std::isfinite(timers_.bustSpeed)){
        error="invalid authored pursuit task timers";return false;
    }
    detectionRange_=150;nearbyRange_=50;
    if(attributes_.image.Range(base,0xbc)) {
        const float range=std::bit_cast<float>(attributes_.image.Word(base+0xb0));
        if(range>0) {
            detectionRange_=range;
            nearbyRange_=std::bit_cast<float>(attributes_.image.Word(base+0xb8));
        }
    }
    if(!attributes_.image.Range(base,8)){error="missing pursuit car array";return false;}
    const unsigned count=attributes_.image.Word(base)>>16;
    const auto header=attributes_.image.Word(base+4);
    const unsigned stride=header&65535,data=8+((header>>28)&8);
    if(stride!=24||!attributes_.image.Range(base+data,std::size_t(count)*stride)){error="invalid pursuit car array";return false;}
    cars_.clear();
    for(unsigned i=0;i<count;++i) {
        const auto row=base+data+std::size_t(i)*stride;
        const auto name=attributes_.image.String(attributes_.image.Pointer(row+12));
        if(name.empty()){error="missing authored pursuit car name";return false;}
        cars_.push_back({name,attributes_.image.Word(row+16),attributes_.image.Word(row+20)});
    }
    heat_=heat;levelKey_=key;
    // SetHeat4092B9 selects pursuitsupport independently of the level.
    // RequestRoadblock419500 reads its minimum elapsed time, then the live
    // level's fixed chance (5C), range scale (68) and maximum distance (C0).
    const auto supportRef=attributes_.Value(*escalation,raceLevels_?0xe5332008u:0xf3918f68u,index);
    const auto* support=attributes_.image.Find(attributes_.image.Word(supportRef),attributes_.image.Word(supportRef+4));
    helicopter_={};
    helicopter_.sightRange=std::bit_cast<float>(attributes_.image.Word(base+0x50));
    helicopter_.fuelDuration=std::bit_cast<float>(attributes_.image.Word(base+0x6c));
    helicopter_.retryDelay=std::bit_cast<float>(attributes_.image.Word(base+0x74));
    helicopter_.chance=std::bit_cast<float>(attributes_.Number(*level,0x3f11fbfcu));
    if(support) {
        helicopter_.minimumDelay=std::bit_cast<float>(attributes_.Number(*support,0xe4e4bc48u));
        // AirSupportAvailability4195F0 scans every authored support option,
        // not the pursuit vehicle roster: kind2 allows the skid maneuver.
        unsigned count=0;attributes_.Value(*support,0x3c6dbcb3u,0,&count);
        for(unsigned i=0;i<count;++i)
            helicopter_.attackAvailable|=attributes_.Number(*support,0x3c6dbcb3u,i)==2;
    }
    roadblocks_={};
    if(support)roadblocks_.minimumDelay=std::bit_cast<float>(attributes_.Number(*support,0xe4e4bc48u));
    roadblocks_.chance=std::bit_cast<float>(attributes_.image.Word(base+0x5c));
    roadblocks_.distanceScale=std::bit_cast<float>(attributes_.image.Word(base+0x68));
    roadblocks_.maximumDistance=std::bit_cast<float>(attributes_.image.Word(base+0xc0));
    roadblocks_.spikesChance=std::bit_cast<float>(attributes_.Number(*level,0x5a318af6u));
    error.clear();return true;
}
bool NativePursuitPolicy::LeaveRace(std::string& error) {
    // SetHeat409060 observes RaceStatus::racePhase, cleared by SetRoaming.
    // Change the tuning table without retiring the active pursuit or its heat.
    raceLevels_=false;
    maximumHeat_=5;
    return SelectHeat(heat_,error);
}
bool NativePursuitPolicy::AdvanceHeat(float elapsed,std::string& error) {
    // 443D3E: one FSTP32 after elapsed/(heatTime*bucketScale), then the
    // ordinary free-roam heat range from InitializeHeatRange (442D00).
    const float grown=math::WithPrecision([&]<class Real>(){
        const auto delta=math::RoundCalculation<Real>(math::Calculation(elapsed)/heatDivisor_);
        return float(math::RoundCalculation<Real>(delta+heat_));
    });
    const float heat=std::clamp(grown,1.f,maximumHeat_);
    if(math::IntegerConversion::ToInt32(heat)!=math::IntegerConversion::ToInt32(heat_))return SelectHeat(heat,error);
    heat_=heat;error.clear();return true;
}
bool NativePursuitPolicy::CanStart(bool copsDisabled,float refreshCountdown,bool pursuitDisabled,
                                  bool cinematic,bool cinematicAllows,unsigned requested) {
    // CanStartPursuit410E20: the request byte bypasses only the ordinary
    // cops-disabled gate and asks a live cinematic for its own permission.
    requested&=255;
    if(copsDisabled&&!requested)return false;
    if(refreshCountdown>0||pursuitDisabled)return false;
    return !cinematic||(requested&&cinematicAllows);
}
void NativePursuitState::Start(float heat) {
    const bool reporting=infractionReporting_;
    *this={};infractionReporting_=reporting;state_.phase=NativePursuitPhase::Pursuit;state_.heat=heat;
}
bool NativePursuitPolicy::IsSpecialGroundAttachment(const std::string& vehicleName) const {
    // 423DF0 compares the actual pvehicle name against its special roles.
    const auto key=nfs::HashString(vehicleName.c_str());
    return std::find(specialAttachmentKeys_.begin(),specialAttachmentKeys_.end(),key)!=specialAttachmentKeys_.end();
}
unsigned NativePursuitPolicy::DestroyedCopPoints(const attrib::NativeDrivingAttributes& attributes) const {
    // AIVehicle43A9A0 owns the pvehicle's aivehicle reference; 418F30
    // indexes RepPointsForDestroying with the current integer heat.
    const auto word=[](std::span<const unsigned char> bytes,unsigned offset=0) {
        unsigned value=0;
        if(bytes.size()>=offset+4)std::memcpy(&value,bytes.data()+offset,4);
        return value;
    };
    const auto& vehicle=attributes.Record(attrib::ReferenceKey::Vehicle);
    const auto reference=attributes.Value(vehicle.owner,vehicle.key,0x22515733u);
    const auto owner=word(reference),key=word(reference,4);
    return word(attributes.Value(owner,key,0xc07c8040u,
        unsigned(math::IntegerConversion::ToInt32(heat_))));
}
void NativePursuitState::RecordDestroyedCop(unsigned authoredPoints,float bonusTime) {
    // IncNumCopsDestroyed418F30 / ApplyDestroyedVehicleScore418F59.
    // 4094C0 contributes authored points times streak to pending bounty.
    if(destructionResetDelay_>0) {
        if(std::bit_cast<int>(destructionStreak_)<3)++destructionStreak_;
    } else {
        destructionResetDelay_=0;
        destructionStreak_=1;
    }
    const unsigned award=authoredPoints*destructionStreak_;
    destructionResetDelay_=bonusTime;
    state_.bounty+=award;
    ++state_.copsDestroyed;
}
void NativePursuitState::RecordGroundAttachment(bool special) {
    // Keep 423DF0's cumulative attachment counts across retire/respawn.
    if(special)++state_.specialGroundAttached;
    else ++state_.ordinaryGroundAttached;
}

void NativePursuitState::Step(float dt,const NativePursuitTimers&t,float closestSightingAge,float flat,
                            float speed,float nearest,bool locked,bool suppressed,float hiddenRate) {
    math::WithPrecision([&]<class Real>() {
    auto&s=state_;
    if(s.phase==NativePursuitPhase::Idle||s.phase==NativePursuitPhase::Evaded)return;
    // AdvanceTaskTimers443E41 stores the destruction streak deadline even
    // during cooldown; a later destruction restarts its authored interval.
    destructionResetDelay_=float(math::RoundCalculation<Real>(math::Calculation(destructionResetDelay_)-dt));
    // 443B90's separate cooldown task integrates the previous pursuit-task
    // step; every stored timer is rounded to binary32 as in the original.
    s.bustProgress=std::max(float(math::Calculation(s.bustProgress)+bustStep_),0.f);
    const float old=s.duration;
    // 443CAF..443CF1 advances duration before outcome handling. Only
    // state2 (cooldown) skips it; state3 keeps accumulating after the bust.
    if(s.phase!=NativePursuitPhase::Cooldown)
        s.duration=float(math::Calculation(s.duration)+dt);
    if(s.phase==NativePursuitPhase::Busted){
        // 444588 updates the next cooldown-task step on every busted tick.
        // This tick already integrated the step left by the preceding task.
        bustStep_=float(math::Calculation(dt)*.25f);
        const bool over=sinceBusted_>3.f;
        const auto since=math::RoundCalculation<Real>(math::Calculation(dt)+sinceBusted_);
        sinceBusted_=float(since);
        // 44475D stores without popping; 444765 compares the retained sum.
        if(!over&&since>3.f)s.resultReady=true;
        return;
    }
    // PlayerHudUpdate::Finish (6F218A) reports speeding within 25 metres.
    if(nearest<25.f) {
        // 6E9830/60/90 retain the observation even when 5FDDA0 rejects it.
        const unsigned observed=(speed>67.f?0x02u:0u)|(speed>89.4f?0x04u:0u)|
                                (speed>80.5f?0x01u:0u);
        ReportInfraction(observed & ~observedSpeedInfractions_);
        observedSpeedInfractions_=observed;
    }
    // 444400 uses the support flag left by the preceding evasion update.
    const bool previousSupport=s.timeSinceSeen<7;
    if(previousSupport && int(math::RoundCalculation<Real>(math::Calculation(old)*.1f))!=int(math::RoundCalculation<Real>(math::Calculation(s.duration)*.1f)))s.bounty+=t.durationPoints; // 44455A.
    transitionDelay_=float(math::Calculation(transitionDelay_)+dt);
    s.timeSinceSeen=float(math::Calculation(s.timeSinceSeen)+dt);
    // SurveyTaskVehicles (44411A) takes the minimum with each cop's clock.
    // The pursuit starts at -5 seconds, even if the first cop already sees it.
    s.timeSinceSeen=std::min(s.timeSinceSeen,closestSightingAge);
    const bool groundSupport=s.timeSinceSeen<7;
    const math::Calculation rate=previousSupport&&(locked||speed<t.bustSpeed)&&flat<(locked?90:15)?(locked?1.:.25):-.5;
    bustStep_=suppressed?0:float(math::Calculation(dt)*rate);
    if(s.bustProgress>5){s.phase=NativePursuitPhase::Busted;s.cooldownProgress=0;return;}
    if(groundSupport)hiddenTime_=0;
    else hiddenTime_=float(math::Calculation(hiddenTime_)+math::RoundCalculation<Real>(math::Calculation(hiddenRate)*dt));
    const float evade=float(math::Calculation(hiddenTime_)+s.timeSinceSeen);
    if(s.timeSinceSeen>7){
        const auto share=math::RoundCalculation<Real>(math::Calculation(evade)/t.cooldown);
        s.cooldownProgress=float(share);
        if(!delayed_){
            s.cooldownProgress=0;
            if(transitionDelay_>2.5f){transitionDelay_=0;delayed_=true;s.phase=NativePursuitPhase::Cooldown;ReportInfraction(0x40);}
        }else if(share<.05f)s.cooldownProgress=.05f;
        else if(share>=1){s.cooldownProgress=1;s.phase=NativePursuitPhase::Evaded;s.resultReady=true;}
    }else if(delayed_){
        s.cooldownProgress=std::max(float(math::Calculation(s.cooldownProgress)*.93f),.05f);
        if(transitionDelay_>2.5f){transitionDelay_=0;delayed_=false;s.phase=NativePursuitPhase::Pursuit;}
    }else s.cooldownProgress=0;
    // UpdateTaskEvasion444A1F..444C01 publishes the signed distance/speed
    // bias; TimeUntilBusted40AEC0 combines it with the five-second bust clock.
    using Wide=math::Calculation;
    const auto round=[](Wide v){return math::RoundCalculation<Real>(v);};
    if(s.timeSinceSeen>7)s.escapeBias=-1;
    else if(s.timeSinceSeen>.29f) {
        const Wide bias=round(-.5f-round(Wide(s.timeSinceSeen)*.071428575f));
        s.escapeBias=bias>-1?std::min(float(bias),-.5f):-1;
    } else {
        s.escapeBias=0;
        if(nearest>t.meterClose) {
            const Wide ratio=round(round(Wide(nearest)-t.meterClose)/round(Wide(t.meterEscape)-t.meterClose));
            const float bias=float(round(-.1-round(ratio*.4f)));
            s.escapeBias=std::clamp(bias,-.5f,-.1f);
        } else if(nearest<t.meterFar && speed<=31.291908f) {
            const float share=float(round(round(Wide(27.777779f)-speed)/round(Wide(27.777779f)-t.bustSpeed)));
            const float slow=float(round(Wide(std::clamp(share,0.f,1.f))*.7f));
            const float farShare=float(round(round(Wide(t.meterFar)-nearest)/round(Wide(t.meterFar)-15.f)));
            const Wide far=round(Wide(std::clamp(farShare,0.f,1.f))*.3f);
            s.escapeBias=float(round(round(round(far+slow)*.4f)+.1f));
        }
    }
    if(s.bustProgress>.03f) {
        const Wide progress=std::min(round(Wide(s.bustProgress)*.2f),Wide(1));
        s.pursuitMeter=float(round(round(progress*round(Wide(1)-s.escapeBias))+s.escapeBias));
    } else s.pursuitMeter=s.cooldownProgress>=.05f?-1:s.escapeBias;
    s.cooldownRemaining=std::clamp(float(math::Calculation(t.cooldown)-evade),0.f,t.cooldown-7);
    });
}
void NativePursuitState::ObserveCopCollision(const car::WorldCollisionEvent& event,bool& damagedByPerp){
    // AIPerpVehicle4299B0 / ReadCollisionFacing429B9A / SetDamaged4323E0.
    if(damagedByPerp||(event.flags&7u)!=1u||!(math::LengthOf_410180(event.normalVelocity.values)>4.0))return;
    damagedByPerp=true;
    if(state_.phase==NativePursuitPhase::Pursuit||state_.phase==NativePursuitPhase::Cooldown)++state_.copsDamaged;
}
bool NativePursuitState::TakeOutcome(NativePursuitSnapshot&out){
    if(!state_.resultReady||consumed_)return false;
    out=state_;consumed_=true;return true;
}
bool NativePursuitState::EnterSafehouse(){
    if(state_.phase!=NativePursuitPhase::Cooldown)return false;
    state_.cooldownProgress=1;state_.cooldownRemaining=0;
    state_.phase=NativePursuitPhase::Evaded;state_.resultReady=true;
    return true;
}
}
