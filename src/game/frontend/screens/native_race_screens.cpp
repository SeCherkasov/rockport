#include "platform/game_directory.h"
#include "game/frontend/screens/native_race_screens.h"
#include "game/frontend/screens/native_photo_finish_controls.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/file/archives/resource_bundle.h"
#include "game/render/resources/texture_archive.h"
#include "game/frontend/widgets/tach_numeric.h"
#include "game/frontend/widgets/indicator_numeric.h"
#include "game/frontend/widgets/board_numeric.h"
#include "game/memory/formatting/game_format.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/frontend/viewport_metrics.h"
#include "game/frontend/garage/native_gauge_art.h"
#include "game/frontend/animation/elapsed_time.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/scalar/sine.h"
#include "game/math/quaternions/quaternion_math.h"
#include <algorithm>
#include "game/text/game_language.h"
#include "game/time/published_clock_ticks.h"
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

namespace nfs::frontend::native {
namespace {
constexpr unsigned kShow=0x001ca7c0u,kHide=0x0016a259u;
constexpr unsigned kPauseLabels[]{0x12bb5ea2u,0xb295a6b6u,0x4c9e34e6u,0x520de4e3u};
constexpr unsigned kPauseHelp[]{0xded357e7u,0xf893afa1u,0x4349998bu,0x2b5a03a8u};
constexpr unsigned kCareerRaceIcons[]{0x12bb5ea2u,0xb295a6b6u,0x4c9e34e6u,0x56ffbd2cu,0x520de4e3u};
constexpr unsigned kCareerRaceHelp[]{0xded357e7u,0xf893afa1u,0x3c14c420u,0x9dc599b0u,0x2b5a03a8u};
constexpr unsigned kBustedIcons[]{0xb295a6b6u,0x4c9e34e6u,0x56ffbd2cu};
constexpr unsigned kBustedHelp[]{0xf893afa1u,0x4349998bu,0x9dc599b0u};
// PauseMenuScreen::BuildRaceOptions(false), ordinary career without pursuit.
// The optional tuning entry is inserted before Options.
constexpr unsigned kFreeRoamIcons[]{0x12bb5ea2u,0x4c9e34e6u,0x520de4e3u};
constexpr unsigned kFreeRoamHelp[]{0x01bd185cu,0x3c14c420u,0x2b5a03a8u};
unsigned Hash(std::string_view name) {return NativePackageRegistry::NameHash(name);}
void Visible(NativePackage& p,unsigned hash,bool show) {
    auto* o=p.FindHash(hash);if(!o)return;
    o->flags=(o->flags&~1u)|(show?0u:1u)|0x02400000u;
    if(!o->SelectScript(show?kShow:kHide) && show && o->currentScriptHash==kHide)
        o->SelectScript(0x001744b3u);
}
void EnableHudTree(NativePackage& p,unsigned hash) {
    auto* root=p.FindHash(hash);if(!root)return;
    const auto enable=[&](auto&& self,NativeObject& object)->void {
        object.flags=(object.flags&~1u)|0x02400000u;
        for(auto child:object.children)self(self,p.Objects()[child]);
    };enable(enable,*root);
    for(auto parent=root->parent;parent!=std::size_t(-1);parent=p.Objects()[parent].parent)
        p.Objects()[parent].flags=(p.Objects()[parent].flags&~1u)|0x02400000u;
}
void String(NativePackage& p,unsigned hash,std::u16string_view value) {
    auto* root=p.FindHash(hash);if(!root)return;
    const auto apply=[&](auto&& self,NativeObject& o)->void {
        if(o.kind==2){o.text=value;o.textHash=0xffffffffu;o.flags=(o.flags&~2u)|0x00400000u;}
        for(auto child:o.children)self(self,p.Objects()[child]);
    };apply(apply,*root);
}
void Language(NativePackage& p,unsigned hash,unsigned key) {
    auto* root=p.FindHash(hash);if(!root)return;
    const auto apply=[&](auto&& self,NativeObject& o)->void {
        if(o.kind==2){o.text.clear();o.textHash=key;o.flags=(o.flags&~2u)|0x00400000u;}
        for(auto child:o.children)self(self,p.Objects()[child]);
    };apply(apply,*root);
}
std::u16string Ascii(std::string_view value) {return {value.begin(),value.end()};}
std::u16string Widen(const NativeTextResources& language,const char* value) {
    std::vector<unsigned short> wide(std::strlen(value)+1);
    language.Widen(value,wide);
    return {wide.begin(),std::find(wide.begin(),wide.end(),0)};
}
void Number(NativePackage& p,unsigned hash,unsigned value) {String(p,hash,Ascii(std::to_string(value)));}
void Meter(NativePackage& package,unsigned hash,float fraction,float width=175.f) {
    // NitrousGauge::Update (568330) / SpeedBreakerMeter::Update (568460):
    // HUD_Drag uses the signed angle at 8A050C for both reservoirs.
    auto* object=package.FindHash(hash);
    if(!object || object->slots.size()<=0x8c/4)return;
    const float angle=math::WithPrecision([&]<class Real>() {
        const auto product=math::RoundCalculation<Real>(math::Calculation(fraction)*-width);
        return math::StoreCalculation32(math::RoundCalculation<Real>(product+width));
    });
    object->slots[0x8c/4]=std::bit_cast<unsigned>(angle);
    object->flags|=0x02400000u;
}
void MeterScript(NativePackage& package,unsigned hash,unsigned script) {
    if(auto* object=package.FindHash(hash);object && object->currentScriptHash!=script)
        object->SelectScript(script);
}
void PublishGaugeTurn(NativeObject& object,float degrees) {
    math::WithPrecision([&]<class Real>() {
        const auto round=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
        const float radians=math::StoreCalculation32(round(math::Calculation(degrees)*0.01745329238474369f));
        const float shifted=math::StoreCalculation32(round(math::Calculation(radians)+1.5707963705062866f));
        const float across=math::StoreCalculation32(math::SineOfRadians(shifted));
        float rows[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        rows[0]=rows[5]=across;
        const auto along=math::SineOfRadians(radians);
        rows[1]=math::StoreCalculation32(along);rows[4]=math::StoreCalculation32(-along);
        float quaternion[4];math::QuaternionFromRows(quaternion,rows);
        if(object.slots.size()>=0x38/4)
            for(unsigned i=0;i<4;++i)object.slots[0x28/4+i]=std::bit_cast<unsigned>(quaternion[i]);
    });
}
void TachNeedle(NativeObject& object,float rpm,float maximum,bool drag=false) {
    // CalcAngleForRPM_57A670 and PublishTurn_514E20 use the existing
    // four-rung RPM scale, 228-degree sweep and 66-degree origin.
    static const float steps[]{7000,8000,9000,10000};
    static const float sweep=228,base=66,zero=0,dragSweep=87.5f,dragBias=43;
    const TachScales scales{{steps,steps+1,steps+2,steps+3},sweep,base,
        dragSweep,dragBias,zero,zero,zero,zero,zero,zero,"%c"};
    const float degrees=math::StoreCalculation32(TachometerNeedleAngle(rpm,maximum,drag,scales));
    PublishGaugeTurn(object,degrees);
}
int RaceTimeTicks(float seconds) {
    return math::WithPrecision([&]<class Real>() {
        const Real scaled=Real(seconds)*Real(4000.f);
        return math::IntegerConversion::ToInt32(scaled+Real(.5f));
    });
}
std::u16string ElapsedTicks(int ticks,unsigned flags) {
    char text[32]{};FormatElapsedTimeText(ticks,text,flags);
    return Ascii(text);
}

std::u16string ElapsedTime(float seconds,unsigned flags) {
    return ElapsedTicks(RaceTimeTicks(seconds),flags);
}
template<std::size_t Capacity=0x400>
std::u16string FormatRaceText(const NativeTextResources& language,const char* format,
        std::span<const memory::GameFormatArgument> values) {
    char buffer[Capacity]{};
    memory::GameFormatArguments arguments(values.data());
    memory::GameFormatSink sink{buffer,sizeof buffer,0,{},0};
    memory::FormatGameText(sink,format,arguments,
        memory::GameFormattingEnvironment([](const void* pointer){return pointer!=nullptr;}));
    return Widen(language,buffer);
}
std::u16string FormatRaceSpeed(const NativeTextResources& text,double value,const char* unit) {
    using Argument=memory::GameFormatArgument;
    const Argument args[]{Argument::Number(value),Argument::Pointer(unit?unit:"")};
    return FormatRaceText(text,"%$0.0f %s",args);
}
bool ScriptInRange(const NativeObject* object,unsigned hash) {
    if(!object || object->currentScriptHash!=hash)return false;
    for(const auto& script:object->scripts)
        if(script.hash==hash)return object->scriptTime<=std::bit_cast<int>(script.length);
    return false;
}
// Adapt only the race leaderboard's publication boundary. Its existing
// numeric owner retains the 58C160 animation/90-update presentation cycle.
struct RaceBoardAdapter final : BoardPublication, BoardRuntime, BoardSubject {
    NativePackage& package;
    NativeTextResources& language;
    const RaceHudState& state;
    std::span<const RaceHudEntrant> entrants;
    std::span<LeaderRacerRow> rows;
    bool enabled;
    RaceBoardAdapter(NativePackage& p,NativeTextResources& l,const RaceHudState& s,
            std::span<const RaceHudEntrant> e,std::span<LeaderRacerRow> r,bool show)
        :package(p),language(l),state(s),entrants(e),rows(r),enabled(show){}
    static NativeObject* Object(void* object){return static_cast<NativeObject*>(object);}
    bool Matches(void* object,unsigned script) override {
        return object&&Object(object)->currentScriptHash==script;
    }
    bool Held(void* object,unsigned hash) override {
        return ScriptInRange(Object(object),hash);
    }
    void Select(void* object,unsigned script) override {
        if(object){
            if(script!=kHide)Object(object)->flags=(Object(object)->flags&~1u)|0x02400000u;
            Object(object)->SelectScript(script);
        }
    }
    void Hide(void* object) override {
        if(object)Object(object)->flags|=0x02400001u;
    }
    void Texture(void* object,unsigned key) override {if(object)Object(object)->resourceHash=key;}
    void Publish(void* object,const char* format,std::span<const memory::GameFormatArgument> values) {
        if(!object)return;
        String(package,Object(object)->hash,FormatRaceText(language,format,values));
    }
    void Text(void* object,const char* format,const char* value) override {
        // Keep the frontend's already decoded player/opponent names intact.
        for(unsigned i=0;i<rows.size();++i)if(value==rows[i].name){
            if(object)String(package,Object(object)->hash,entrants[i].name);
            return;
        }
        const memory::GameFormatArgument args[]{memory::GameFormatArgument::Pointer(value)};
        Publish(object,format,args);
    }
    void Integer(void* object,const char* format,int value) override {
        const memory::GameFormatArgument args[]{memory::GameFormatArgument::Word(unsigned(value))};
        Publish(object,format,args);
    }
    void Number(void* object,const char* format,double value,const char* units) override {
        const memory::GameFormatArgument args[]{memory::GameFormatArgument::Number(value),memory::GameFormatArgument::Pointer(units)};
        Publish(object,format,args);
    }
    void Color(void* object,FEColorChannels* value) override {if(value)PackedColor(object,value->PackClamped());}
    void PackedColor(void* object,unsigned value) override {
        if(object&&Object(object)->slots.size()>=4)for(unsigned i=0;i<4;++i)Object(object)->slots[i]=(value>>(8*i))&255u;
    }
    int Ticks() override {return 0;}
    bool RaceType(unsigned& kind) override {kind=state.speedtrap?5:state.circuit?1:0;return true;}
    unsigned RaceMode() override {return 0;}
    unsigned char SpeedUnits() override {return state.metric;}
    const volatile float& TrackLength() override {return state.trackLength;}
    const char* Lookup(unsigned key,bool fallback) override {
        return fallback?language.Lookup(key):language.LookupExact(key);
    }
    unsigned char Status(unsigned field) override {return field==5&&enabled;}
    BoardNoticeSink* Notice() override {return nullptr;}
};
void UpdateRaceBoard(NativePackage& package,NativeTextResources& language,const RaceHudState& state,
        std::span<const RaceHudEntrant> entrants,bool enabled,int& countdown,unsigned char& alternate) {
    std::array<LeaderRacerRow,4> rows{};
    const auto count=std::min<std::size_t>(entrants.size(),rows.size());
    unsigned player=0;
    for(unsigned i=0;i<count;++i){
        rows[i].progress=entrants[i].progressPercent;
        rows[i].numberBits=entrants[i].position;
        rows[i].isBusted=entrants[i].busted;
        rows[i].isKoed=entrants[i].knockedOut;
        rows[i].totalPoints=entrants[i].speedtrapScore;
        if(entrants[i].player)player=i;
    }
    RaceBoardAdapter adapter(package,language,state,entrants,std::span(rows).first(count),enabled);
    // 8A029C and 8A159C..8A15B4: feet scale and signed rounded gaps.
    static const float one=1,distance=3.2808f,hundredth=.01f,kmhToMps=.27778f,mphPerMps=2.23699f;
    static const BoardScales scales{&kmhToMps,&mphPerMps,&distance,&hundredth,&one,&one,&one,&one,&one};
    static const BoardText text{"%s","%d","%$0.0f %s","-----","-%$0.0f %s","+%$0.0f %s",nullptr,nullptr,nullptr,nullptr};
    NativeLeaderBoard board{int(count),int(state.laps),int(player),0,rows,countdown,alternate,
        package.FindHash(Hash("LeaderBoardGroup")),{},{},{},{},adapter,adapter,text,scales};
    for(unsigned i=0;i<4;++i){
        const auto suffix=std::to_string(i+1);
        board.captions[i]=package.FindHash(Hash("LBData_"+suffix));
        board.numbers[i]=package.FindHash(Hash("LeaderText_"+suffix));
        board.backing[i]=package.FindHash(Hash("LBBacking_"+suffix));
    }
    BoardSubject* const subject=&adapter;
    board.Update(subject);
    countdown=board.countdown;alternate=board.alternate;
}
bool Register(std::span<const std::uint8_t> rest,NativePackageRegistry& packages,
              NativeTextResources& text,render::TextureArchive& textures,std::string& error) {
    while(!rest.empty()) {
        if(rest.size()<8){error="truncated race resource header";return false;}
        const auto word=[](const std::uint8_t* p){return unsigned(p[0])|unsigned(p[1])<<8|unsigned(p[2])<<16|unsigned(p[3])<<24;};
        const auto kind=word(rest.data()),size=word(rest.data()+4);rest=rest.subspan(8);
        if(size>rest.size()){error="truncated race resource payload";return false;}
        const auto payload=rest.first(size);
        if(kind==NativePackageRegistry::RawChunk||kind==NativePackageRegistry::CompressedChunk) {
            if(!packages.Register(kind,payload,error))return false;
        } else if(kind==NativeTextResources::LanguageChunk||kind==NativeTextResources::FontChunk) {
            if(!text.RegisterChunk(kind,payload,error))return false;
        } else if(kind==0xb3300000u) {if(!textures.RegisterPack(payload,error))return false;}
        else if((kind&0x80000000u)&&!Register(payload,packages,text,textures,error))return false;
        rest=rest.subspan(size);
    }return true;
}
}

bool LoadRaceScreenResources(NativePackageRegistry& registry,NativeTextResources& text,
        render::TextureArchive& textures,const std::filesystem::path& dataRoot,std::string& error) {
    std::ifstream manifest(::nfs::platform::BundledAssetPath("manifests/race-bundles.txt"));
    if(!manifest){error="cannot open race-bundles.txt";return false;}
    std::string line;unsigned count=0;
    while(std::getline(manifest,line)) {
        std::istringstream row(line);std::string path;row>>path;
        if(path.empty()||path[0]=='#')continue;
        if(path=="hud-textures") {
            std::string family,source,extra;
            if(!(row>>family>>source)||(row>>extra)||(family!="race"&&family!="drag")){error="invalid HUD texture bundle";return false;}
            continue;
        }else if(path=="textures") {
            std::string source,extra;
            if(!(row>>source)||(row>>extra)){error="invalid race texture bundle";return false;}
            if(!textures.Load(dataRoot/source,error))return false;
        }else{
            file::ResourceBundle bundle;
            if(!bundle.Read(dataRoot/path,error)||!Register(bundle.Bytes(),registry,text,textures,error))return false;
        }
        ++count;
    }
    if(!manifest.eof()||count==0){error="invalid race bundle manifest";return false;}
    // Metrics alone do not make an FEFont drawable. TAC_NUMBERS lives in the
    // language texture bundle, independently of the HUD layout/metrics BUN.
    const auto* hud=registry.Materialize("HUD_SingleRace.fng",error);if(!hud)return false;
    for(auto name:{"SPEED_DIGIT_1","LBData_1","LeaderText_1"}) {
        const auto* object=hud->FindHash(Hash(name));
        const auto* font=object?text.FindFont(object->resourceHash):nullptr;
        if(!font||!textures.Find(font->textureKey)) {
            error="race HUD font or font texture is not resident: "+std::string(name);return false;
        }
    }
    return true;
}
bool NativeRaceScreens::BindPackages(NativePackageRegistry& registry,NativeTextResources& text,std::string& error) {
    auto* hud=registry.Materialize("HUD_SingleRace.fng",error);if(!hud)return false;
    auto* pause=registry.Materialize("Pause_Main.fng",error);if(!pause)return false;
    auto* background=registry.Materialize("InGameBackground.fng",error);if(!background)return false;
    auto* result=registry.Materialize("PostRace_Results.fng",error);if(!result)return false;
    auto* finish=registry.Materialize("InGamePhotoMaster.fng",error);if(!finish)return false;
    const auto* drag=registry.Materialize("HUD_Drag.fng",error);if(!drag)return false;
    dragHudSource_=drag;singleHudSource_=hud;
    auto* dialog=registry.Materialize("InGameDialog.fng",error);if(!dialog)return false;
    auto* options=registry.Materialize("Pause_Options.fng",error);if(!options)return false;
    hud_=*hud;pause_=*pause;results_=*result;dialog_=*dialog;options_=*options;text_=&text;
    pauseSource_=pause;resultsSource_=result;dialogSource_=dialog;optionsSource_=options;backgroundSource_=background;
    finishSource_=finish;
    if(!optionsController_.BindPackage(options_,text,error)||!pauseSettings_.Bind(registry,text,error))return false;
    for(auto hash:{Hash("CurrentLapTime"),Hash("SPEED_DIGIT_1"),0x9cb5c95du})
        if(!hud_.FindHash(hash)){error="race HUD is missing a required widget";return false;}
    if(!pause_.FindHash(0x47ff4e7cu)||!results_.FindHash(Hash("COLUMN1_DATA1"))) {
        error="race menu is missing a required widget";return false;
    }
    constexpr unsigned bars[]{0xe0e0169bu,0x8eeebd33u,0x8e3653a6u,0x30f39a6fu,0xcf817638u};
    for(unsigned i=0;i<5;++i)if(const auto* bar=hud_.FindHash(bars[i]))
        pursuitBarArt_[i]={bar->FloatAt(0x1c),bar->FloatAt(0x38)};
    viewportApplied_=false;mode_=Mode::Inactive;return true;
}
void NativeRaceScreens::Start(NativePackage& package,FrontendEvents& events) {
    // Clear() only resets the event dispatcher. LEAVE also changes native
    // object slots, current scripts and pending signals; a native screen open
    // reconstructs those from its resident package instead of reusing LEAVE.
    const NativePackage* source=&package==&pause_?pauseSource_:
        &package==&results_?resultsSource_:&package==&dialog_?dialogSource_:
        &package==&options_?optionsSource_:&package==&background_?backgroundSource_:
        &package==&finish_?finishSource_:nullptr;
    if(source)package=*source;
    accepting_=false;events.Clear();events.Dispatch(package,{Hash("INITIALIZE_SCREEN")});
}
bool NativeRaceScreens::ConfigureGauge(unsigned style,unsigned ceiling,render::TextureArchive& textures,
        void* device,const std::filesystem::path& root,std::string& error,float redlinePosition,bool hasInduction,bool drag,float dragRedlinePosition) {
    NativeGaugeArt art;
    if(drag){
        if(!PrepareNativeDragGaugeArt(root,ceiling,textures,device,art.lines,error))return false;
    }else if(!PrepareNativeGaugeArt(root,style,ceiling,textures,device,art,error,hasInduction))return false;
    hasInduction_=hasInduction;
    gaugeStyle_=style;gaugeLines_=art.lines;gaugeRedlinePosition_=drag?dragRedlinePosition:redlinePosition;
    BindGaugeResources();return true;
}
void NativeRaceScreens::BindGaugeResources() {
    // Stream completion binds authored resources without restarting HUD scripts.
    if(auto* face=hud_.FindHash(Hash("TAC_Lines_7500")))face->resourceHash=gaugeLines_;
    if(dragEnabled_) {
        if(auto* redline=hud_.FindHash(Hash("RPM_Redline"));redline&&redline->slots.size()>0x8c/4)
            redline->slots[0x8c/4]=std::bit_cast<unsigned>(gaugeRedlinePosition_);
        return;
    }
    char name[32];std::snprintf(name,sizeof name,"TACH_FILL_%02u",gaugeStyle_);
    if(auto* fill=hud_.FindHash(0x05d19f25u))fill->resourceHash=Hash(name);
    std::snprintf(name,sizeof name,"TACH_NEEDLE_%02u",gaugeStyle_);
    if(auto* needle=hud_.FindHash(Hash("3rdPersonNeedle")))needle->resourceHash=Hash(name);
    if(auto* redline=hud_.FindHash(Hash("RPM_REDLINE"));redline&&redline->slots.size()>0x8c/4)
        redline->slots[0x8c/4]=std::bit_cast<unsigned>(gaugeRedlinePosition_);
    if(hasInduction_) {
        EnableHudTree(hud_,Hash("TURBO_GROUP"));
        for(const auto& [object,pattern]:{std::pair{"TURBO_LINES","TURBO_LINES_%02u"},std::pair{"3rdperson_TurboDial","TURBO_NEEDLE_%02u"}}) {
            std::snprintf(name,sizeof name,pattern,gaugeStyle_);
            if(auto* image=hud_.FindHash(Hash(object)))image->resourceHash=Hash(name);
        }
    }
}
void NativeRaceScreens::BeginRace(bool freeRoam,bool career,bool drag) {
    careerFinish_=confirmCareerFinish_=false;
    finishCamera_=finishSummary_=speedCameraPhoto_=false;
    finishEvents_.Clear();
    tuningShown_=tuningEnabled_=false;
    canAbandonToFreeRoam_=false;
    safehouseInvitation_=false;
    hudFeatures_={};
    gameBreakerPresentation_=false;
    challengeRewards_=false;
    restrictedPause_=restrictedFreeRoam_=restrictedChallenge_=false;
    dragEnabled_=drag;dragShiftPending_=dragShiftResult_=0;
    hud_=*(drag?dragHudSource_:singleHudSource_);
    speedtrapResults_.clear();speedtrapPage_=speedtrapSelected_=0;
    tollboothResults_=false;resultStatistics_=false;confirmResults_=false;
    previousNitrousCharge_=0;
    leaderboardCountdown_=90;leaderboardAlternate_=0;
    displayedLap_=1;displayedLapSeconds_=0;
    if(viewportApplied_) {
        constexpr unsigned groups[]{0x1603009eu,0x5d0101f1u};
        for(unsigned i=0;i<2;++i)if(auto* group=hud_.FindHash(groups[i]);group && group->slots.size()>0x20/4) {
            group->slots[0x1c/4]=std::bit_cast<unsigned>(edgeOrigins_[i]);
            group->slots[0x20/4]=std::bit_cast<unsigned>(edgeOriginsY_[i]);
        }
        Map().SetHudOffset(0);
    }
    viewportApplied_=false;
    displayedInfractions_=0;
    tollboothVisible_=false;
    pursuitCostMaximum_=0;pursuitCostFrames_=0;pursuitCostVisible_=false;
    freeRoam_=freeRoam;career_=career;pursuitBoardVisible_=false;pursuitActive_=false;milestoneCount_=0;pursuitCooldownVisible_=false;splitScript_=0;noticePriority_=0;neighbourhoodName_=0;bustedMessageVisible_=false;
    mode_=Mode::Race;action_=pending_=RaceScreenAction::None;selection_=0;
    Start(hud_,hudEvents_);
    // FEngHud::InitializeScreen first masks the package (5248C0), then each
    // constructed feature expands its own art. Serialized INIT is not this
    // feature mask: it deliberately contains artist preview/sample values.
    for(auto& object:hud_.Objects())object.flags|=1u;
    // NitrousGauge59E260 and SpeedBreakerMeter59E420 bind their backing,
    // icon and live multi-image in both driving HUD packages.
    for(unsigned hash:{0x87c38e97u,0xedfb6d37u,Hash("Speedbreaker_Meter_Group"),
                       0x82d60021u,Hash("Speedbreaker_Meter_Multi_Image")})
        EnableHudTree(hud_,hash);
    // TurboMeter5A0380 expands the package's complete pressure dial.
    if(hasInduction_){
        EnableHudTree(hud_,Hash("TURBO_GROUP"));
        if(!dragEnabled_){
            for(const auto& [object,pattern]:{std::pair{"TURBO_LINES","TURBO_LINES_%02u"},
                                              std::pair{"3rdperson_TurboDial","TURBO_NEEDLE_%02u"}}){
                char name[32];std::snprintf(name,sizeof name,pattern,gaugeStyle_);
                if(auto* image=hud_.FindHash(Hash(object)))image->resourceHash=Hash(name);
            }
        }
    }
    if(dragEnabled_){
        // DragTachometer5A0EF0 appends the scale image independently of RPM.
        // HUD_Drag stores TAC_Lines_7500 at 309878BC; masking the package
        // without expanding it suppresses every RPM graduation and digit.
        for(auto name:{"RaceInformationGroup","SpeedometerGroup","321_GO_GROUP","RPM","RPM_fill","RPM_Redline","TAC_Lines_7500","3rdPersonNeedle","3rdPersonGear",
                       "3rdPersonSpeedUnits","SPEED_DIGIT_1","SPEED_DIGIT_2","SPEED_DIGIT_3"})
            EnableHudTree(hud_,Hash(name));
        // BeginHudLoad binds the streamed scale and its layout-2 mask angle.
        if(auto* face=hud_.FindHash(Hash("TAC_Lines_7500")))face->resourceHash=gaugeLines_;
        if(auto* redline=hud_.FindHash(Hash("RPM_Redline"));redline && redline->slots.size()>0x8c/4)
            redline->slots[0x8c/4]=std::bit_cast<unsigned>(gaugeRedlinePosition_);
        Visible(hud_,Hash("321_GO_GROUP"),false);
        RaceHudState initial;initial.drag=true;Update(initial);return;
    }
    for(auto name:{"RaceInformationGroup","SpeedometerGroup","GaugeCluster","LeaderBoardGroup","321_GO_GROUP","3rdPersonSpeedUnits"})
        EnableHudTree(hud_,Hash(name));
    EnableHudTree(hud_,0x045e9562u);
    // HUD_SingleRace supplies its black, alpha-200 MINIMAP_BACKING_COLOR
    // under 382D2FC9. MAP_COLOR_TINT is absent from this authored package;
    // expanding that optional lookup leaves the actual backing masked.
    // Keep its authored colour, opacity, extent and depth.
    for(unsigned hash:{0x382d2fc9u,Hash("MAP_COLOR_TINT"),0xe8741681u})
        EnableHudTree(hud_,hash);
    if(hud_.Hash()==Hash("HUD_SingleRace.fng")) {
        // HeatMeter (59CEC0) owns its backing/icon and two independent
        // masked half-rings in career races as well as free roam.
        // The moving minimap tiles do not expand them.
        for(unsigned hash:{0xc46a80a9u,0x862824c9u,0x4b2cbe1bu})
            EnableHudTree(hud_,hash);
        for(unsigned hash:{0x7f91da62u,0xc30ea0a9u}) {
            EnableHudTree(hud_,hash);
            Visible(hud_,hash,true);
        }
    }
    if(hud_.Hash()==Hash("HUD_SingleRace.fng")) {
        // 59CC30/566170: SHOW positions the detector separately from DEFAULT.
        // In the FNG DEFAULT leaves its LEDs 60 units below the backing.
        for(unsigned hash:{0x062743f5u,0x839e7d77u}) {
            EnableHudTree(hud_,hash);
            if(auto* object=hud_.FindHash(hash))object->SelectScript(0x5079c8f8u);
        }
        // 524C00(index 0) preserves first UV pair (+54/+58) and publishes
        // Rest's second pair {0,1} at +6C/+70. This collapses the lit strip.
        for(unsigned hash:{0x69aa01e7u,0x9f59065au})
            if(auto* leds=hud_.FindHash(hash);leds && leds->slots.size()>0x70/4) {
                leds->slots[0x6c/4]=0u;
                leds->slots[0x70/4]=0x3f800000u;
                leds->flags|=0x00400000u;
            }
        Visible(hud_,Hash("Radar_DirectionArrow"),false);
        if(auto* icon=hud_.FindHash(Hash("Radar_Icon")))icon->SelectScript(0x001744b3u);
        // This driving camera does not show the rear-view mirror variant.
        Visible(hud_,0x9ee06631u,false);
    }
    // ApplyToScreen58C930 binds the six object colours once on load.
    for(const auto& [hash,channel]:{std::pair{0x05d19f25u,0u},std::pair{0x309878bcu,2u},
        std::pair{0xc62ad685u,2u},std::pair{0xf0250dacu,1u},std::pair{0x6d5ece44u,1u},
        std::pair{0xc3383b63u,2u}}){
        const unsigned colour=gaugeColours_[channel];
        auto* object=hud_.FindHash(hash);
        if(!colour || !object || object->slots.size()<4)continue;
        for(unsigned i=0;i<4;++i)object->slots[i]=(colour>>(8*i))&255u;
        object->flags|=0x02400000u;
    }
    // CostToState59D0C0 expands its own feature, initially in HIDE.
    EnableHudTree(hud_,Hash("CTS_GROUP"));
    if(auto* group=hud_.FindHash(Hash("CTS_GROUP")))group->SelectScript(kHide);
    Visible(hud_,Hash("Milestone_TollBooth"),false);
    Visible(hud_,Hash("321_GO_GROUP"),false);
    // These authored black/alpha-80 LCD segments remain behind the live
    // numbers. They are deliberately not bound by SpeedometerGroup::Update.
    Visible(hud_,0x4113f134u,true);
    // ConstructGaugeCluster_59E9D0 expands this separate feature. Its image
    // records contain placeholders until RefreshTachByRedline_7B2460 binds art.
    if(auto* face=hud_.FindHash(Hash("TAC_Lines_7500")))face->resourceHash=gaugeLines_;
    char art[32];std::snprintf(art,sizeof art,"TACH_FILL_%02u",gaugeStyle_);
    if(auto* fill=hud_.FindHash(0x05d19f25u))fill->resourceHash=Hash(art);
    std::snprintf(art,sizeof art,"TACH_NEEDLE_%02u",gaugeStyle_);
    if(auto* needle=hud_.FindHash(Hash("3rdPersonNeedle")))needle->resourceHash=Hash(art);
    Visible(hud_,0x07091622u,true); // Authored LCD gear segments behind 3rdPersonGear.
    // HudResourceManager::BeginHudLoad publishes this independent multi-image mask.
    Visible(hud_,Hash("RPM_REDLINE"),true);
    if(auto* redline=hud_.FindHash(Hash("RPM_REDLINE"));redline&&redline->slots.size()>0x8c/4)
        redline->slots[0x8c/4]=std::bit_cast<unsigned>(gaugeRedlinePosition_);
    Visible(hud_,Hash("Shift_light"),false);
    RaceHudState initial;initial.freeRoam=freeRoam_;Update(initial);
}
void NativeRaceScreens::SetViewport(unsigned width,unsigned height) {
    if(mode_==Mode::Inactive || !width || !height)return;
    const bool resized=!viewportApplied_ || width!=viewportWidth_ || height!=viewportHeight_;
    // FEngHud::SetWideScreenMode / RefreshEdgeGroups (5696C0). The authored
    // WIDESCREEN_MODE message selects the actual HUD layout before FixHUD
    // adds its aspect-dependent displacement to the original edge groups.
    constexpr unsigned groups[]{0x1603009eu,0x5d0101f1u};
    // Capture the unshifted layout before the authored widescreen scripts
    // alter these same coordinates. FixHUD applies its offset to that base.
    if(!viewportApplied_)
        for(unsigned i=0;i<2;++i)if(const auto* group=hud_.FindHash(groups[i])) {
            edgeOrigins_[i]=group->FloatAt(0x1c);
            edgeOriginsY_[i]=group->FloatAt(0x20);
        }
    if(resized)hudEvents_.Dispatch(hud_,{0x62ed04ecu});
    const ViewportMetrics viewport{width,height};
    const float offset=viewport.HudOffset();
    for(unsigned i=0;i<2;++i)if(auto* group=hud_.FindHash(groups[i]);group && group->slots.size()>0x20/4) {
        group->slots[0x1c/4]=std::bit_cast<unsigned>(edgeOrigins_[i]+(i?offset:-offset));
        group->slots[0x20/4]=std::bit_cast<unsigned>(edgeOriginsY_[i]);
        group->flags|=0x02400000u;
    }
    minimapOffset_=offset;Map().SetHudOffset(offset);
    viewportWidth_=width;viewportHeight_=height;viewportApplied_=true;
}
void NativeRaceScreens::BindCareerMilestones(std::span<const RaceHudMilestone> rows) {
    // 59F440 binds four ordinary career icons. Speed traps are separate.
    milestoneCount_=unsigned(std::min<std::size_t>(rows.size(),4));
    for(auto name:{"MILESTONE_INFO_GROUP","MILESTONE_ICON_GROUP"}) {
        EnableHudTree(hud_,Hash(name));
        Visible(hud_,Hash(name),false);
    }
    unsigned completed=0;
    for(unsigned i=0;i<milestoneCount_;++i)completed+=rows[i].complete;
    Number(hud_,0x894662c5u,completed);
    // NativeMilestoneBoard::Update masks the detail when every goal is done.
    Visible(hud_,0x5c697702u,false);Visible(hud_,0xf4405ec0u,false);
    for(unsigned i=0;i<4;++i) {
        char name[32];std::snprintf(name,sizeof name,"MILSTONE_ICON_%u",i+1);
        const unsigned hash=Hash(name);
        milestoneAlpha_[i]=i<milestoneCount_ && rows[i].complete?63u:255u;
        Visible(hud_,hash,i<milestoneCount_);
        if(auto* icon=hud_.FindHash(hash);icon && i<milestoneCount_) {
            icon->resourceHash=rows[i].iconHash;
            // Board alpha is 0.25 for completed goals, 1 for active goals.
            if(icon->slots.size()>=4)icon->slots[3]=milestoneAlpha_[i];
            icon->flags|=0x02400000u;
        }
    }
}

// InfractionTracker publishes the first occurrence of each kind. The FNG
// owns the lifetime of the four notices (569AC0) and the icon (569A50).
void NativeRaceScreens::UpdateInfractions(unsigned mask) {
    static const unsigned groups[]{Hash("INFRACTION_GROUP_1"),Hash("INFRACTION_GROUP_2"),
        Hash("INFRACTION_GROUP_3"),Hash("INFRACTION_GROUP_4")};
    constexpr unsigned names[]{0x676b575c,0x81705ac5,0x0e9d1cb6,0x1536b1fa,
        0xaaf89ab3,0x706c0f0d,0xad524b30,0xf9748b0b};
    const unsigned icon=Hash("GENERIC_ICONS"),total=Hash("TOTAL_INFRACTIONS_TEXT");
    const unsigned header=Hash("INFRACTIONS_HEADER_GROUP");
    if(!mask && !displayedInfractions_)return;
    for(unsigned fresh=mask & ~displayedInfractions_ & 0xff;fresh;fresh&=fresh-1) {
        for(unsigned hash:groups) {
            auto* group=hud_.FindHash(hash);
            if(!group || (!(group->flags&1u) && group->currentScriptHash!=kHide))continue;
            EnableHudTree(hud_,hash);
            group->SelectScript(0x5079c8f8u);
            Language(hud_,hash,names[std::countr_zero(fresh)]);
            break;
        }
        EnableHudTree(hud_,header);
        EnableHudTree(hud_,icon);
        EnableHudTree(hud_,total);
        if(auto* object=hud_.FindHash(icon))object->SelectScript(0x5079c8f8u);
        if(auto* object=hud_.FindHash(total))object->SelectScript(kShow);
        Number(hud_,total,std::popcount(mask));
    }
    const bool visible=mask && std::any_of(std::begin(groups),std::end(groups),[&](unsigned hash){
        auto* group=hud_.FindHash(hash);
        return group && !(group->flags&1u) && group->currentScriptHash!=kHide;
    });
    if(auto* title=hud_.FindHash(header);!visible && title && !(title->flags&1u)) {
        for(unsigned hash:groups)Visible(hud_,hash,false);
        Visible(hud_,header,false);
        if(auto* object=hud_.FindHash(icon);object && (object->currentScriptHash==0x5079c8f8u ||
           object->currentScriptHash==0x03826a28u))object->SelectScript(0x033113acu);
        Visible(hud_,total,false);
    }
    displayedInfractions_=mask;
}

void NativeRaceScreens::DragShiftEvents(std::span<const car::ShiftEventPayload> events,unsigned grade) {
    for(const auto& event:events)if(event.kind==car::ShiftEventKind::PlayerShift && event.gear>int(event.previousGear)){
        dragShiftPending_=1;dragShiftResult_=int(grade);
    }
}
void NativeRaceScreens::UpdateDragHud(const RaceHudState& value) {
    struct Publication final:DialPublication {
        NativePackage& package;
        explicit Publication(NativePackage& p):package(p){}
        bool Matches(void* p,unsigned hash)override{return p&&static_cast<NativeObject*>(p)->currentScriptHash==hash;}
        void Select(void* p,unsigned hash)override{if(p)static_cast<NativeObject*>(p)->SelectScript(hash);}
        void Mark(void* p)override{if(p)static_cast<NativeObject*>(p)->flags|=0x02400001u;}
        void Clear(void* p)override{if(p)EnableHudTree(package,static_cast<NativeObject*>(p)->hash);}
        void Field(void* p,unsigned hash)override{if(p)Language(package,static_cast<NativeObject*>(p)->hash,hash);}
        void Pair(void*,const unsigned*,unsigned)override{}
        void Quaternion(void*,const float*)override{}
    } publication(hud_);
    static const ShiftText text{"PulseBlue","PulseGreen","OVERHEAT_PULSE","PulseRed",{"EARLY","GOOD","PERFECT","OVERREV"}};
    NativeShiftUpdater shift{hud_.FindHash(Hash("Shift_light")),hud_.FindHash(Hash("ENGINE_HEAT_SHIFTLIGHT_GROUP")),
        hud_.FindHash(Hash("SHIFT_GROUP")),hud_.FindHash(Hash("ShiftMessage")),hud_.FindHash(Hash("ShiftMessage_Shadow")),
        value.gear,int(value.dragShiftGrade),dragShiftPending_,dragShiftResult_,0,value.dragHeat,publication,text};
    shift.Update();dragShiftPending_=shift.pending;
    if(auto* needle=hud_.FindHash(Hash("3rdPersonNeedle")))TachNeedle(*needle,value.engineRpm,value.maximumRpm,true);
    const char gear=value.gear>=2&&value.gear<=9?char('1'+value.gear-2):value.gear==0?'R':'N';
    String(hud_,Hash("3rdPersonGear"),Ascii(std::string(1,gear)));
    if(auto* label=hud_.FindHash(Hash("3rdPersonGear"));label&&label->slots.size()>=4)
        for(unsigned i=0;i<4;++i)label->slots[i]=255;
    const unsigned speed=unsigned(std::clamp(std::fabs(value.speedMetresPerSecond)*(value.metric?3.6f:2.23699f),0.f,999.f));
    Number(hud_,Hash("SPEED_DIGIT_1"),speed%10);
    Number(hud_,Hash("SPEED_DIGIT_2"),(speed/10)%10);
    Number(hud_,Hash("SPEED_DIGIT_3"),speed/100);
    Visible(hud_,Hash("SPEED_DIGIT_2"),speed>=10);Visible(hud_,Hash("SPEED_DIGIT_3"),speed>=100);
    Language(hud_,Hash("3rdPersonSpeedUnits"),value.metric?0x8569a25fu:0x8569ab44u);
}
void NativeRaceScreens::ApplyMinimapMode(std::uint8_t mode) {
    if(hud_.Hash()!=Hash("HUD_SingleRace.fng"))return;
    // SelectDrivingFeatures57CA60 publishes heat4000 and map10000 from
    // the same live +3C/+3D setting, including pursuit Challenge events.
    for(unsigned hash:{0xc46a80a9u,0x862824c9u,0x4b2cbe1bu,0x7f91da62u,0xc30ea0a9u})
        if(auto* object=hud_.FindHash(hash))object->flags=(object->flags&~1u)|unsigned(mode==2);
}
void NativeRaceScreens::Update(const RaceHudState& value) {
    // SetRacerLapsCompleted58C590 displays the previously published lap timer
    // before replacing it with the first sample of the next lap.
    if(value.lap>displayedLap_ && value.lap<=value.laps)
        PublishRaceTime(displayedLapSeconds_,0x7a6f9f0au,"%s\n%s",0x8ab83edbu,Hash("TIMER_ICON"));
    displayedLap_=value.lap;
    displayedLapSeconds_=value.lapSeconds;
    if(value.speedbreakerActive!=gameBreakerPresentation_) {
        // EPursuitBreaker641670 calls HUD+10, FadeAll569570, with !enabled.
        // Dispatch both authored package messages in their original order.
        hudEvents_.Dispatch(hud_,{value.speedbreakerActive?0x54c20a66u:0xbcc00f05u});
        hudEvents_.Dispatch(hud_,{Hash(value.speedbreakerActive?"ACTIVATE":"DEACTIVATE")});
        gameBreakerPresentation_=value.speedbreakerActive;
    }
    // LocalPlayer6F16E0 forwards the engine's live PSI to TurboMeter57BB40.
    Visible(hud_,Hash("TURBO_GROUP"),hasInduction_ && Settings().gauges);
    if(hasInduction_)if(auto* dial=hud_.FindHash(Hash("3rdperson_TurboDial"))){
        const float turn=math::WithPrecision([&]<class Real>() {
            const Real fraction=(Real(value.inductionPressure)+Real(20))*Real(.025f);
            return math::StoreCalculation32(value.drag?-(fraction*Real(70)+Real(200)):Real(45)-fraction*Real(90));
        });
        PublishGaugeTurn(*dial,turn);
    }
    // RaceInformation::Update_57a900 and SpeedometerGroup::Update_57abb0.
    // PursuitBoard::Update 57AEE0 publishes duration and reputation to
    // these two strings inside the authored pursuit panel.
    // PursuitBoard::SetLevel (595A40) sends a priority-five generic message
    // on the transition to a full busted meter.
    if(value.busted&&!bustedMessageVisible_) {
        auto* group=hud_.FindHash(0xe0ba07ecu);
        auto* message=hud_.FindHash(0x32a7a521u);
        if(group&&message) {
            EnableHudTree(hud_,group->hash);
            group->SelectScript(0x001744b3u);
            Language(hud_,message->hash,0x532b5186u);
            message->SelectScript(0x9d73bc15u);
            Visible(hud_,0x6dd754ecu,false);
            Visible(hud_,0xcaec9d04u,false);
            splitScript_=0x9d73bc15u;noticePriority_=5;
        }
    }
    bustedMessageVisible_=value.busted;
    if(value.neighbourhoodName!=neighbourhoodName_) {
        neighbourhoodName_=value.neighbourhoodName;
        // GenericMessage568030 accepts another notice of equal priority.
        if(neighbourhoodName_ && noticePriority_<=1) {
            auto* group=hud_.FindHash(0xe0ba07ecu);
            auto* message=hud_.FindHash(0x32a7a521u);
            if(group&&message) {
                EnableHudTree(hud_,group->hash);
                group->SelectScript(0x001744b3u);
                Language(hud_,message->hash,neighbourhoodName_);
                message->SelectScript(0xa19bb14cu);
                Visible(hud_,0x6dd754ecu,false);
                Visible(hud_,0xcaec9d04u,false);
                splitScript_=0xa19bb14cu;noticePriority_=1;
            }
        }
    }
    UpdateInfractions(value.inPursuit?value.pursuitInfractions:0);
    // PlayerHudUpdate6F17F2 skips PursuitBoard in a non-pursuit race.
    // FEngHud::SelectSessionFeatures57CA60 selects RaceInformation for an
    // ordinary race, or PursuitBoard for free roam / a pursuit-flagged race.
    // Police activity alone must not replace a Tollbooth's remaining clock
    // with pursuit duration or put BOUNTY over COMPLETE.
    const bool raceInformation=!value.freeRoam && !value.pursuitRace;
    const bool showPursuitBoard=value.inPursuit && !raceInformation;
    // PlayerHudUpdate6F2051 resets the maximum for a new pursuit activity,
    // independently of which panel owns the upper-right HUD.
    if(value.inPursuit && !pursuitActive_)pursuitCostMaximum_=0;
    pursuitActive_=value.inPursuit;
    if(showPursuitBoard!=pursuitBoardVisible_) {
        pursuitBoardVisible_=showPursuitBoard;
        for(auto name:{"MILESTONE_INFO_GROUP","MILESTONE_ICON_GROUP"}) {
            const bool show=showPursuitBoard && milestoneCount_!=0;
            Visible(hud_,Hash(name),show);
            if(auto* group=hud_.FindHash(Hash(name)))group->SelectScript(show?0x5079c8f8u:0x033113acu);
        }
        if(hud_.Hash()==Hash("HUD_SingleRace.fng"))for(unsigned hash:{0x062743f5u,0x839e7d77u})
            if(auto* object=hud_.FindHash(hash))
                object->SelectScript(showPursuitBoard?0x033113acu:0x5079c8f8u);
        if(!showPursuitBoard) {
            pursuitCooldownVisible_=false;
            if(auto* object=hud_.FindHash(0x84a226ecu))object->SelectScript(0x033113acu);
        }
        // PursuitBoard 59FC80 expands these independent feature records.
        // The Busted/Evade strip and cop counters are outside the timer.
        if(showPursuitBoard) {
            for(unsigned hash:{0xde89e070u,0x8674e6d4u,0x7b422ba3u,0xe0b1430bu})
                EnableHudTree(hud_,hash);
            // Separate timed/helicopter and count-change effects start hidden.
            for(unsigned hash:{0x6a144066u,0x8c20a763u,0xc0a0193cu,0x3b9919a8u,
                               0x9cc2cc18u,0x9e6e7af2u,0x88e7ec2eu})
                Visible(hud_,hash,false);
        }
        for(unsigned hash:{0xde89e070u,0x8674e6d4u,0x7b422ba3u,0xe0b1430bu}) {
            if(auto* object=hud_.FindHash(hash))object->SelectScript(showPursuitBoard?0x5079c8f8u:0x033113acu);
        }
    }
    if(showPursuitBoard) {
        String(hud_,0xfc39cb0au,ElapsedTime(value.pursuitSeconds,4u));
        String(hud_,0x875e92ebu,Ascii(FormatNativeCareerAmount(value.pursuitBounty)));
        // PursuitBoard::Update57AEE0: active, destroyed, damaged cops.
        Number(hud_,0x814918cau,value.pursuitCops);
        Number(hud_,0xa16f9f1eu,value.pursuitCopsDestroyed);
        Number(hud_,0x5fa70d4cu,value.pursuitCopsDamaged);
        // 57AEE0 keeps two anchored halves per side. Their authored centre
        // and extent survive repeated updates and race restarts.
        const float meter=std::clamp(value.pursuitMeter,-1.f,1.f);
        const bool cooling=meter<=-1.f;
        const auto select=[&](unsigned hash,unsigned script) {
            if(auto* object=hud_.FindHash(hash);object&&object->currentScriptHash!=script)
                object->SelectScript(script);
        };
        if(cooling!=pursuitCooldownVisible_) {
            pursuitCooldownVisible_=cooling;
            if(cooling)EnableHudTree(hud_,0x84a226ecu);
            select(0x7b422ba3u,cooling?0x033113acu:0x5079c8f8u);
            select(0x84a226ecu,cooling?0x13f51124u:0x033113acu);
            Visible(hud_,0x5c2a4f20u,false);
        }
        const auto bar=[&](unsigned index,unsigned hash,float fraction,bool farCorner) {
            if(auto* object=hud_.FindHash(hash);object&&object->slots.size()>0x38/4) {
                const auto art=pursuitBarArt_[index];
                const float width=art.width*fraction;
                object->slots[0x38/4]=std::bit_cast<unsigned>(width);
                object->slots[0x1c/4]=std::bit_cast<unsigned>(art.centre+(farCorner?1.f:-1.f)*(art.width-width)*.5f);
            }
        };
        if(cooling)bar(4,0xcf817638u,std::clamp(value.cooldownProgress,0.f,1.f),false);
        else {
            bar(0,0xe0e0169bu,meter>.5f?2*(meter-.5f):0,true);
            bar(1,0x8eeebd33u,meter>.5f?.9f:meter>.1f?2*meter-.1f:0,true);
            bar(2,0x8e3653a6u,meter<-.5f?1:meter<-.1f?-2*meter-.1f:0,false);
            bar(3,0x30f39a6fu,meter<-.5f?-2*(meter+.5f):0,false);
            select(0xe0e0169bu,meter>.5f?0x026ded57u:0x001744b3u);
            select(0x30f39a6fu,meter<-.5f?0x026ded57u:0x001744b3u);
            select(0x47a4e2a9u,std::abs(meter)<.1f?0x03826a28u:0x001ca7c0u);
        }
    }
    // SetCostToState566980 accepts signed increases only while in pursuit.
    // Update5668F0 keeps the notice for 120 HUD updates, including the tail
    // after the pursuit ends; receiving zero only resets the maximum.
    const unsigned char enabled=value.inPursuit;
    SetHudCostToState({enabled,pursuitCostMaximum_,pursuitCostFrames_},std::bit_cast<int>(value.pursuitCostToState));
    const bool showCost=pursuitCostFrames_!=0;
    if(showCost) {
        --pursuitCostFrames_;
        Language(hud_,0x64247241u,0x3dd874c5u);
        String(hud_,0x3ff5f33cu,Ascii(FormatNativeCareerAmount(unsigned(pursuitCostMaximum_))));
    }
    if(showCost!=pursuitCostVisible_) {
        pursuitCostVisible_=showCost;
        if(auto* group=hud_.FindHash(Hash("CTS_GROUP")))
            group->SelectScript(Hash(showCost?"APPEAR":"LEAVE"));
    }
    if(hud_.Hash()==Hash("HUD_SingleRace.fng")) {
        // HeatMeter::UpdateMultiplierDisplay 5666A0 prints the entire
        // integer part, including pursuit levels above the career garage cap.
        const float multiplier=value.pursuitHeat;
        if(multiplier>=1.f) {
            char heat[16];
            std::snprintf(heat,sizeof heat,"x%u",unsigned(math::IntegerConversion::ToInt32FromFloat(multiplier)));
            String(hud_,0x7f91da62u,Ascii(heat));
        }
        const float fraction=multiplier-std::trunc(multiplier);
        Meter(hud_,0x862824c9u,2*std::min(fraction,.5f));
        Meter(hud_,0x4b2cbe1bu,fraction>.5f?2*(fraction-.5f):0.f);
        MeterScript(hud_,0x6f85ed55u,multiplier>0.f?
            fraction>.75f?0xda600155u:0x77031c70u:0x001744b3u);
        if(auto* caption=hud_.FindHash(0x7f91da62u)) {
            if(multiplier>=1.f) {
                MeterScript(hud_,caption->hash,fraction<.5f?0x41e1fedcu:0x001744b3u);
                caption->flags=(caption->flags&~1u)|0x02400000u;
            } else caption->flags|=0x02400001u;
        }
    }
    // PlayerHudUpdate 6F1DA5 publishes the remaining race clock when the
    // event has a time limit; RaceInformation 57A900 switches the tally art.
    String(hud_,Hash("CurrentLapTime"),ElapsedTime(value.tollbooth?value.countdownSeconds:value.lapSeconds,4u));
    if(value.tollbooth!=tollboothVisible_) {
        tollboothVisible_=value.tollbooth;
        if(value.tollbooth)EnableHudTree(hud_,Hash("Milestone_TollBooth"));
        if(auto* group=hud_.FindHash(Hash("Milestone_TollBooth")))
            group->SelectScript(value.tollbooth?0x5079c8f8u:kHide);
        Visible(hud_,Hash("POSITION_GROUP"),!value.tollbooth);
        if(!value.tollbooth)if(auto* group=hud_.FindHash(Hash("POSITION_GROUP")))
            group->SelectScript(0x001744b3u);
    }
    Number(hud_,0x1cddd8d0u,value.tollboothsCrossed);
    Number(hud_,0x18a7acd2u,value.tollbooths);
    Number(hud_,0x9c183bf8u,value.position);Number(hud_,0x3bbd6268u,value.racers);
    char counter[32];
    if(value.circuit)std::snprintf(counter,sizeof counter,"%u/%u",value.lap,value.laps);
    else std::snprintf(counter,sizeof counter,"%u%%",unsigned(std::clamp(value.progress,0.f,1.f)*100));
    String(hud_,0x9cb5c95du,Ascii(counter));
    // RaceInformation::Update_57A900 switches this label, not its visibility.
    Language(hud_,Hash("Complete_Text"),value.circuit?0x0000bf9cu:0x59bb1918u);
    Visible(hud_,Hash("Complete_Text"),raceInformation && optionsController_.Settings().lapInformation);
    Visible(hud_,Hash("SpeedometerGroup"),optionsController_.Settings().gauges);
    Visible(hud_,Hash("GaugeCluster"),!value.drag && optionsController_.Settings().gauges);
    if(value.drag)Visible(hud_,Hash("RPM"),optionsController_.Settings().gauges);
    Visible(hud_,Hash("RaceInformationGroup"),raceInformation && optionsController_.Settings().raceInformation);
    Visible(hud_,Hash("CurrentLapTime"),raceInformation && optionsController_.Settings().lapInformation);
    std::vector<RaceHudEntrant> entrants(value.entrants.begin(),value.entrants.end());
    std::stable_sort(entrants.begin(),entrants.end(),[](const auto& a,const auto& b){return a.position<b.position;});
    const bool leaderboard=raceInformation && !value.tollbooth && optionsController_.Settings().leaderboard && !entrants.empty();
    // Keep caption scripts running: selecting visibility scripts every frame
    // would restart HIDE before NativeLeaderBoard can observe its completion.
    if(!entrants.empty())UpdateRaceBoard(hud_,*text_,value,entrants,leaderboard,
        leaderboardCountdown_,leaderboardAlternate_);
    else Visible(hud_,Hash("LeaderBoardGroup"),false);
    for(unsigned i=1;i<=4;++i)
        Visible(hud_,Hash("OL_ICON_"+std::to_string(i+1)),false);
    const float speed=std::fabs(value.speedMetresPerSecond)*(value.metric?3.6f:2.23699f);
    const unsigned shown=unsigned(std::clamp(speed,0.f,999.f));
    Number(hud_,Hash("SPEED_DIGIT_1"),shown%10);
    Number(hud_,Hash("SPEED_DIGIT_2"),(shown/10)%10);
    Number(hud_,Hash("SPEED_DIGIT_3"),shown/100);
    Visible(hud_,Hash("SPEED_DIGIT_1"),true);
    Visible(hud_,Hash("SPEED_DIGIT_2"),shown>=10);
    Visible(hud_,Hash("SPEED_DIGIT_3"),shown>=100);
    Language(hud_,Hash("3rdPersonSpeedUnits"),value.metric?0x8569a25fu:0x8569ab44u);
    Visible(hud_,Hash("3rdPersonSpeedUnits"),optionsController_.Settings().gauges);
    if(auto* needle=hud_.FindHash(Hash("3rdPersonNeedle")))
        TachNeedle(*needle,value.engineRpm,value.maximumRpm);
    const char gear=value.gear>=2&&value.gear<=9?char('1'+value.gear-2):value.gear==0?'R':'N';
    String(hud_,Hash("3rdPersonGear"),Ascii(std::string(1,gear)));
    if(auto* label=hud_.FindHash(Hash("3rdPersonGear"));label&&label->slots.size()>=4) {
        label->slots[0]=label->slots[1]=label->slots[2]=0;
        label->slots[3]=255;
        // Tachometer57A6E0 calls FEString::Format, which marks a live literal (+400002). Retain
        // the FNG right alignment and scale witnessed in the i686 object.
        label->flags|=0x00400002u;
    }
    Visible(hud_,Hash("Shift_light"),value.redlineRpm>0&&value.engineRpm>=value.redlineRpm);
    // LocalPlayer::UpdateHud (6F1769) forwards the engine's actual charge.
    // Its icon uses separate empty, draining and charging scripts (5683A0).
    const float reservoirWidth=value.drag?-48.f:175.f;
    Meter(hud_,0xedfb6d37u,value.nitrousCharge,reservoirWidth);
    MeterScript(hud_,0x27ddf583u,value.nitrousCharge<=0.f?0x001744b3u:
        value.nitrousCharge<previousNitrousCharge_?0x03826a28u:0x77031c70u);
    previousNitrousCharge_=value.nitrousCharge;
    Meter(hud_,Hash("Speedbreaker_Meter_Multi_Image"),value.speedbreakerLevel,reservoirWidth);
    // SpeedBreakerMeter568460's sign depends on the reservoir, not on
    // the active flag; draining changes the real mask value above.
    MeterScript(hud_,Hash("SPEEDBREAKER_METER_ICON_GROUP"),
        value.speedbreakerLevel>0?0x77031c70u:0x001744b3u);
    if(value.drag)UpdateDragHud(value);
}
bool NativeRaceScreens::ShowPursuitRewards(NativePackageRegistry& registry,NativeTextResources& text,
        const ai::NativePursuitSnapshot& result,std::span<const race::native::NativeCareerMilestone> awarded,
        std::span<const race::native::NativeCareerMilestone> milestones,std::string& error,
        const NativePursuitChallengeReward* challenge,bool epic) {
    if (mode_ != Mode::Race) {
        error = "pursuit outcome requires the driving HUD";
        return false;
    }
    Start(background_,backgroundEvents_);
    if(!rewards_.Open(registry,text,result,awarded,milestones,error,challenge,epic))return false;
    challengeRewards_=challenge!=nullptr||epic;
    if(challengeRewards_)mode_=Mode::Results;
    return true;
}
void NativeRaceScreens::Pause() {

    if(mode_!=Mode::Race)return;
    // ScreenPackageStack::RaiseBackground opens this authored package once
    // for the first game-flow-6 modal; its scripts supply the dimming.
    mode_=Mode::Pause;selection_=0;Start(background_,backgroundEvents_);Start(pause_,overlayEvents_);
    SelectPause();
}
void NativeRaceScreens::Busted(bool allowFreeRoam,bool challenge) {
    // Arrest NIS completion posts EPause(0,1,0), not a post-race result.
    restrictedPause_=true;restrictedFreeRoam_=allowFreeRoam;restrictedChallenge_=challenge;
    mode_=Mode::Race;Pause();
}
bool NativeRaceScreens::PublishSplitTime(float seconds,bool leading) {
    if(Settings().splitTime==4)return true;
    return PublishRaceTime(seconds,0x7771a159u,leading?"%s\n+%s":"%s\n-%s",
        leading?0xa19bb14cu:0x5230faf6u,0);
}
bool NativeRaceScreens::PublishRaceTime(float seconds,unsigned captionHash,const char* format,unsigned style,unsigned iconHash) {
    if(mode_!=Mode::Race || freeRoam_ || !text_)return false;
    auto* message=hud_.FindHash(0x32a7a521u);
    auto* group=hud_.FindHash(0xe0ba07ecu);
    if(!message || !group || splitScript_)return false;
    auto* icon=hud_.FindHash(0x6dd754ecu);
    if(std::none_of(message->scripts.begin(),message->scripts.end(),[&](const auto& script){return script.hash==style;}))return false;
    int ticks=math::WithPrecision([&]<class Real>() {
        return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(
            math::RoundCalculation<Real>(Real(seconds)*Real(4000))+Real(.5f)));
    });
    char elapsed[16],line[32];FormatElapsedTimeText(ticks,elapsed,4);
    const auto* caption=text_->LookupExact(captionHash);
    if(!caption)caption=text_->Lookup(0x9bb9ccc3u);
    std::snprintf(line,sizeof(line),format,caption,elapsed);
    std::vector<unsigned short> wide(std::strlen(line)+1);
    text_->Widen(line,wide);
    // GenericMessage::Show568030 publishes this group and text script. The
    // authored script controls duration, colour and zoom; no fixed timer.
    EnableHudTree(hud_,group->hash);
    group->SelectScript(0x001744b3u);
    String(hud_,message->hash,std::u16string(wide.begin(),std::find(wide.begin(),wide.end(),0)));
    message->SelectScript(style);
    Visible(hud_,0xcaec9d04u,false);
    if(iconHash && icon) {
        EnableHudTree(hud_,icon->hash);
        icon->resourceHash=iconHash;
        icon->SelectScript(0x609f6b15u);
    } else Visible(hud_,0x6dd754ecu,false);
    splitScript_=style;noticePriority_=3;return true;
}
void NativeRaceScreens::PublishSlowSpeedCamera() {
    // HUD.ShowMessage("HUD_TOO_SLOW") uses the localized message and priority five.
    if(mode_!=Mode::Race || !text_)return;
    auto* group=hud_.FindHash(0xe0ba07ecu);auto* message=hud_.FindHash(0x32a7a521u);
    if(!group||!message)return;
    EnableHudTree(hud_,group->hash);group->SelectScript(0x001744b3u);
    Language(hud_,message->hash,Hash("HUD_TOO_SLOW"));
    message->SelectScript(0x8ab83edbu);
    Visible(hud_,0x6dd754ecu,false);Visible(hud_,0xcaec9d04u,false);
    splitScript_=0x8ab83edbu;noticePriority_=5;
}
void NativeRaceScreens::PublishSpeedtrapNotice(float metresPerSecond) {
    // NotifySpeedTrapTriggered60A7B0 -> GenericMessage::Show568030.
    // Equal-priority notices replace/restart each other; a busted notice
    // owns priority five and cannot be displaced by this priority three.
    if(bustedMessageVisible_ || mode_!=Mode::Race || !text_)return;
    auto* message=hud_.FindHash(0x32a7a521u);
    auto* group=hud_.FindHash(0xe0ba07ecu);
    auto* icon=hud_.FindHash(0x6dd754ecu);
    if(!message||!group||!icon)return;
    const bool metric=Settings().metric;
    const float display=math::WithPrecision([&]<class Real>(){
        return math::StoreCalculation32(Real(metresPerSecond)*Real(metric?3.6f:2.23699f));
    });
    const auto* units=text_->Lookup(metric?0x8569a25fu:0x8569ab44u);
    char line[64];std::snprintf(line,sizeof line,"+%0.0f %s",double(display),units?units:"");
    std::vector<unsigned short> wide(std::strlen(line)+1);text_->Widen(line,wide);
    EnableHudTree(hud_,group->hash);group->SelectScript(0x001744b3u);
    String(hud_,message->hash,std::u16string(wide.begin(),std::find(wide.begin(),wide.end(),0)));
    message->SelectScript(0x8ab83edbu);
    EnableHudTree(hud_,icon->hash);icon->resourceHash=Hash("SPEEDTRAP_FLASHER_ICON");
    icon->SelectScript(0x609f6b15u);
    splitScript_=0x8ab83edbu;noticePriority_=3;
}
void NativeRaceScreens::SelectPause() {
    // Keys and payloads come from PauseMenuScreen's own catalogue.
    Language(pause_,0x863404b5u,restrictedPause_?0x376eb982u:0x6c839fbeu);
    Visible(pause_,0x812a09d4u,!restrictedPause_);
    const unsigned help=TuningSelected()?0x6a3672a2u:!restrictedPause_&&selection_+1==PauseCount()?0x2b5a03a8u:
        restrictedPause_?(selection_==1?(career_?0x3c14c420u:
        restrictedChallenge_?0xe950b7afu:kBustedHelp[1]):kBustedHelp[selection_]):freeRoam_?kFreeRoamHelp[selection_]:
        canAbandonToFreeRoam_?kCareerRaceHelp[selection_]:
        selection_==2 && career_?0x3c14c420u:kPauseHelp[selection_];
    Language(pause_,0x47ff4e7cu,help);
    Language(pause_,0x5e7b09c9u,help);
    Language(pause_,0x0dfb7a2eu,help);
    PublishPauseIcons();
    if(auto* object=pause_.FindHash(0x47ff4e7cu))overlayEvents_.SelectAttached(pause_,object->guid);
}
void NativeRaceScreens::PublishPauseIcons() {
    if(!pauseSource_)return;
    const auto* master=pauseSource_->FindHash(Hash("OPTION_MASTER"));
    if(!master)return;
    const unsigned count=PauseCount();
    const float centre=master->FloatAt(0x1c),cross=master->FloatAt(0x20);
    Visible(pause_,master->hash,false);
    // IconScroller::FillWindow / AdvanceItem: two dot bookends per side,
    // the same 350-unit viewport and cubic displacement as the native menu.
    float selectedPosition=0;
    for(unsigned i=1;i<selection_+3;++i)
        if(const auto* source=pauseSource_->FindHash(Hash("option_"+std::to_string(i))))
            selectedPosition+=source->FloatAt(0x38)-5.f;
    float position=0;
    for(unsigned i=1;i<=10;++i) {
        const auto hash=Hash("option_"+std::to_string(i));
        auto* image=pause_.FindHash(hash);
        const auto* source=pauseSource_->FindHash(hash);
        if(!image||!source||image->slots.size()<16)continue;
        if(i>count+4){Visible(pause_,hash,false);continue;}
        const float width=source->FloatAt(0x38),height=source->FloatAt(0x3c);
        const float target=position-selectedPosition+centre;
        const float mix=float(math::TrapezoidWindow(target,centre,350.f,width));
        const float remain=1.f-mix;
        const float step=remain*remain*remain*width;
        const float x=target<centre?target+step:target-step;
        const bool option=i>=3&&i<count+3;
        image->resourceHash=option?(!restrictedPause_&&i-3+1==count?0x520de4e3u:
            !restrictedPause_&&tuningShown_&&i-3+2==count?0x483238fdu:
            restrictedPause_?kBustedIcons[i-3]:freeRoam_?kFreeRoamIcons[i-3]:
            canAbandonToFreeRoam_?kCareerRaceIcons[i-3]:kPauseLabels[i-3]):0x43b6310fu;
        image->slots[0x1c/4]=std::bit_cast<unsigned>(x);
        image->slots[0x20/4]=std::bit_cast<unsigned>(cross);
        image->slots[0x38/4]=std::bit_cast<unsigned>(mix*width);
        image->slots[0x3c/4]=std::bit_cast<unsigned>(mix*height);
        image->slots[0]=0x40;image->slots[1]=0xae;image->slots[2]=0xff;
        image->slots[3]=unsigned(255.f*mix)&255u;
        if(option&&i-3==selection_)image->flags&=~0x4000000u;
        else image->flags|=0x4000000u;
        Visible(pause_,hash,x>=centre-175.f&&x<=centre+175.f);
        position+=width-5.f;
    }
}
void NativeRaceScreens::Finish(std::span<const RaceResult> racers,bool timeExpired,bool speedtrap,unsigned failureHash,unsigned raceType,unsigned laps) {
    careerFinish_=confirmCareerFinish_=false;
    raceResults_.clear();resultPage_=resultSelected_=0;resultRaceType_=raceType;resultLaps_=laps;
    speedtrapResults_.clear();speedtrapPage_=speedtrapSelected_=0;
    tollboothResults_=false;
    // Flow-6 result screens raise the same authored modal background as pause.
    mode_=Mode::Results;Start(background_,backgroundEvents_);Start(results_,overlayEvents_);
    // StatsPanel_Draw57D570 suppresses the racer name and shoulder controls
    // when the session contains only one racer.
    Visible(results_,0x8a41f5b9u,racers.size()>1);
    // PostRaceResultsScreen::PublishSummaryHeadings and numbered StatsPanel rows.
    Language(results_,0x586ab4a6u,0x96b05f47u);
    Language(results_,0x44ac8987u,0xce678ad3u);
    Language(results_,0x30ee5e68u,speedtrap?0x7540fb04u:0xb67da102u);
    Language(results_,0x2d691760u,0xff115fffu);
    // InitializeRaceState selects this title object; PublishSummaryHeadings
    // replaces the package's authored title with the summary caption.
    Language(results_,0x6f2315c4u,0xd0b8aa33u);
    std::vector<RaceResult> ordered(racers.begin(),racers.end());
    std::stable_sort(ordered.begin(),ordered.end(),[](const auto& a,const auto& b){return a.position<b.position;});
    for(unsigned i=1;i<=12;++i) {
        Visible(results_,Hash("LINE"+std::to_string(i)+"_GROUP"),i<=ordered.size());
        if(i>ordered.size())continue;
        const auto& result=ordered[i-1];
        // GenericResult_Draw5953F0 publishes place in COLUMN1 and name in COLUMN2.
        Number(results_,Hash("COLUMN1_DATA"+std::to_string(i)),result.position);
        String(results_,Hash("COLUMN2_DATA"+std::to_string(i)),result.name);
        if(speedtrap && result.finished){
            const float score=math::WithPrecision([&]<class Real>(){
                return math::StoreCalculation32(optionsController_.Settings().metric?Real(result.speedtrapScore):
                    Real(result.speedtrapScore)*Real(.27778f)*Real(2.23699f));
            });
            const auto* units=text_->Lookup(optionsController_.Settings().metric?0x8569a25fu:0x8569ab44u);
            String(results_,Hash("COLUMN3_DATA"+std::to_string(i)),FormatRaceSpeed(*text_,score,units));
        }else{
            const unsigned third=Hash("COLUMN3_DATA"+std::to_string(i));
            if(result.statusHash)Language(results_,third,result.statusHash);
            else if(result.finished&&!timeExpired)String(results_,third,ElapsedTime(result.elapsedSeconds,0));
            else Language(results_,third,0x0fc1bf40u);
        }
    }
    if(auto* accept=results_.FindHash(0x47ff4e7cu))overlayEvents_.SelectAttached(results_,accept->guid);
    if(failureHash)Language(results_,0x2d691760u,failureHash);
    if(speedtrap){
        speedtrapResults_.assign(racers.begin(),racers.end());
        std::stable_sort(speedtrapResults_.begin(),speedtrapResults_.end(),[](const auto& a,const auto& b){return a.speedtrapRacer<b.speedtrapRacer;});
        PublishSpeedtrapResults();
    }else if(raceType<=3 && !racers.empty()){
        raceResults_.assign(racers.begin(),racers.end());
        std::stable_sort(raceResults_.begin(),raceResults_.end(),[](const auto& a,const auto& b){return a.racer<b.racer;});
        const auto player=std::find_if(raceResults_.begin(),raceResults_.end(),[](const auto& row){return row.player;});
        if(player!=raceResults_.end())resultSelected_=unsigned(player-raceResults_.begin());
        PublishRaceStatistics();
    }
}
void NativeRaceScreens::PublishRaceStatistics() {
    if(raceResults_.empty())return;
    const auto& selected=raceResults_[resultSelected_];
    const bool laps=resultRaceType_==1 || resultRaceType_==3,drag=resultRaceType_==2;
    // CyclePage/MoveRacer and StatsPanel_Draw57D570 use roster order, while
    // summary standings use rank. The selected racer survives page changes.
    String(results_,0xeb43ccb0u,selected.name);
    Visible(results_,0x8a41f5b9u,resultPage_!=0 && raceResults_.size()>1);
    if(auto* footer=results_.FindHash(0x445a862bu))footer->SelectScript(0x5079c8f8u);
    Language(results_,0x2d691760u,resultPage_==0?0xff115fffu:
        resultPage_==1?0x4e706980u:laps?0x9c8d7fe8u:0x34ba50ffu);
    Language(results_,0x6f2315c4u,resultPage_==0?0xd0b8aa33u:resultPage_==1?
        (laps?0x7b8f45dfu:0x1135f776u):0x8159a0b2u);
    for(unsigned hash:{0x586ab4a6u,0x44ac8987u,0x30ee5e68u})Visible(results_,hash,resultPage_!=1);
    if(resultPage_!=1){
        Language(results_,0x586ab4a6u,resultPage_==0?0x96b05f47u:laps?0x0000bf9cu:0xe8b7d527u);
        Language(results_,0x44ac8987u,resultPage_==0?0xce678ad3u:0x96b05f47u);
        Language(results_,0x30ee5e68u,0xb67da102u);
    }
    auto ordered=raceResults_;
    std::stable_sort(ordered.begin(),ordered.end(),[](const auto& a,const auto& b){return a.position<b.position;});
    const auto winner=std::find_if(ordered.begin(),ordered.end(),[](const auto& row){return row.position==1 && row.finished;});
    const auto elapsed=[](float seconds){return ElapsedTime(seconds,0);};
    const auto speed=[&](math::Calculation value){
        const float converted=math::WithPrecision([&]<class Real>(){
            const float mph=math::StoreCalculation32(Real(value)*Real(2.23699f));
            return Settings().metric?math::StoreCalculation32(Real(mph)*Real(1.60931f)):mph;
        });
        const auto* units=text_->Lookup(Settings().metric?0x8569a25fu:0x8569ab44u);
        return FormatRaceSpeed(*text_,converted,units);
    };
    struct Stat {unsigned label;std::u16string text;};
    std::vector<Stat> stats;
    const auto unavailable=[&](){const auto* value=text_->Lookup(0x0fc1bf40u);return Widen(*text_,value?value:"");};
    const auto gap=winner!=ordered.end() && winner->racer!=selected.racer?
        elapsed(std::fabs(winner->elapsedSeconds-selected.elapsedSeconds)):unavailable();
    if(drag){
        // 596CD0/596D60 read UpdateRacerProgress's actual threshold times;
        // 596DF0 reads the counter incremented by EPerfectShift63A720.
        stats.push_back({Settings().metric?0xb8cf16fcu:0xccbc22b3u,selected.speedAwardTime>0?elapsed(selected.speedAwardTime):unavailable()});
        stats.push_back({Settings().metric?0x1c6f2a82u:0x49fd5dcbu,selected.distanceAwardTime>0?elapsed(selected.distanceAwardTime):unavailable()});
        stats.push_back({0x680ac597u,Ascii(std::to_string(selected.perfectShifts))});
    }else{
        stats.push_back({0x0ef34382u,speed(selected.topSpeed)});
        stats.push_back({0x57f4140au,speed(selected.averageSpeed)});
    }
    stats.push_back({0xab44ed8bu,gap});
    if(laps){
        float smallest=0,largest=0;
        for(float time:selected.laps)if(time>0){if(!smallest||time<smallest)smallest=time;if(time>largest)largest=time;}
        // PublishDifference596BC0 requires at least two completed laps.
        stats.push_back({0x4121e8c4u,selected.completedLaps>=2?elapsed(largest-smallest):unavailable()});
    }
    stats.push_back({0x094bfdfcu,Ascii(std::to_string(selected.trafficCollisions))});
    const unsigned count=resultPage_==0?unsigned(ordered.size()):resultPage_==1?unsigned(stats.size()):laps?resultLaps_:5u;
    for(unsigned line=1;line<=12;++line){
        Visible(results_,Hash("LINE"+std::to_string(line)+"_GROUP"),line<=count);
        const auto first=Hash("COLUMN1_DATA"+std::to_string(line)),second=Hash("COLUMN2_DATA"+std::to_string(line)),third=Hash("COLUMN3_DATA"+std::to_string(line));
        Visible(results_,second,resultPage_!=1);
        if(line>count)continue;
        if(resultPage_==0){const auto& row=ordered[line-1];Number(results_,first,row.position);String(results_,second,row.name);
            if(row.statusHash)Language(results_,third,row.statusHash);
            else if(row.finished)String(results_,third,elapsed(row.elapsedSeconds));else Language(results_,third,0x0fc1bf40u);
        }else if(resultPage_==1){Language(results_,first,stats[line-1].label);String(results_,third,stats[line-1].text);
        }else if(laps){
            Number(results_,first,line);
            const float time=line<=selected.laps.size()?selected.laps[line-1]:0;
            unsigned rank=1;
            // Rank5DC320 compares this lap's positive times, not cumulative clocks.
            for(const auto& row:raceResults_)if(row.racer!=selected.racer && line<=row.laps.size() && row.laps[line-1]>0 && row.laps[line-1]<time)++rank;
            if(selected.retired && rank<=1){Language(results_,second,0x5d82dba2u);Language(results_,third,0x5d82dba2u);}
            else if(time>0){Number(results_,second,rank);String(results_,third,elapsed(time));}
            else{Language(results_,second,0x0fc1bf40u);Language(results_,third,0x0fc1bf40u);}
        }else{
            // Describe5956F0 formats five cumulative progress times: the last
            // row is the separately constructed finish timer (BuildSplitRows).
            const unsigned language=::nfs::text::GameLanguage::Current();
            const bool spaced=language==7 || language==13 || language==1 || language==2 || language==6;
            String(results_,first,Ascii(std::to_string(line*20)+(spaced?" %":"%")));
            const float time=line<=4?selected.splits[line-1]:selected.finished?selected.elapsedSeconds:0;
            const int rank=line<=4?selected.splitPositions[line-1]:int(selected.position);
            if(time>0){Number(results_,second,unsigned(rank));String(results_,third,elapsed(time));}
            else{Language(results_,second,0x0fc1bf40u);Language(results_,third,0x0fc1bf40u);}
        }
    }
}
void NativeRaceScreens::PublishSpeedtrapResults() {
    if(speedtrapResults_.empty())return;
    const auto& selected=speedtrapResults_[speedtrapSelected_];
    const auto speed=[&](unsigned target,float value,bool metres){
        const bool metric=Settings().metric;
        const float converted=math::WithPrecision([&]<class Real>(){
            if(metres)return math::StoreCalculation32(Real(value)*Real(metric?3.6f:2.23699f));
            return metric?value:math::StoreCalculation32(Real(value)*Real(.27778f)*Real(2.23699f));
        });
        const auto* unit=text_->Lookup(metric?0x8569a25fu:0x8569ab44u);
        // Describe595800 prints the checkpoint reading with no unit suffix.
        if(metres){
            const auto arg=memory::GameFormatArgument::Number(converted);
            String(results_,target,FormatRaceText(*text_,"%0.0f",std::span(&arg,1)));
        }else String(results_,target,FormatRaceSpeed(*text_,converted,unit));
    };
    // PublishSummaryHeadings, Publish5970E0 and PublishColumnHeadings.
    Language(results_,0x2d691760u,speedtrapPage_==0?0xff115fffu:speedtrapPage_==1?0x4e706980u:0xecd0e6a6u);
    Language(results_,0x6f2315c4u,speedtrapPage_==1?0xaef51e9du:speedtrapPage_==2?0x8159a0b2u:0xd0b8aa33u);
    Visible(results_,0x8a41f5b9u,speedtrapPage_!=0&&speedtrapResults_.size()>1);
    String(results_,0xeb43ccb0u,selected.name);
    if(auto* footer=results_.FindHash(0x445a862bu))footer->SelectScript(0x5079c8f8u);
    for(unsigned hash:{0x586ab4a6u,0x44ac8987u,0x30ee5e68u})Visible(results_,hash,speedtrapPage_!=1);
    if(speedtrapPage_!=1){
        Language(results_,0x586ab4a6u,speedtrapPage_==0?0x96b05f47u:0xee1edc76u);
        Language(results_,0x44ac8987u,speedtrapPage_==0?0xce678ad3u:0x96b05f47u);
        Language(results_,0x30ee5e68u,0x7540fb04u);
    }
    auto summary=speedtrapResults_;
    std::stable_sort(summary.begin(),summary.end(),[](const auto& a,const auto& b){return a.position<b.position;});
    const unsigned count=speedtrapPage_==0?unsigned(summary.size()):speedtrapPage_==1?3u:unsigned(selected.speedtrapMetresPerSecond.size());
    for(unsigned i=1;i<=12;++i){
        Visible(results_,Hash("LINE"+std::to_string(i)+"_GROUP"),i<=count);
        const auto first=Hash("COLUMN1_DATA"+std::to_string(i)),second=Hash("COLUMN2_DATA"+std::to_string(i)),third=Hash("COLUMN3_DATA"+std::to_string(i));
        Visible(results_,second,speedtrapPage_!=1);
        if(i>count)continue;
        if(speedtrapPage_==0){
            const auto& row=summary[i-1];Number(results_,first,row.position);String(results_,second,row.name);
            speed(third,row.speedtrapScore,false);
        }else if(speedtrapPage_==2){
            Number(results_,first,i);
            const float reading=selected.speedtrapMetresPerSecond[i-1];
            if(reading==0){Language(results_,second,0x0fc1bf40u);Language(results_,third,0x0fc1bf40u);}
            else{Number(results_,second,i<=selected.speedtrapRanks.size()?selected.speedtrapRanks[i-1]:0);speed(third,reading,true);}
        }else{
            constexpr unsigned labels[]{0xd57e02abu,0x6eeabe8cu,0x2e54b7edu};Language(results_,first,labels[i-1]);
            if(i==1)speed(third,selected.speedtrapScore,false);
            else if(i==2){
                const auto& values=selected.speedtrapMetresPerSecond;
                float smallest=values.empty()?0:values.front(),largest=smallest;
                for(unsigned j=1;j<values.size();++j){if(values[j]>0&&values[j]<smallest)smallest=values[j];if(values[j]>0&&values[j]>largest)largest=values[j];}
                if(smallest>0&&largest>0){
                    // SpreadLine596F30 narrows the difference of the original
                    // checkpoint-row cells before the usual score conversion.
                    const float spread=math::WithPrecision([&]<class Real>(){return math::StoreCalculation32(Real(largest)-Real(smallest));});
                    speed(third,spread,false);
                }else Language(results_,third,0x0fc1bf40u);
            }else{
                const auto winner=std::find_if(summary.begin(),summary.end(),[](const auto& row){return row.position==1&&row.finished;});
                if(winner==summary.end())Language(results_,third,0x0fc1bf40u);
                else{
                    const float difference=math::WithPrecision([&]<class Real>(){return math::StoreCalculation32(std::abs(Real(winner->speedtrapScore)-Real(selected.speedtrapScore)));});
                    speed(third,difference,false);
                }
            }
        }
    }
}
void NativeRaceScreens::FinishTollbooth(std::span<const float> remaining,bool expired,
        float topSpeed,float averageSpeed,int trafficCollisions) {
    Finish({},expired);
    tollboothResults_=true;resultStatistics_=false;
    tollboothTimes_.assign(remaining.begin(),remaining.end());
    resultTopSpeed_=topSpeed;resultAverageSpeed_=averageSpeed;resultTrafficCollisions_=trafficCollisions;
    // PostRaceResultsScreen::PublishOfflineSelection selects the
    // installed Exit/Statistics/Restart footer, with its own control art.
    if(auto* footer=results_.FindHash(0x445a862bu))footer->SelectScript(kShow);
    PublishTollboothResults();
}
// ShowSpeedTrap605730 selects setup mode 2 of InGamePhotoMaster.fng.
void NativeRaceScreens::ShowSpeedCamera(float metresPerSecond,int bounty) {
    careerFinish_=speedCameraPhoto_=true;
    mode_=Mode::CareerFinish;
    finishCamera_=finishSummary_=false;
    finishStarted_=static_cast<unsigned>(copy::publishedWallClockTicks);
    Start(finish_,finishEvents_);
    finishSummaryGroup_=Hash("SPEEDTRAP_GROUP");
    const bool metric=optionsController_.Settings().metric;
    const auto speed=math::WithPrecision([&]<class Real>(){
        return static_cast<double>(Real(metresPerSecond)*Real(metric?3.6f:2.23699f));
    });
    String(finish_,Hash("SPEEDTRAP_SPEED"),FormatRaceSpeed(*text_,speed,text_->Lookup(metric?0x8569a25fu:0x8569ab44u)));
    const auto value=memory::GameFormatArgument::Word(unsigned(bounty));
    if(const auto* format=text_->Lookup(0x060c058au))
        String(finish_,Hash("BOUNTY_TEXT"),FormatRaceText(*text_,format,std::span(&value,1)));
}
void NativeRaceScreens::ShowCareerFinish(unsigned textureKey,bool rival,float elapsed,
        float remaining,float finishSpeed,float cash,bool speedtrap,float speedtrapScore,unsigned raceMode) {
    // PostRacePresentation::ShowIncoming60AC20 opens PhotoFinish before the
    // statistics screen for an offline win. Keep its results instance resident.
    speedCameraPhoto_=false;careerFinish_=true;mode_=Mode::CareerFinish;
    finishCamera_=finishSummary_=false;
    finishStarted_=static_cast<unsigned>(copy::publishedWallClockTicks);
    Start(finish_,finishEvents_);
    const bool tollbooth=textureKey==Hash("PHOTOFINISH_TOOBOOTH");
    for(auto name:{"TOLL_BOOTH_GROUP","RIVAL_GROUP","SPRINT_GROUP"})
        if(auto* group=finish_.FindHash(Hash(name)))group->SelectScript(kHide);
    const char* group=tollbooth?"TOLL_BOOTH_GROUP":rival?"RIVAL_GROUP":"SPRINT_GROUP";
    finishSummaryGroup_=Hash(group);
    if(auto* image=finish_.FindHash(0x286a9cd4u)){
        image->resourceHash=textureKey;image->SelectScript(kHide);
    }
    if(auto* controls=finish_.FindHash(0x47ff4e7cu))controls->SelectScript(kHide);
    const float speed=math::WithPrecision([&]<class Real>(){
        if(speedtrap)return optionsController_.Settings().metric?speedtrapScore:
            math::StoreCalculation32(Real(speedtrapScore)*Real(.27778f)*Real(2.23699f));
        float value=math::StoreCalculation32(Real(finishSpeed)*Real(2.23699f));
        return optionsController_.Settings().metric?math::StoreCalculation32(Real(value)*Real(1.60931f)):value;
    });
    const auto* units=text_->Lookup(optionsController_.Settings().metric?0x8569a25fu:0x8569ab44u);
    using Argument=memory::GameFormatArgument;
    if(tollbooth){
        String(finish_,0x8bb39726u,FormatRaceSpeed(*text_,speed,units));
        String(finish_,0x424bb244u,ElapsedTime(elapsed,0u));
        String(finish_,0x8a7f929cu,u"+"+ElapsedTime(remaining,0u));
    }else{
        const auto* caption=text_->Lookup(speedtrap?0x7f54569du:0x00000474u);
        const unsigned row=rival?0x37bea03bu:0xab6aafddu;
        const Argument speedRow[]{Argument::Pointer(caption?caption:""),Argument::Number(speed),
                                  Argument::Pointer(units?units:"")};
        if(speedtrap){
            String(finish_,row,FormatRaceText(*text_,"%s: %$0.0f %s",speedRow));
        }else{
            // PublishRace formats the localized narrow line into 64 bytes before FE widens it.
            char time[32]{};
            int ticks=RaceTimeTicks(elapsed);
            FormatElapsedTimeText(ticks,time,0);
            const Argument timedRow[]{Argument::Pointer(time),speedRow[0],speedRow[1],speedRow[2]};
            String(finish_,row,FormatRaceText<64>(*text_,"%s %s %$0.0f %s",timedRow));
        }
    }
    const unsigned reward=tollbooth?0x42423e94u:rival?0x9f4df5bbu:0x3d1773ddu;
    // SummaryRows::PublishRace suppresses the reward widget in RaceStatus mode0.
    if(cash>0.f&&raceMode!=0){
        const auto* caption=text_->Lookup(0xb7f2b3c8u);
        const Argument rewardArgs[]{Argument::Pointer(caption?caption:""),Argument::Number(cash)};
        String(finish_,reward,FormatRaceText(*text_,"%s: %$0.0f",rewardArgs));
    }else finish_.SetTreeVisible(reward,false);
}
bool NativeRaceScreens::OpenChallengePartsNotice(NativePackageRegistry& packages,std::string& error) {
    return challengePartsNotice_.OpenNotice(packages,*text_,0x4c54b7eau,error,true);
}
void NativeRaceScreens::PublishTollboothResults() {
    // PublishColumnHeadings5974B0, BuildTimedRows and Publish5970E0.
    Language(results_,0x2d691760u,resultStatistics_?0x4e706980u:0xd10a8ea2u);
    Language(results_,0x6f2315c4u,resultStatistics_?0xac23368cu:0xd0b8aa33u);
    for(unsigned hash:{0x586ab4a6u,0x44ac8987u,0x30ee5e68u})Visible(results_,hash,false);
    if(!resultStatistics_){
        Language(results_,0x586ab4a6u,0xa15e4505u);Visible(results_,0x586ab4a6u,true);
        Language(results_,0x30ee5e68u,0xb67da102u);Visible(results_,0x30ee5e68u,true);
    }
    const unsigned count=resultStatistics_?3u:unsigned(tollboothTimes_.size());
    for(unsigned i=1;i<=12;++i){
        Visible(results_,Hash("LINE"+std::to_string(i)+"_GROUP"),i<=count);
        Visible(results_,Hash("COLUMN2_DATA"+std::to_string(i)),false);
        if(i>count)continue;
        const auto first=Hash("COLUMN1_DATA"+std::to_string(i)),third=Hash("COLUMN3_DATA"+std::to_string(i));
        if(!resultStatistics_){
            Number(results_,first,i);
            // ConstructScaled5958E0 stores rounded ticks. Describe595930
            // tests that stored value and publishes the authored "+%s".
            const int ticks=RaceTimeTicks(tollboothTimes_[i-1]);
            if(ticks!=0)String(results_,third,u"+"+ElapsedTicks(ticks,0));
            else Language(results_,third,0x0fc1bf40u);
        }else{
            constexpr unsigned labels[]{0x0ef34382u,0x57f4140au,0x094bfdfcu};
            Language(results_,first,labels[i-1]);
            if(i==3)String(results_,third,Ascii(std::to_string(resultTrafficCollisions_)));
            else{
                const float speed=math::WithPrecision([&]<class Real>(){
                    float mph=math::StoreCalculation32(Real(i==1?resultTopSpeed_:resultAverageSpeed_)*Real(2.23699f));
                    return optionsController_.Settings().metric?math::StoreCalculation32(Real(mph)*Real(1.60931f)):mph;
                });
                const auto* units=text_->Lookup(optionsController_.Settings().metric?0x8569a25fu:0x8569ab44u);
                String(results_,third,FormatRaceSpeed(*text_,speed,units));
            }
        }
    }
}
void NativeRaceScreens::SetSafehouseInvitation(bool visible) {
    visible=visible&&freeRoam_&&mode_==Mode::Race&&!sms_.Active()&&!rewards_.Active();
    if(visible==safehouseInvitation_)return;
    safehouseInvitation_=visible;
    // MenuZoneTrigger::SelectSafehouse57BDE0: the authored engage mechanic,
    // category texture (GetSafehouseIconHash56E100) and first button glow.
    constexpr unsigned mechanic=0x3345911du,icon=0x3b1b624au,glow=0x0a729b1bu;
    if(visible) {
        EnableHudTree(hud_,mechanic);EnableHudTree(hud_,icon);
        for(unsigned hash:{0x0a729b1bu,0x717c82aeu,0xa206a0b4u,0x7180b901u})
            if(auto* image=hud_.FindHash(hash))image->SelectScript(0x033113acu);
        if(auto* group=hud_.FindHash(mechanic))group->SelectScript(0x5079c8f8u);
        if(auto* image=hud_.FindHash(icon)){image->resourceHash=0x0ed39f69u;image->SelectScript(0x5079c8f8u);}
        if(auto* image=hud_.FindHash(glow))image->SelectScript(0x5079c8f8u);
    }else{
        if(auto* group=hud_.FindHash(mechanic))group->SelectScript(kHide);
        if(auto* image=hud_.FindHash(icon))image->SelectScript(kHide);
        if(auto* image=hud_.FindHash(glow))image->SelectScript(0x033113acu);
    }
}
bool NativeRaceScreens::SafehouseInvitationReady() const {
    // IsPlayerInside569030 accepts only the authored steady engage animation.
    const auto* icon=hud_.FindHash(0x3b1b624au);
    return safehouseInvitation_&&icon&&icon->currentScriptHash==0x0280164fu;
}
void NativeRaceScreens::SaveFailed() {
    if(mode_==Mode::Results)String(results_,0x586ab4a6u,u"Race progress was not saved");
}
void NativeRaceScreens::Confirm(RaceScreenAction action) {
    confirmCareerFinish_=mode_==Mode::CareerFinish;
    confirmResults_=mode_==Mode::Results;
    // The dialog is pushed over Pause_Main, whose accepting script just ended.
    // Reconstruct the visible lower screen without changing the selection.
    if(!confirmResults_&&!confirmCareerFinish_){Start(pause_,overlayEvents_);SelectPause();}
    pending_=action;mode_=Mode::Confirm;yes_=false;Start(dialog_,dialogEvents_);
    // Restart inline callback 51D7C0 (89B890+9CC/+4); quit uses
    // PauseMenuScreen::ConfirmQuitToFrontEnd_51DA30: mode zero uses the
    // Quick Race prompt; ordinary career without pursuit uses 6925D0BE.
    Language(dialog_,0x1e2640fau,action==RaceScreenAction::Restart?0x4d3399a8u:
        action==RaceScreenAction::ReturnToFreeRoam?0x9887eb98u:
        career_?0x6925d0beu:0x1db1cde5u);
    // feDialogScreen::PublishPanelShape: warning kind 1 in game flow 6.
    Language(dialog_,0x42adb44cu,0x2bd146d3u);
    for(auto hash:{0x0d4f4069u,0xfac88427u})
        if(auto* shape=dialog_.FindHash(hash))shape->resourceHash=0x6948e2b3u;
    for(auto hash:{0xb8a7c6ccu,0xb8a7c6cdu,0xf9363f30u,0xfb8b67d1u})
        dialog_.SetTreeVisible(hash,true);
    Language(dialog_,0xf9363f30u,0x417b2601u);Language(dialog_,0xfb8b67d1u,0x1a294dadu);
    for(auto hash:{0xf9363f30u,0xfb8b67d1u})
        if(auto* label=dialog_.FindHash(hash);label&&label->slots.size()>=4)label->slots[3]=255;
    Visible(dialog_,0xb8a7c6ceu,false);Visible(dialog_,0xfde09072u,false);
    if(auto* no=dialog_.FindHash(0xb8a7c6cdu))dialogEvents_.SelectAttached(dialog_,no->guid);
}
void NativeRaceScreens::Accept() {
    if(mode_==Mode::Confirm) {
        if(yes_) {action_=pending_;mode_=action_==RaceScreenAction::Restart?Mode::Race:Mode::Inactive;careerFinish_=false;}
        else if(confirmCareerFinish_){mode_=Mode::CareerFinish;}
        else if(confirmResults_){mode_=Mode::Results;}
        else {mode_=Mode::Pause;Start(pause_,overlayEvents_);SelectPause();}
        confirmResults_=false;
        confirmCareerFinish_=false;
        pending_=RaceScreenAction::None;
    } else if(mode_==Mode::Results) {
        if(careerFinish_)mode_=Mode::CareerFinish;
        else {action_=RaceScreenAction::ReturnToFrontend;mode_=Mode::Inactive;}
    }
    else if(mode_==Mode::Pause) {
        if(restrictedPause_) {
            Confirm(selection_==0?RaceScreenAction::Restart:
                selection_==2?RaceScreenAction::ReturnToFreeRoam:RaceScreenAction::ReturnToFrontend);
            return;
        }
        if(TuningSelected()){if(tuningEnabled_)action_=RaceScreenAction::PerformanceTuning;return;}
        if(selection_+1==PauseCount()){mode_=Mode::Options;pauseSettings_.Open(optionsError_);return;}
        if(freeRoam_) {
            if(selection_==0){action_=RaceScreenAction::Resume;mode_=Mode::Race;}
            else if(selection_==1)Confirm(RaceScreenAction::ReturnToFrontend);
            else {mode_=Mode::Options;pauseSettings_.Open(optionsError_);}
            return;
        }
        switch(selection_) {
        case 0: action_=RaceScreenAction::Resume;mode_=Mode::Race;break;
        case 1: Confirm(RaceScreenAction::Restart);break;
        case 2: Confirm(RaceScreenAction::ReturnToFrontend);break;
        case 3:
            if(canAbandonToFreeRoam_){Confirm(RaceScreenAction::ReturnToFreeRoam);break;}
            [[fallthrough]];
        case 4: mode_=Mode::Options;pauseSettings_.Open(optionsError_);break;
        }
    }
}
void NativeRaceScreens::Input(MainMenuEvent event) {
    if(challengePartsNotice_.Active()){challengePartsNotice_.Input(event);return;}
    if(mode_==Mode::Tuning){tuning_.Input(event);return;}
    if(sms_.Active()){sms_.Input(event);return;}
    if(rewards_.Active()){rewards_.Input(event);return;}
    if(mode_==Mode::Inactive||accepting_)return;
    if(mode_==Mode::Options) {
        if(!pauseSettings_.Input(event,optionsError_))return;
        if(pauseSettings_.Closed()) {
            mode_=Mode::Pause;Start(pause_,overlayEvents_);SelectPause();
        }
        return;
    }
    if(mode_==Mode::CareerFinish){
        if(event.message==0x7eabca56u || (event.message==0x0c407210u && event.first!=0)){
            event.message=photo_finish_controls::ClickAction(finish_,static_cast<unsigned>(event.first),speedCameraPhoto_);
            if(!event.message)return;
        }
        // PhotoFinishScreen::HandleMessage5A7EA0 keeps Restart and Statistics
        // separate from Continue. The latter follows the authored footer.
        if(event.message==0xc519bfc4u){if(!speedCameraPhoto_)Confirm(RaceScreenAction::Restart);return;}
        if(event.message==0xc519bfc3u){if(!speedCameraPhoto_)mode_=Mode::Results;return;}
        if(event.message==0x0c407210u||event.message==0x7eabca56u){
            if(finishSummary_)if(auto* controls=finish_.FindHash(0x47ff4e7cu)){
                // The native FE button adapter starts this footer script;
                // its 500-tick event, not the key itself, posts 406415E3.
                accepting_=controls->SelectScript(0xde6eff34u);
            }
            return;
        }
        finishEvents_.DispatchInput(finish_,event);
        return;
    }
    // PostRaceResultsScreen::HandleMessage accepts Restart for every offline race.
    if(mode_==Mode::Results && event.message==0xc519bfc4u){Confirm(RaceScreenAction::Restart);return;}
    if(mode_==Mode::Results && !speedtrapResults_.empty()){
        if(event.message==0xc519bfc3u){speedtrapPage_=(speedtrapPage_+1)%3;PublishSpeedtrapResults();return;}
        if(speedtrapPage_ && (event.message==0x5073ef13u||event.message==0xd9feec59u)){
            const unsigned size=unsigned(speedtrapResults_.size());
            speedtrapSelected_=(speedtrapSelected_+(event.message==0x5073ef13u?size-1:1))%size;
            PublishSpeedtrapResults();return;
        }
    }
    if(mode_==Mode::Results && !raceResults_.empty()){
        if(event.message==0xc519bfc3u){resultPage_=(resultPage_+1)%3;PublishRaceStatistics();return;}
        if(resultPage_ && (event.message==0x5073ef13u||event.message==0xd9feec59u)){
            const unsigned size=unsigned(raceResults_.size());
            resultSelected_=(resultSelected_+(event.message==0x5073ef13u?size-1:1))%size;
            PublishRaceStatistics();return;
        }
    }
    if(mode_==Mode::Results && tollboothResults_){
        if(event.message==0xc519bfc3u){resultStatistics_=!resultStatistics_;PublishTollboothResults();return;}
    }
    if(event.message==0x911ab364u) {
        if(mode_==Mode::Race)Pause();
        else if(mode_==Mode::Pause && !restrictedPause_){action_=RaceScreenAction::Resume;mode_=Mode::Race;}
        else if(mode_==Mode::Confirm){yes_=false;Accept();}
        else if(mode_==Mode::Results&&careerFinish_){mode_=Mode::CareerFinish;}
        return;
    }
    if(mode_==Mode::Race)return;
    const bool previous=event.message==0x911c0a4bu||event.message==0x9120409eu;
    const bool next=event.message==0x72619778u||event.message==0xb5971bf1u;
    if(previous||next) {
        if(mode_==Mode::Pause){const unsigned count=PauseCount();if(previous?selection_>0:selection_+1<count){selection_=previous?selection_-1:selection_+1;SelectPause();}}
        else if(mode_==Mode::Confirm){yes_=!yes_;if(auto*o=dialog_.FindHash(yes_?0xb8a7c6ccu:0xb8a7c6cdu))dialogEvents_.SelectAttached(dialog_,o->guid);}
    }
    if(event.message==0xc98356bau && event.first) {
        const auto guid=ButtonGuid(static_cast<unsigned>(event.first));
        if(mode_==Mode::Confirm && guid) {
            const auto* object=dialog_.FindGuid(guid);yes_=object->hash==0xb8a7c6ccu;
            dialogEvents_.SelectAttached(dialog_,guid);
        }
    }
    if(event.message==0x0c407210u||event.message==0x7eabca56u) {
        if(event.first) {
            const auto guid=ButtonGuid(static_cast<unsigned>(event.first));
            if(!guid)return;
            if(mode_==Mode::Confirm)yes_=dialog_.FindGuid(guid)->hash==0xb8a7c6ccu;
        }
        if(mode_==Mode::Pause||mode_==Mode::Results) {
            accepting_=true;
            if(auto* caption=OverlayPackage()->FindHash(0x47ff4e7cu))
                caption->SelectScript(0xde6eff34u);
        } else {
            dialogEvents_.DispatchInput(dialog_,{0x0c407210u});Accept();
        }
        return;
    }
    if(auto* package=OverlayPackage()) {
        auto& events=mode_==Mode::Confirm?dialogEvents_:overlayEvents_;
        events.DispatchInput(*package,event);Notifications();
    }
}
void NativeRaceScreens::Notifications() {
    for(auto event:finishEvents_.TakeNotifications())
        if(event.message==0x406415e3u&&mode_==Mode::CareerFinish&&finishSummary_){
            // HandleMessage5A7EA0 ignores Continue while the photo is hidden
            // or its opening script is still within its authored duration.
            if(speedCameraPhoto_){
                speedCameraPhoto_=careerFinish_=finishCamera_=finishSummary_=false;
                accepting_=false;action_=RaceScreenAction::CloseSpeedCamera;mode_=Mode::Race;
                continue;
            }
            const auto* image=finish_.FindHash(0x286a9cd4u);
            if(image && (image->currentScriptHash==kHide || ScriptInRange(image,0x5079c8f8u))){
                accepting_=false;
                continue;
            }
            action_=RaceScreenAction::ReturnToFrontend;mode_=Mode::Inactive;careerFinish_=false;
        }
    // Original script completion/confirmation messages also reach this owner.
    for(auto event:overlayEvents_.TakeNotifications()) {
        if(event.message==0xe1fde1d1u && accepting_) {accepting_=false;Accept();}
    }
    dialogEvents_.TakeNotifications();
}
void NativeRaceScreens::Advance(std::int32_t milliseconds) {
    if(challengePartsNotice_.Active())challengePartsNotice_.Advance(milliseconds);
    if(careerFinish_&&!finishSummary_){
        // PhotoFinishScreen::AdvanceCinematic: two independent 0.75 s wall
        // clock waits. The second begins when the first is observed.
        const unsigned now=static_cast<unsigned>(copy::publishedWallClockTicks);
        if(finishStarted_!=0 && finishStarted_!=0x7fffffffu && std::bit_cast<int>(now-finishStarted_)>=3000){
            if(!finishCamera_){finishCamera_=true;finishStarted_=now;}
            else{
                finishSummary_=true;
                photo_finish_controls::Bind(finish_);
                if(auto* group=finish_.FindHash(finishSummaryGroup_))group->SelectScript(0x5079c8f8u);
                if(speedCameraPhoto_){
                    if(auto* art=finish_.FindHash(0x857fb472u))art->SelectScript(kShow);
                    finishEvents_.Dispatch(finish_,{Hash("SPEEDTRAP")});
                }else if(auto* image=finish_.FindHash(0x286a9cd4u))image->SelectScript(kShow);
                if(auto* controls=finish_.FindHash(0x47ff4e7cu))controls->SelectScript(0x0013c37bu);
            }
        }
    }
    if(mode_==Mode::Tuning)tuning_.Advance(milliseconds);
    if(sms_.Active())sms_.Advance(milliseconds);
    if(mode_==Mode::Inactive)return;
    hudEvents_.Advance(hud_,milliseconds);
    // SHOW/DEFAULT has an alpha track in the actual FNG and rewrites it on
    // every Advance. MilestoneBoard::Update publishes completion alpha after
    // that track: completed=truncate(.25*255)=63, active=255.
    static const unsigned milestoneIcons[]{Hash("MILSTONE_ICON_1"),Hash("MILSTONE_ICON_2"),
        Hash("MILSTONE_ICON_3"),Hash("MILSTONE_ICON_4")};
    for(unsigned i=0;i<milestoneCount_;++i)
        if(auto* icon=hud_.FindHash(milestoneIcons[i]);icon && icon->slots.size()>=4 &&
           icon->slots[3]!=milestoneAlpha_[i]) {
            icon->slots[3]=milestoneAlpha_[i];icon->flags|=0x00400000u;
        }

    if(splitScript_) {
        auto* message=hud_.FindHash(0x32a7a521u);
        const bool busy=ScriptInRange(message,splitScript_);
        // GenericMessage::Update567F80 releases the notice after the same
        // Matches514DF0 script identity/time test used by the original sink.
        if(!busy) {
            if(message)message->SelectScript(kHide);
            if(splitScript_==0x8ab83edbu)for(unsigned hash:{0x6dd754ecu,0xcaec9d04u})Visible(hud_,hash,false);
            splitScript_=0;noticePriority_=0;
        }
    }
    if (rewards_.Active()) {
        backgroundEvents_.Advance(background_, milliseconds);
        rewards_.Advance(milliseconds);
        if (!rewards_.Active()) {
            // PostRacePursuitScreen5A7AE0 unpauses the resident free-roam event.
            action_ = challengeRewards_?RaceScreenAction::ReturnToFrontend:RaceScreenAction::Resume;
            if(challengeRewards_)mode_=Mode::Inactive;
        }
        return;
    }
    if(Paused()||ResultsActive())backgroundEvents_.Advance(background_,milliseconds);

    if(mode_==Mode::Confirm){
        if(confirmCareerFinish_)finishEvents_.Advance(finish_,milliseconds);
        else overlayEvents_.Advance(confirmResults_?results_:pause_,milliseconds);
        dialogEvents_.Advance(dialog_,milliseconds);
        // The selected button's authored animation writes its label alpha.
        // feDialogScreen keeps both configured two-row captions visible.
        for(auto hash:{0xf9363f30u,0xfb8b67d1u})if(auto* label=dialog_.FindHash(hash)){
            label->flags=(label->flags&~1u)|0x02400000u;
            if(label->slots.size()>=4)label->slots[3]=255;
        }
    }
    // SMS owns its dispatcher; a second Advance here would consume its
    // authored READY/READ events through the unrelated pause dispatcher.
    else if(mode_==Mode::Options){
        pauseSettings_.Advance(milliseconds,optionsError_);
        if(pauseSettings_.Closed()){mode_=Mode::Pause;Start(pause_,overlayEvents_);SelectPause();}
    }
    else if(mode_==Mode::CareerFinish)finishEvents_.Advance(finish_,milliseconds);
    else if(!sms_.Active()&&mode_!=Mode::Tuning)if(auto* overlay=OverlayPackage())overlayEvents_.Advance(*overlay,milliseconds);
    if(mode_==Mode::Pause || mode_==Mode::Confirm)PublishPauseIcons();
    Notifications();
}
RaceScreenAction NativeRaceScreens::TakeAction() {const auto result=action_;action_=RaceScreenAction::None;return result;}
NativePackage* NativeRaceScreens::OverlayPackage() {
    if(challengePartsNotice_.Active())return &challengePartsNotice_.Package();
    if(mode_==Mode::Tuning)return tuning_.Package();
    if(sms_.Active())return sms_.Package();
    if(rewards_.Active())return rewards_.Package();
    if(mode_==Mode::Options)return pauseSettings_.Package();
    if(mode_==Mode::Pause)return &pause_;
    if(mode_==Mode::Confirm)return &dialog_;
    if(mode_==Mode::Results)return &results_;
    if(mode_==Mode::CareerFinish)return &finish_;
    return nullptr;
}
std::uint32_t NativeRaceScreens::ButtonGuid(std::uint32_t hit) const {
    if(challengePartsNotice_.Active()){
        constexpr unsigned buttons[]{0xb8a7c6ccu};
        return NativeButtonGuid(challengePartsNotice_.Package(),hit,buttons);
    }
    if(mode_==Mode::Tuning)return tuning_.ButtonGuid(hit);
    if(sms_.Active())return sms_.ButtonGuid(hit);
    if(rewards_.Active())return rewards_.ButtonGuid(hit);
    if(mode_==Mode::Options)return pauseSettings_.ButtonGuid(hit);
    if(mode_==Mode::Confirm){constexpr unsigned keys[]{0xb8a7c6ccu,0xb8a7c6cdu};return NativeButtonGuid(dialog_,hit,keys);}
    if(mode_==Mode::Pause){constexpr unsigned keys[]{0x47ff4e7cu};return NativeButtonGuid(pause_,hit,keys);}
    if(mode_==Mode::Results){constexpr unsigned keys[]{0x47ff4e7cu};return NativeButtonGuid(results_,hit,keys);}
    if(mode_==Mode::CareerFinish)return photo_finish_controls::ButtonGuid(finish_,hit,speedCameraPhoto_);
    return 0;
}
}

namespace nfs::frontend::native {
bool NativeRaceScreens::OpenPerformanceTuning(NativePackageRegistry&packages,NativeTextResources&text,
        const render::TextureArchive&textures,const NativePerformanceSettings&settings,std::string&error){
    if(!tuningEnabled_){error="current vehicle has no performance tuning";return false;}
    if(!tuning_.Open(packages,text,textures,settings,error))return false;
    mode_=Mode::Tuning;return true;
}
std::optional<NativePerformanceTuning::Result> NativeRaceScreens::TakePerformanceTuningResult(){
    auto result=tuning_.TakeResult();if(!result)return {};
    if(result->resume){mode_=Mode::Race;action_=RaceScreenAction::Resume;}
    else{mode_=Mode::Pause;Start(pause_,overlayEvents_);SelectPause();}
    return result;
}
}
