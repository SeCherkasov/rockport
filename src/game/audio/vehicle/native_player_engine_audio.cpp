#include "native_player_engine_audio.h"
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/audio/vehicle/gearbox_sound_computation.h"
#include "game/audio/controllers/physics_sound_computation.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/attrib/instances/default_value.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/time/published_clock_ticks.h"
#include "core/hash.h"
#include "platform/fp_environment.h"
#include "platform/game_directory.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>
namespace nfs::audio {
namespace {
using Wide=math::Calculation;
template<class Real> Wide Round(Wide value){return math::RoundCalculation<Real>(value);}
unsigned ScalarOrDefault(std::span<const unsigned char> value) {
    // EaxCar.Attach4E5074 uses the shared DefaultValuePtr(4), after inherited
    // lookup. Optional performance scalars are not mandatory resource records.
    const void* source=value.size()>=4?value.data():attrib::DefaultValuePtr(4);
    unsigned word;std::memcpy(&word,source,4);return word;
}
struct ThrottleHistory {unsigned char guard=0;float previous=0;};
ThrottleHistory& SharedThrottleHistory(){static ThrottleHistory value;return value;}
unsigned Word(std::span<const unsigned char> data,std::size_t offset) {
    if(offset>data.size()||data.size()-offset<4)throw std::runtime_error("truncated player sound vehicle record");
    unsigned result;std::memcpy(&result,data.data()+offset,4);return result;
}
}
struct NativePlayerEngineAudio::State final:ShiftSoundSourceServices,ShiftSoundBaseServices {
    ShiftSoundController shift{};
    ShiftSoundEngine physical{},brakeSource{};
    ShiftSoundVoice voice{};
    ShiftSoundPattern pattern{};
    ShiftSoundCar car{};
    GearboxSoundRuntime gearbox{};
    std::array<int,3> ranges{};
    std::array<int,8> gearboxLevels{};
    std::vector<unsigned char> layout;
    std::vector<float> disengageCurves;
    std::vector<short> disengagePairs;
    std::array<float,16> engageCurve{};
    std::array<short,2> engagePair{};
    unsigned downFall=0;
    std::array<float,4> gapLevels{};
    std::array<unsigned,4> gapLengths{};
    float downVolume=0;
    unsigned downFade=0;
    unsigned clockWord=0;
    int ticks=0;
    ShiftSoundEnvironment environment{clockWord,ticks,SharedThrottleHistory().guard,SharedThrottleHistory().previous,
        gapLevels.data(),gapLengths.data(),downVolume,downFade};
    math::Average torqueSamples{};
    float currentRpm=0,currentTorque=0,smoothedTorque=0,followedThrottle=0;
    PhysicsSoundTelemetry telemetry{};
    int volume=32767;
    bool loaded=false;
    State() {
        physical.gear=physical.previousGear=1; // VehicleSoundState4C9D78 initial gear.
        voice.engine=&physical;voice.services=this;
        car.throttleEngine=&brakeSource;car.pattern=&pattern;
        shift.base={ranges.data(),&car,this};shift.voice=&voice;shift.environment=&environment;
        shift.Construct();shift.AttachSource(nullptr);shift.Reset();
        gearbox.shifting=&shift;gearbox.output=gearboxLevels.data();
        torqueSamples.Initialize(3);torqueSamples.Flush(0);
    }
    void Initialize(ShiftSoundBase& base) override {
        ranges.fill(0);base.output=ranges.data();base.car=nullptr;base.services=this;
    }
    void Attach(ShiftSoundBase& base,unsigned*) override{base.car=&car;}
    void Destroy(ShiftSoundBase& base) override {base.output=nullptr;base.car=nullptr;}
    Wide EngineLevel(ShiftSoundEngine&) override{return followedThrottle;}
    Wide VoiceRpm(ShiftSoundVoice& source) override{return source.previousRpm;}
    Wide VoiceLevel(ShiftSoundVoice&) override{return currentTorque;}
    Wide ThrottleSpeed(ShiftSoundEngine&) override{return PhysicsSoundVelocityMph(telemetry);}
    ~State(){shift.Destroy();}
    void Configure() {
        pattern.layout=layout.data();pattern.disengageCurves=disengageCurves.data();
        pattern.disengagePairs=disengagePairs.data();pattern.disengageCount=unsigned(disengagePairs.size()/2);
        pattern.engageCurve=engageCurve.data();pattern.engagePair=engagePair.data();
        pattern.lastPair=engagePair.data();pattern.downFallRpm=&downFall;
        car.channel=0; // EaxCar4EB610 initializes the player channelC0.
        shift.AttachSource(nullptr);shift.Reset();loaded=true;
    }
};
NativePlayerEngineAudio::NativePlayerEngineAudio():state_(std::make_unique<State>()){}
NativePlayerEngineAudio::~NativePlayerEngineAudio()=default;
bool NativePlayerEngineAudio::Load(const attrib::NativeAttributeAccess& access,unsigned key,
        const attrib::NativeDrivingAttributes* live,std::string& error) {
    try {
        const auto* vehicle=access.image.Find(HashString("pvehicle"),key);
        if(!vehicle)throw std::runtime_error("missing player shift pvehicle");
        auto next=std::make_unique<State>();
        std::ifstream policy(platform::BundledAssetPath("manifests/player-shift.txt"));
        if(!policy)throw std::runtime_error("cannot open player shift policy manifest");
        unsigned seen=0;bool haveDown=false;std::string line;
        while(std::getline(policy,line)) {
            std::istringstream row(line);std::string kind;
            if(!(row>>kind)||kind.starts_with('#'))continue;
            if(kind=="gap") {
                unsigned index,bits,length;
                if(!(row>>std::dec>>index>>std::hex>>bits>>std::dec>>length)||index>=4||(seen&(1u<<index)))
                    throw std::runtime_error("invalid player shift gap policy");
                next->gapLevels[index]=std::bit_cast<float>(bits);next->gapLengths[index]=length;seen|=1u<<index;
            } else if(kind=="down") {
                unsigned bits,length;
                if(haveDown||!(row>>std::hex>>bits>>std::dec>>length))throw std::runtime_error("invalid player shift down policy");
                next->downVolume=std::bit_cast<float>(bits);next->downFade=length;haveDown=true;
            } else throw std::runtime_error("unknown player shift policy field");
        }
        if(seen!=15||!haveDown)throw std::runtime_error("incomplete player shift policy manifest");
        for(float level:next->gapLevels)if(!std::isfinite(level))throw std::runtime_error("nonfinite player shift gap policy");
        if(!std::isfinite(next->downVolume))throw std::runtime_error("nonfinite player shift down policy");
        const auto& image=access.image;
        const auto scalar=access.Value(*vehicle,0x170d5554u);
        if(!image.Range(vehicle->base,0x30))
            throw std::runtime_error("missing player shift pvehicle base");
        const unsigned level=live?Word(live->Record(attrib::ReferenceKey::Vehicle).bytes,0x2c):image.Word(vehicle->base+0x2c);
        const auto value=live?live->Value(vehicle->owner,vehicle->key,0x170d5554u):
            image.Range(scalar,4)?std::span<const unsigned char>(image.bytes.data()+scalar,4):std::span<const unsigned char>{};
        const unsigned scalarValue=ScalarOrDefault(value);
        const int budget=std::bit_cast<int>(scalarValue-level+4u);
        unsigned count=0;access.Value(*vehicle,0x8ae8bee0u,0,&count);
        if(!count)throw std::runtime_error("missing pvehicle shiftpattern references8AE8BEE0");
        unsigned chosen=0;
        for(unsigned index=0;index<count;++index) {
            const auto row=access.Value(*vehicle,0x8ae8bee0u,index);
            if(!image.Range(row,16))throw std::runtime_error("truncated pvehicle shiftpattern reference");
            if(int(image.bytes[row+12])>budget)break;
            chosen=index;
        }
        const auto row=access.Value(*vehicle,0x8ae8bee0u,chosen);
        const auto* selected=image.Find(image.Word(row),image.Word(row+4));
        if(!selected||!image.Range(selected->base,0x58))
            throw std::runtime_error("missing selected authored shiftpattern collection");
        next->layout.assign(image.bytes.begin()+selected->base,image.bytes.begin()+selected->base+0x58);
        unsigned pairs=0;access.Value(*selected,0xf2d90101u,0,&pairs);
        if(!pairs||pairs>256)throw std::runtime_error("invalid shiftpattern disengage count");
        for(unsigned i=0;i<pairs;++i) {
            const auto pair=access.Value(*selected,0xf2d90101u,i);
            const auto curve=access.Value(*selected,0xf040e6b0u,i);
            if(!image.Range(pair,4)||!image.Range(curve,64))
                throw std::runtime_error("missing shiftpattern disengage pair/curve");
            for(unsigned k=0;k<2;++k)next->disengagePairs.push_back(std::int16_t(image.Word(pair)>>(k*16)));
            for(unsigned k=0;k<16;++k)next->disengageCurves.push_back(std::bit_cast<float>(image.Word(curve+k*4)));
        }
        const auto pair=access.Value(*selected,0xcb89b8c8u);
        const auto curve=access.Value(*selected,0x68da6275u);
        const auto down=access.Value(*selected,0x3e1a0db6u);
        if(!image.Range(pair,4)||!image.Range(curve,64)||!image.Range(down,4))
            throw std::runtime_error("missing shiftpattern engage/down resources");
        for(unsigned k=0;k<2;++k)next->engagePair[k]=std::int16_t(image.Word(pair)>>(k*16));
        for(unsigned k=0;k<16;++k)next->engageCurve[k]=std::bit_cast<float>(image.Word(curve+k*4));
        next->downFall=image.Word(down);next->Configure();state_=std::move(next);
        error.clear();return true;
    } catch(const std::exception& e){error=e.what();return false;}
}
bool NativePlayerEngineAudio::Update(float seconds,const car::DrivingState& source,
        const car::DrivingSoundEngine& engine,const car::DrivingControls& controls,std::string& error,float compression) {
    auto& s=*state_;if(!s.loaded)return true;
    struct Restore {platform::NativeFpMode previous=platform::NativeFpMode::Capture();~Restore(){previous.Apply();}} restore;
    platform::NativeFpMode::ApplyDeviceMode();
    try {
        if(!std::isfinite(engine.displayRpm)||!std::isfinite(engine.minimumRpm)||
           !std::isfinite(engine.maximumRpm)||!std::isfinite(engine.throttle))
            throw std::runtime_error("invalid live player IEngine sound publication");
        math::WithPrecision([&]<class Real> {
            // SoundCar694160 maps IEngine6A03A0 through engine58/5C. The
            // clipped, stored ratio reaches Physics4C89A0 before Shift4C5510.
            const float span=math::StoreCalculation32(Round<Real>(Wide(engine.maximumRpm)-engine.minimumRpm));
            float normalized=0;
            if(span>0) {
                const auto ratio=Round<Real>(Round<Real>(Wide(engine.displayRpm)-engine.minimumRpm)/span);
                const float stored=math::StoreCalculation32(ratio);
                normalized=!(ratio<1)?1:std::max(stored,0.f);
            }
            s.physical.rpm=math::StoreCalculation32(Round<Real>(Round<Real>(Wide(normalized)*9000.f)+1000.f));
            s.physical.previousGear=s.physical.gear;s.physical.gear=source.gear;
            s.car.gearGap=source.gear;
            const float throttle=math::StoreCalculation32(Round<Real>(Wide(std::clamp(engine.throttle,0.f,1.f))*100.f));
            const auto upper=Round<Real>(Wide(s.followedThrottle)+100.f),lower=Round<Real>(Wide(s.followedThrottle)-100.f);
            s.followedThrottle=math::StoreCalculation32(Wide(throttle)>upper?upper:Wide(throttle)<lower?lower:Wide(throttle));
            s.brakeSource.throttle=std::clamp(controls.brake,0.f,1.f);
            s.telemetry.velocity[0]=source.velocity[2];s.telemetry.velocity[1]=-source.velocity[0];s.telemetry.velocity[2]=source.velocity[1];
            s.clockWord=std::bit_cast<unsigned>(math::StoreCalculation32(Round<Real>(Wide(std::bit_cast<float>(s.clockWord))+seconds)));
        });
        s.ticks=copy::publishedWorldClockTicks;
        // The sorted control list runs Physics0, Shift2, Engine4. Shift reads
        // the preceding Engine RPM pair and can swap it before Engine updates.
        s.shift.Update(std::bit_cast<unsigned>(seconds));s.shift.PublishRanges();
        math::WithPrecision([&]<class Real> {
            const float physical=s.physical.rpm;
            float reading=s.shift.state!=0?s.shift.rpmRamp.value:physical;
            // Engine4BC8B6: the normal physical branch is quiet below2500;
            // Shift modes supply their own RPM and bypass that slew bound.
            if(s.shift.state==0&&!(s.voice.previousRpm>2500.f)) {
                const auto upper=Round<Real>(Wide(s.voice.previousRpm)+999.f);
                const auto lower=Round<Real>(Wide(s.voice.previousRpm)-60.f);
                if(Wide(physical)>upper)reading=math::StoreCalculation32(upper);
                else if(Wide(physical)<lower)reading=math::StoreCalculation32(lower);
            }
            s.voice.latestRpm=s.voice.previousRpm;
            // Engine4BC8ED adds the live compression path after choosing RPM.
            const auto total=Round<Real>(Wide(reading)+compression);
            s.voice.previousRpm=math::StoreCalculation32(total);s.currentRpm=s.voice.previousRpm;
            s.voice.averageRpm=math::StoreCalculation32(Round<Real>(
                Round<Real>(Wide(s.voice.averageRpm)*.95f)+Round<Real>(total*.05f)));
            if(s.shift.state!=0)s.torqueSamples.Flush(std::bit_cast<unsigned>(s.shift.levelRamp.value));
            else s.torqueSamples.Record(std::bit_cast<unsigned>(s.followedThrottle));
            s.torqueSamples.Recalculate();s.currentTorque=s.torqueSamples.mean;
            s.volume=32767;
            if(s.shift.state!=0) {
                const int turned=math::IntegerConversion::ToInt32(Round<Real>(Wide(s.shift.engageRamp.value)*-32767.f));
                s.volume=std::bit_cast<int>(32767u-unsigned(turned));
            }
            s.smoothedTorque=math::StoreCalculation32(Round<Real>(
                Round<Real>(Wide(s.currentTorque)*.05f)+Round<Real>(Wide(s.smoothedTorque)*.95f)));
        });
        PublishGearboxLimit(s.gearbox);
        error.clear();return true;
    } catch(const std::exception& e){error=e.what();return false;}
}
float NativePlayerEngineAudio::Rpm() const{return state_->currentRpm;}
float NativePlayerEngineAudio::PhysicalRpm() const{return state_->physical.rpm;}
int NativePlayerEngineAudio::Volume() const{return state_->volume;}
int NativePlayerEngineAudio::EnteredState() const{return state_->shift.enteredState;}
float NativePlayerEngineAudio::Torque() const{return state_->currentTorque;}
unsigned NativePlayerEngineAudio::PreviousRpm() const{return std::bit_cast<unsigned>(state_->voice.latestRpm);}
int NativePlayerEngineAudio::ShiftLimit() const{return state_->gearboxLevels[7];}
int NativePlayerEngineAudio::ShiftState() const{return state_->shift.state;}
}
