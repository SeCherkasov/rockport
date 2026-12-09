#include "game/frontend/screens/native_race_options.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "core/config.h"
#include "platform/native_video_settings.h"
#include "game/audio/effects/native_frontend_sound.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <utility>

namespace nfs::frontend::native {
namespace {
unsigned Hash(std::string_view name){return NativePackageRegistry::NameHash(name);}
void Label(NativePackage& p,unsigned hash,unsigned language,std::u16string value={}) {
    auto* o=p.FindHash(hash);if(!o)return;
    const auto apply=[&](auto&& self,NativeObject& object)->void {
        if(object.kind==2){object.textHash=language;object.text=value;object.flags=(object.flags&~2u)|0x00400000u;}
        for(auto child:object.children)self(self,p.Objects()[child]);
    };apply(apply,*o);
}
constexpr unsigned kCategories[]{0xe76cd783u,0xf760eabeu};
constexpr unsigned kPageTitles[]{0xb1426dfau,0xd9dc2f12u,0xe8e24508u,0x01cce8c2u,0x04dc6db5u};
enum class VideoRow { LevelOfDetail, Resolution, WindowMode, VSync, FpsLimit, AntiAliasing,
                      TextureFiltering, WorldLod, RoadReflection, ShadowDetail, CarLod,
                      CarReflection, CarReflectionUpdate, Rain, OverBright, VisualTreatment,
                      GraphicsProfile, Shadows, Gamma, Brightness, MotionBlur, Overlay };
constexpr VideoRow kDisplayRows[]{VideoRow::LevelOfDetail,VideoRow::Resolution,VideoRow::WindowMode};
// BuildDisplayPage 5295F0 retains the i686 advanced row order.
constexpr VideoRow kAdvancedRows[]{VideoRow::Resolution,VideoRow::VSync,VideoRow::FpsLimit,
    VideoRow::AntiAliasing,VideoRow::TextureFiltering,VideoRow::WorldLod,VideoRow::RoadReflection,
    VideoRow::ShadowDetail,VideoRow::CarLod,VideoRow::CarReflection,VideoRow::CarReflectionUpdate,
    VideoRow::Rain,VideoRow::OverBright,VideoRow::VisualTreatment};
constexpr VideoRow kExtendedRows[]{VideoRow::GraphicsProfile,VideoRow::Shadows,VideoRow::Gamma,
    VideoRow::Brightness,VideoRow::MotionBlur,VideoRow::Overlay};
std::span<const VideoRow> VideoRows(unsigned section) {
    if(section==2)return kExtendedRows;
    if(section==1)return kAdvancedRows;
    return kDisplayRows;
}
const char* VideoTitle(VideoRow row) {
    switch(row) {
    case VideoRow::LevelOfDetail:return "Level of Detail";
    case VideoRow::WindowMode:return "Window Mode";
    case VideoRow::Resolution:return "Resolution";
    case VideoRow::VSync:return "VSync";
    case VideoRow::FpsLimit:return "FPS limit";
    case VideoRow::Gamma:return "Gamma";
    case VideoRow::Brightness:return "Brightness";
    case VideoRow::GraphicsProfile:return "Graphics profile";
    case VideoRow::WorldLod:return "World Detail";
    case VideoRow::ShadowDetail:return "Shadow Detail";
    case VideoRow::CarLod:return "Car Geometry Detail";
    case VideoRow::RoadReflection:return "Road Reflection Detail";
    case VideoRow::CarReflectionUpdate:return "Car Reflection Update Rate";
    case VideoRow::CarReflection:return "Car Reflection Detail";
    case VideoRow::Rain:return "Rain Effect";
    case VideoRow::OverBright:return "Over Bright";
    case VideoRow::AntiAliasing:return "Full Screen AA";
    case VideoRow::TextureFiltering:return "Texture Filtering";
    case VideoRow::Shadows:return "Shadow resolution";
    case VideoRow::VisualTreatment:return "Visual Treatment";
    case VideoRow::MotionBlur:return "Motion Blur";
    case VideoRow::Overlay:return "Performance overlay";
    }
    return "";
}
// The i686 port's Display section uses this ordered numeric ring, including
// Auto (-1). Unknown imported limits step to the nearest following value.
int NextVideoFps(int current,int direction) {
    constexpr int limits[]{-1,0,30,40,60,90,120,144};
    if(direction<0){for(unsigned i=std::size(limits);i;--i)if(limits[i-1]<current)return limits[i-1];return limits[std::size(limits)-1];}
    for(int rate:limits)if(rate>current)return rate;
    return limits[0];
}
constexpr const char* kControlRows[]{"Gamepad icons","Left stick deadzone","Right stick deadzone"};
// ResetTierValues 6C1990; these are algorithms over display options, not assets.
void ApplyQualityTier(VideoOptions& video,unsigned tier) {
    video.levelOfDetail=tier;
    video.worldLod=tier>2?2:tier>1?1:0;
    video.carLod=tier>=4?1:0;
    video.shadowDetail=tier>3?1:0;
    video.antiAliasingQuality=tier>3?1:0;
    video.textureFiltering=tier>2?1:0;
    video.carReflection=tier>2?1:0;
    video.carReflectionUpdate=tier>=4?1:0;
    video.roadReflection=tier>=4?2:tier>2?1:0;
    video.rain=true;video.overBright=tier>3;
    video.visualTreatment=true;
}
bool CustomQuality(const VideoOptions& video) {
    auto preset=video;ApplyQualityTier(preset,video.levelOfDetail);
    return video.worldLod!=preset.worldLod || video.carLod!=preset.carLod ||
        video.shadowDetail!=preset.shadowDetail || video.antiAliasingQuality!=preset.antiAliasingQuality ||
        video.textureFiltering!=preset.textureFiltering || video.carReflection!=preset.carReflection ||
        video.carReflectionUpdate!=preset.carReflectionUpdate || video.roadReflection!=preset.roadReflection ||
        video.rain!=preset.rain || video.overBright!=preset.overBright || video.visualTreatment!=preset.visualTreatment;
}
constexpr unsigned gameplayTitles[]{0xd1056c88u,0xf26a5cbfu,0x1582adffu,0x85a6ce05u,
                                    0x01e19173u,0xc6269082u,0x9fa5ec9eu};
// PublishPairRow 51C180..51C3C0 and DrawQuality 51C450/51C4F0.
constexpr unsigned gameplayOffsets[]{0x38,0x47,0x3a,0x39,0x3d,0x3c};
constexpr unsigned mapModes[]{0xf75595f2u,0xf4b00e99u,0x70dfe5c2u};
std::u16string Ascii(std::string_view value) {return {value.begin(),value.end()};}
constexpr unsigned kAccept=0x9502d148u,kBack=0x523250e9u,kDefaults=0x3fc72f9du;
constexpr unsigned kFrontendAccept=0x73dcb662u,kFrontendBack=0xc0a32823u,kFrontendDefaults=0xd6463100u;
void Visible(NativeObject& object,bool visible) {
    object.flags=(object.flags&~1u)|(visible?0u:1u)|0x02400000u;
}
void PlaceCentre(NativeObject& object,float x,float y,const NativeTextResources& resources) {
    // PlaceElementCentre 525050 uses the actual font bounds and justification.
    const NativeFont* font=nullptr;
    for(const auto& candidate:resources.Fonts())if(candidate.key==object.resourceHash){font=&candidate;break;}
    if(!font)return;
    std::vector<unsigned short> units{0}; // Glyph metrics may read text[-1].
    if((object.flags&2u)==0 && object.textHash!=0xffffffffu) {
        std::array<unsigned short,2048> decoded{};
        resources.Widen(resources.Lookup(object.textHash),decoded);
        for(auto unit:decoded){if(!unit)break;units.push_back(unit);}
    } else for(auto unit:object.text)units.push_back(unit);
    units.push_back(0);
    FEngFont metrics=font->font;metrics.glyphResource=font->resource.data();
    const auto* string=units.data()+1;
    const float width=float(metrics.MeasureRun({string,0},0,0,0))*object.FloatAt(0x38,1);
    const float height=FEngFont::MeasureBlock(&metrics,string,std::bit_cast<int>(object.lineAdvance),0,0,0)*object.FloatAt(0x3c,1);
    const unsigned flags=object.justification;
    const float across=flags&1u?-width*.5f:flags&2u?-width:0;
    const float down=flags&4u?-height*.5f:flags&8u?-height:0;
    object.slots[0x1c/4]=std::bit_cast<unsigned>(x-across-width*.5f);
    object.slots[0x20/4]=std::bit_cast<unsigned>(y-down-height*.5f);
    object.flags|=0x02400000u;
}
void LayoutRow(NativeObject& name,NativeObject& data,unsigned row,const NativeTextResources& resources,
               const std::array<float,8>& anchors) {
    // UIWidgetMenu::SetInitialPositions 573DD0 / Reposition 59BFF0 and
    // UIWidgetMenuItem::Layout 589200 relocate off-screen FNG row templates.
    const float nameWidth=anchors[2],height=anchors[3];
    const float origin=anchors[0]-nameWidth*.5f;
    const float y=anchors[1]+(float(row))*height;
    const float nameX=(name.justification&1u)?origin:origin+nameWidth*((name.justification&2u)?1.f:.5f);
    const float dataWidth=anchors[6];
    const float dataOrigin=anchors[4]-dataWidth*.5f;
    const float dataX=(data.justification&1u)?dataOrigin+dataWidth*.5f:
        (data.justification&2u)?dataOrigin+dataWidth:dataOrigin;
    PlaceCentre(name,nameX,y,resources);PlaceCentre(data,dataX,y,resources);
}
// AudioSettingsRowEntries DrawVolume: native channel order, not UI order.
constexpr unsigned kAudioTitles[]{0x26782c3eu,0x9e5fb82au,0x418e681du,0xdf21eac2u,0xfd487543u,0xa2b1f888u,0x218e4b08u};
constexpr unsigned menuAudioChannels[]{4,6,1,2,3};
constexpr unsigned audioModeTitles[]{0xa3dbb390u,0xdcfb6b36u,0x2881ab87u};
constexpr unsigned audioModeOffsets[]{0x74,0x78,0x70};
constexpr unsigned kPlayerTitles[]{0xf6ccdc5fu,0xac148579u,0x82cd8f92u,0x969f96a5u,0xc03f9f19u,0xc93fbfb5u,0xd31407e7u,0xdf06ed22u};
constexpr unsigned kSplitNames[]{0x417b2604u,0xc44d3943u,0x17fafc32u,0x1ea459f8u,0x70dfe5c2u};
// BuildPlayerPage (529F10) chooses seven rows in the frontend.
constexpr unsigned kFrontendPlayerRows[]{6,0,1,2,8,4,5};
constexpr unsigned kCameraNames[]{0xc3e9ae58u,0x414f19d7u,0x5ae3441fu,0x1ea4cec2u,0x916039b4u};
bool& Toggle(NativeRaceSettings& s,unsigned row) {
    switch(row){case 1:return s.gauges;case 2:return s.raceInformation;
    case 3:return s.lapInformation;case 4:return s.score;case 5:return s.leaderboard;
    case 6:return s.manualTransmission;default:return s.stabilityControl;}
}
}
bool NativeRaceOptions::BindPackage(NativePackage& package,const NativeTextResources& text,std::string& error) {
    if(!package.FindHash(Hash("OPTION_NAME_1"))||!package.FindHash(Hash("OPTION_DATA_1"))||
       !package.FindHash(0xa753c46cu)||!package.FindHash(0xc128b184u)) {
        error="pause options package is missing its authored rows";return false;
    }
    for(auto name:{"OPTION_NAME_1","OPTION_DATA_1"}) {
        const auto key=package.FindHash(Hash(name))->resourceHash;
        if(std::none_of(text.Fonts().begin(),text.Fonts().end(),[&](const auto& font){return font.key==key;})) {
            error="pause options row font is not resident";return false;
        }
    }
    package_=&package;text_=&text;
    // UIWidgetMenu::SetInitialPositions caches its two boxes before the FNG
    // entry timeline animates those placeholder images.
    for(unsigned i=0;i<2;++i){
        const auto* anchor=package.FindHash(i==0?0xa753c46cu:0xc128b184u);
        anchors_[i*4]=anchor->FloatAt(0x1c);anchors_[i*4+1]=anchor->FloatAt(0x20);
        anchors_[i*4+2]=anchor->FloatAt(0x38);anchors_[i*4+3]=anchor->FloatAt(0x3c);
    }
    if(auto* cursor=package.FindHash(0x06745352u))cursorY_=cursor->FloatAt(0x20);
    for(unsigned row=0;row<sliderColours_.size();++row)
        if(const auto* fill=package.FindHash(Hash("FILLBAR_SLIDER_"+std::to_string(row+1))))
            for(unsigned channel=0;channel<4;++channel)sliderColours_[row][channel]=fill->WordAt(channel*4);
    return true;
}
unsigned NativeRaceOptions::PlayerRow(unsigned row) const {
    if(category_!=1)return row;
    if(pausedPage_)return kFrontendPlayerRows[row+unsigned(raceType_==2)];
    return directPage_?kFrontendPlayerRows[row]:row;
}
unsigned NativeRaceOptions::RowCount() const {
    if(pausedPage_&&category_==1)return 7u-unsigned(raceType_==2)-unsigned(raceType_==2||raceType_==4);
    if(pausedPage_&&category_==0)return 7;
    if(pausedPage_&&category_==3)return 3u+unsigned(primaryAllowed_);
    if(category_==1 && directPage_)return std::size(kFrontendPlayerRows);
    if(category_==0 && directPage_)return 8;
    if(category_==2||category_==ExtendedCategory)return unsigned(VideoRows(videoSection_).size());
    if(category_==3) return unsigned(std::size(gameplayTitles))-unsigned(!signedIn_);
    constexpr unsigned counts[]{7,8,0,0,std::size(kControlRows)};
    return counts[category_];
}
void NativeRaceOptions::Open(){category_=row_=first_=0;editing_=directPage_=false;Publish();}
void NativeRaceOptions::OpenPage(unsigned category,bool paused) {
    pausedPage_=paused;videoConfirmation_=false;
    category_=std::min(category,ExtendedCategory);row_=first_=0;editing_=directPage_=true;
    if(category_==2){
        BeginVideoOptions();
        videoSection_=0;
    } else if(category_==ExtendedCategory) {
        videoSection_=2;
    }
    Publish();
}
bool NativeRaceOptions::ReadStoredOptions(std::span<const std::uint8_t> bytes,unsigned player,std::string& error) {
    error.clear();
    if(player>1||bytes.size()<0x80+(player+1)*0x14){error="truncated frontend stored-options record";return false;}
    NativeRaceSettings value;
    // TrackSelectionScreen::PublishStatistics 7AB171: byte exactly one.
    value.metric=bytes[0x3b]==1;
    for(unsigned i=0;i<3;++i)std::memcpy(&value.audioModes[i],bytes.data()+audioModeOffsets[i],4);
    for(unsigned i=0;i<value.gameplay.size();++i)value.gameplay[i]=bytes[gameplayOffsets[i]];
    for(unsigned i=0;i<7;++i){std::memcpy(&value.audioGains[i],bytes.data()+0x4c+i*4,4);
        if(!std::isfinite(value.audioGains[i])||value.audioGains[i]<0||value.audioGains[i]>1){error="invalid stored audio gain";return false;}}
    const auto p=bytes.subspan(0x80+player*0x14,0x14);
    value.gauges=p[0]!=0;value.raceInformation=p[1]!=0;value.lapInformation=p[2]!=0;
    value.score=p[3]!=0;value.leaderboard=p[5]!=0;
    std::memcpy(&value.camera,p.data()+0xc,4);
    // Frontend mapping 56EBC0/56EC20, used by CDActionDrive 472CAC:
    // indices 0..6 pass through; an unsigned out-of-range value becomes 2.
    if(value.camera>6)value.camera=2;
    value.manualTransmission=p[0x11]!=0;
    value.splitTime=p[0x10];
    // DrawPair 51C7D0: this stored pair is inverted (0 On, 1 Off).
    value.stabilityControl=p[0x12]==0;SetSettings(value);return true;
}
bool NativeRaceOptions::ReadProfileOptions(std::span<const std::uint8_t> bytes,unsigned player,std::string& error,bool defaultMetric) {
    error.clear();
    if(player>1){error="invalid stored-options player index";return false;}
    signedIn_=!bytes.empty();defaultMetric_=defaultMetric;
    if(bytes.empty()){
        NativeRaceSettings value;
        // Init_56D660 sets UserProfile+3B from (GameLanguage::Current()!=0).
        value.metric=defaultMetric;SetSettings(value);return true;
    }
    // UserProfile::LoadFromBuffer 5ACB70: +10 signature header, career,
    // checksum/name/music, then 21 DWORDs copied to runtime UserProfile+24
    // at 5ACC4D..5ACC55. SaveToBuffer 58FD10 writes the same block.
    constexpr unsigned options=0x10+0x59f9+4+0x20+0xf0;
    if(bytes.size()<options+0x84){error="truncated serialized profile options";return false;}
    std::array<std::uint8_t,0xa8> mapped{};
    std::memcpy(mapped.data()+0x24,bytes.data()+options,0x84);
    return ReadStoredOptions(mapped,player,error);
}
bool NativeRaceOptions::WriteProfileOptions(std::span<std::uint8_t> bytes,unsigned player,std::string& error) const {
    error.clear();
    if(bytes.empty())return true; // Guest settings belong to the live session.
    constexpr unsigned options=0x10+0x59f9+4+0x20+0xf0;
    if(player>1||bytes.size()<options+0x84){error="truncated serialized profile options";return false;}
    auto* stored=bytes.data()+options;
    std::array<std::uint8_t,0x84> previous;
    std::copy_n(stored,previous.size(),previous.begin());
    stored[0x3b-0x24]=settings_.metric;
    for(unsigned i=0;i<3;++i)std::memcpy(stored+audioModeOffsets[i]-0x24,&settings_.audioModes[i],4);
    for(unsigned i=0;i<settings_.gameplay.size();++i)stored[gameplayOffsets[i]-0x24]=settings_.gameplay[i];
    for(unsigned i=0;i<7;++i)std::memcpy(stored+0x4c-0x24+i*4,&settings_.audioGains[i],4);
    auto* p=stored+0x80-0x24+player*0x14;
    p[0]=settings_.gauges;p[1]=settings_.raceInformation;p[2]=settings_.lapInformation;
    p[3]=settings_.score;p[5]=settings_.leaderboard;
    std::memcpy(p+0xc,&settings_.camera,4);
    p[0x10]=settings_.splitTime;p[0x11]=settings_.manualTransmission;p[0x12]=!settings_.stabilityControl;
    if(bytes.size()==NativeProfileImage::SerializedBytes &&
       !std::equal(previous.begin(),previous.end(),stored) && !NativeProfileImage::Sign(bytes)){
        std::copy(previous.begin(),previous.end(),stored);
        error="cannot sign updated profile options";return false;
    }
    return true;
}
bool NativeRaceOptions::PublishSlider(unsigned row,unsigned first,float fraction) {
    const auto suffix=std::to_string(row+1);
    auto* base=package_->FindHash(Hash("BASE_SLIDER_"+suffix));
    auto* fill=package_->FindHash(Hash("FILLBAR_SLIDER_"+suffix));
    if(!base || !fill)return false;
    Visible(*base,fraction>=0);Visible(*fill,fraction>=0);
    if(fraction<0)return false;
    fraction=std::clamp(fraction,0.f,1.f);
    const float width=base->FloatAt(0x38);
    const float y=anchors_[1]+float(row-first)*anchors_[3];
    for(unsigned channel=0;channel<4;++channel)fill->slots[channel]=sliderColours_[row][channel];
    base->slots[7]=std::bit_cast<unsigned>(anchors_[4]);base->slots[8]=std::bit_cast<unsigned>(y);
    fill->slots[7]=std::bit_cast<unsigned>(anchors_[4]+(fraction-1)*width*.5f);
    fill->slots[8]=std::bit_cast<unsigned>(y);fill->slots[14]=std::bit_cast<unsigned>(width*fraction);
    // SliderControl scales only the horizontal texture coordinate and preserves
    // the authored height of the gold fill over the thinner backing.
    if(fill->slots.size()>19)fill->slots[19]=std::bit_cast<unsigned>(width*fraction/32.f);
    return true;
}

void NativeRaceOptions::Publish() {
    if(!package_)return;
    if(directPage_){
        // The frontend FNG's entry script hides its footer until its screen
        // owner publishes the controls. Pause_Options has separate hashes.
        for(auto key:{kFrontendAccept,kFrontendBack,kFrontendDefaults})
            if(auto* object=package_->FindHash(key))Visible(*object,true);
        if(auto* display=package_->FindHash(0xad6b204fu))
            Visible(*display,category_==2&&videoSection_==0);
        if(auto* advanced=package_->FindHash(0x56e65da8u))
            Visible(*advanced,category_==2&&videoSection_==1);
    }
    const bool extendedTitle=editing_&&category_==ExtendedCategory;
    auto title=editing_?(extendedTitle?0xffffffffu:kPageTitles[category_]):0xe1795c68u;
    if(pausedPage_&&editing_&&category_==3)title=0x3936d9f8u;
    // BuildAudio/BuildPlayer/BuildDisplay use separate frontend headings;
    // the pause headings are uppercase strings in the same language bank.
    if(editing_&&directPage_) {
        if(category_==2)title=pausedPage_?0xd94ea03fu:0x48478029u;
        else if(!pausedPage_&&category_==0)title=0x3932c2e4u;
        else if(!pausedPage_&&category_==1)title=0xc055165fu;
    }
    for(auto hash:{0x47ff4e7cu,0x42adb44cu})
        if(extendedTitle)Label(*package_,hash,0xffffffffu,Ascii("Extended"));
        else Label(*package_,hash,title);
    // BuildPlayerPage publishes Player 1 into the separate authored subheading.
    Label(*package_,0x53bf826du,0x7b070984u);
    if(auto* subheading=package_->FindHash(0x53bf826du))Visible(*subheading,editing_&&category_==1);
    if(auto* defaults=package_->FindHash(kDefaults))Visible(*defaults,editing_);
    const unsigned count=editing_?RowCount():2;
    // UIWidgetMenu::ScrollSelection retains the first visible item until
    // selection crosses an edge of its seven-row window.
    const unsigned visibleRows=editing_ && directPage_ && category_==0 ? 8u : 7u;
    if(auto* scroll=package_->FindHash(0xa808e057u))Visible(*scroll,count>visibleRows);
    if(!editing_)first_=0;
    else if(row_<first_)first_=row_;
    else if(row_>=first_+visibleRows)first_=row_+1-visibleRows;
    const unsigned first=first_;
    // Reuse the authored visible rows. Scrolling never requires OPTION_NAME_9
    // or another off-screen template to exist in a particular package.
    for(unsigned slot=0;slot<9;++slot) {
        const unsigned i=first+slot;
        const auto name=Hash("OPTION_NAME_"+std::to_string(slot+1));
        const auto data=Hash("OPTION_DATA_"+std::to_string(slot+1));
        const bool visible=i<count&&slot<visibleRows;
        for(auto hash:{name,data})if(auto* o=package_->FindHash(hash)){
            Visible(*o,visible);
            const auto script=i==row_?0x249db7b7u:0x7ab5521au;
            if(visible&&o->currentScriptHash!=script)o->SelectScript(script);
        }
        for(auto prefix:{"LEFT_ARROW_","RIGHT_ARROW_"})if(auto* arrow=package_->FindHash(Hash(std::string(prefix)+std::to_string(slot+1)))) {
            Visible(*arrow,visible&&editing_&&i==row_);
            if(visible&&editing_&&i==row_) {
                const auto script=0x4f90cf9bu; // FEToggleWidget's focused arrow state.
                if(arrow->currentScriptHash!=script)arrow->SelectScript(script);
                const float x=anchors_[4]+(prefix==std::string_view("LEFT_ARROW_")?-1.f:1.f)*anchors_[6]*.5f;
                arrow->slots[7]=std::bit_cast<unsigned>(x);
                arrow->slots[8]=std::bit_cast<unsigned>(anchors_[1]+float(i-first)*anchors_[3]);
            }
        }
        if(category_==ExtendedCategory)PublishSlider(slot,0,-1.f);
        if(!visible){
            if(category_==2 || category_==0 || category_==ExtendedCategory)PublishSlider(slot,0,-1.f);
            continue;
        }
        const unsigned playerRow=PlayerRow(i);
        if(editing_ && directPage_ && category_==0)Label(*package_,name,i<5?kAudioTitles[menuAudioChannels[i]]:audioModeTitles[i-5]);
        else if(editing_&&category_==3)Label(*package_,name,gameplayTitles[GameplayRow(i)]);
        else if(editing_&&(category_==2||category_==ExtendedCategory))
            Label(*package_,name,0xffffffffu,Ascii(VideoTitle(VideoRows(videoSection_)[i])));
        else if(editing_&&category_==4)Label(*package_,name,0xffffffffu,Ascii(kControlRows[i]));
        else Label(*package_,name,editing_?(category_==0?kAudioTitles[i]:
            playerRow==8?0x084bc378u:kPlayerTitles[playerRow]):kCategories[i]);
        if(!editing_)Label(*package_,data,0xffffffffu);
        else if(category_==0 && directPage_){
            if(i<5){
                Label(*package_,data,0xffffffffu);
                PublishSlider(slot,0,settings_.audioGains[menuAudioChannels[i]]);
            } else if(i==7)Label(*package_,data,settings_.audioModes[2]?0x55da8bf8u:0xc50fa35fu);
            else Label(*package_,data,settings_.audioModes[i-5]?0x417b2604u:0x70dfe5c2u);
        }
        else if(category_==0){auto value=std::to_string(int(std::lround(std::clamp(settings_.audioGains[i],0.f,1.f)*100)));
            Label(*package_,data,0xffffffffu,{value.begin(),value.end()});}
        else if(category_==2) {
            const auto& video=EditableVideoOptions();std::string value;float fraction=-1.f;
            switch(VideoRows(videoSection_)[i]) {
            case VideoRow::LevelOfDetail:value=std::to_string(video.levelOfDetail)+(CustomQuality(video)?" (Custom)":"");
                fraction=float(video.levelOfDetail-1)/4;break;
            case VideoRow::WindowMode:value=video.screenMode==ScreenMode::Windowed?"Windowed":video.screenMode==ScreenMode::Borderless?"Borderless":"Fullscreen";break;
            case VideoRow::Resolution:value=std::to_string(video.screenWidth)+" x "+std::to_string(video.screenHeight);break;
            case VideoRow::VSync:value=video.vsync?"On":"Off";break;
            case VideoRow::FpsLimit:value=video.fpsLimit<0?"Auto":video.fpsLimit==0?"Unlimited":std::to_string(video.fpsLimit);break;
            case VideoRow::Gamma:value=std::to_string(video.gammaPercent)+"%";break;
            case VideoRow::Brightness:value=std::to_string(video.brightnessPercent)+"%";break;
            case VideoRow::GraphicsProfile:value=video.graphicsProfile==GraphicsProfile::PC?"PC":
                video.graphicsProfile==GraphicsProfile::Xbox360?"Xbox 360":"Enhanced";break;
            case VideoRow::WorldLod:fraction=float(video.worldLod)/3;break;
            case VideoRow::ShadowDetail:fraction=float(video.shadowDetail)/2;break;
            case VideoRow::CarLod:value=video.carLod?"High":"Low";break;
            case VideoRow::RoadReflection:fraction=float(video.roadReflection)/3;break;
            case VideoRow::CarReflectionUpdate:value=video.carReflectionUpdate?"High":"Low";break;
            case VideoRow::CarReflection:fraction=float(video.carReflection)/3;break;
            case VideoRow::Rain:value=video.rain?"On":"Off";break;
            case VideoRow::OverBright:value=video.overBright?"On":"Off";break;
            case VideoRow::AntiAliasing:{const unsigned samples=platform::NativeAntiAliasingSamples(video.antiAliasingQuality,
                platform::NativeAntiAliasingSupport(),ConfiguredRenderBackend()==RenderBackend::Vulkan);
                fraction=float(video.antiAliasingQuality)/std::max(1u,platform::NativeAntiAliasingMaximum());
                value=samples<=1?"Off":std::to_string(samples)+"x";break;}
            case VideoRow::TextureFiltering:fraction=float(video.textureFiltering)/2;value=video.textureFiltering==2?"Anisotropic":video.textureFiltering==1?"Trilinear":"Bilinear";break;
            case VideoRow::Shadows:value=std::to_string(video.shadowResolution);break;
            case VideoRow::VisualTreatment:value=video.visualTreatment?"High":"Low";break;
            case VideoRow::MotionBlur:value=video.motionBlur?"On":"Off";break;
            case VideoRow::Overlay:value=video.perfOverlay?"On":"Off";break;
            }
            if(PublishSlider(slot,0,fraction))value.clear();
            Label(*package_,data,0xffffffffu,Ascii(value));
        } else if(category_==ExtendedCategory) {
            std::string value;
            switch(VideoRows(videoSection_)[i]) {
            case VideoRow::GraphicsProfile:{const auto profile=ConfiguredGraphicsProfile();
                value=profile==GraphicsProfile::PC?"PC":profile==GraphicsProfile::Xbox360?"Xbox 360":"Enhanced";break;}
            case VideoRow::Shadows:{const auto resolution=ShadowResolution();
                value=resolution==1024?"PC":resolution==2048?"Xbox":"Ultra";break;}
            case VideoRow::Gamma:value=std::to_string(ScreenGammaPercent())+"%";break;
            case VideoRow::Brightness:value=std::to_string(ScreenBrightnessPercent())+"%";break;
            case VideoRow::MotionBlur:value=MotionBlurEnabled()?"Enabled":"Disabled";break;
            case VideoRow::Overlay:value=PerfOverlayEnabled()?"On":"Off";break;
            default:break;
            }
            Label(*package_,data,0xffffffffu,Ascii(value));
        } else if(category_==3) {
            const unsigned row=GameplayRow(i);
            unsigned key;
            if(row<4)key=settings_.gameplay[row]?0x417b2604u:0x70dfe5c2u;
            else if(row==4)key=settings_.metric?0xaf70e736u:0xfbd74fc5u;
            else {const auto mode=settings_.gameplay[row-1];key=mode<std::size(mapModes)?mapModes[mode]:0;}
            Label(*package_,data,key);
        } else if(category_==4) {
            constexpr const char* styles[]{"Xbox","PlayStation","Stock","Nintendo Switch"};
            const auto value=i==0?std::string(styles[std::clamp(GamepadIcons(),1u,4u)-1]):
                std::to_string(i==1?LeftStickDeadzone():RightStickDeadzone())+"%";
            Label(*package_,data,0xffffffffu,Ascii(value));
        }
        // DrawDrivingCamera 51C910 publishes no name for modes 5 and 6.
        else if(playerRow==8)Label(*package_,data,settings_.splitTime<std::size(kSplitNames)?kSplitNames[settings_.splitTime]:0u);
        else if(playerRow==0)Label(*package_,data,settings_.camera<5?kCameraNames[settings_.camera]:0u);
        else if(playerRow==6)Label(*package_,data,settings_.manualTransmission?0x317d3005u:0x8cd532a0u);
        else Label(*package_,data,Toggle(settings_,playerRow)?0x417b2604u:0x70dfe5c2u);
        if(auto* nameObject=package_->FindHash(name))if(auto* dataObject=package_->FindHash(data)) {
            LayoutRow(*nameObject,*dataObject,i-first,*text_,anchors_);
            if(editing_&&directPage_&&category_==0&&(nameObject->justification&2u))
                if(const auto* arrow=package_->FindHash(Hash("LEFT_ARROW_"+std::to_string(slot+1)))) {
                    // The PC Audio labels end one authored chevron width
                    // before its centre: half for the image, half for the gap.
                    // Keep both arrows on the data anchor endpoints.
                    const float right=anchors_[4]-anchors_[6]*.5f-std::abs(arrow->FloatAt(0x38));
                    nameObject->slots[7]=std::bit_cast<unsigned>(right);
                }
        }
    }
    if(auto* cursor=package_->FindHash(0x06745352u)) {
        const auto script=Hash("POS"+std::to_string(row_-first+1));
        if(cursor->currentScriptHash!=script)cursor->SelectScript(script);
        Visible(*cursor,true);
    }
    if(auto* outline=package_->FindHash(0x557feaddu)) {
        if(outline->currentScriptHash!=0x001ca7c0u)outline->SelectScript(0x001ca7c0u);
        Visible(*outline,true);
    }
}
void NativeRaceOptions::Defaults() {
    if(!editing_)return;
    const NativeRaceSettings defaults;
    if(category_==0){settings_.audioGains=defaults.audioGains;settings_.audioModes=defaults.audioModes;}
    else if(category_==1) {
        const auto audioModes=settings_.audioModes;const auto gains=settings_.audioGains;const bool metric=settings_.metric;
        const auto gameplay=settings_.gameplay;settings_=defaults;settings_.audioGains=gains;settings_.audioModes=audioModes;settings_.metric=metric;settings_.gameplay=gameplay;
    } else if(category_==2){
        DefaultVideoOptions();
    }
    else if(category_==3){
        const auto primary=settings_.gameplay[0];settings_.gameplay=defaults.gameplay;settings_.metric=defaultMetric_;
        if(pausedPage_&&!primaryAllowed_)settings_.gameplay[0]=primary;
    }
    else if(category_==4)ResetGamepadOptions();
    else if(category_==ExtendedCategory){
        SaveGraphicsProfile(GraphicsProfile::PC);SaveShadowResolution(2048);
        SaveScreenCalibration(100,100);SaveMotionBlur(true);SavePerfOverlay(false);
    }
    changed_=true;Publish();
}
void NativeRaceOptions::Change(int direction) {
    if(!editing_)return;
    if(category_==0){
        if(directPage_ && row_>=5)settings_.audioModes[row_-5]=!settings_.audioModes[row_-5];
        else {auto& gain=settings_.audioGains[directPage_?menuAudioChannels[row_]:row_];gain=std::clamp(gain+float(direction)*.1f,0.f,1.f);}
    }
    else if(category_==2) {
        auto& video=EditableVideoOptions();
        const auto step=[&](unsigned current,unsigned count){return (current+count+(direction<0?-1:1))%count;};
        switch(VideoRows(videoSection_)[row_]) {
        case VideoRow::LevelOfDetail:ApplyQualityTier(video,unsigned(std::clamp(int(video.levelOfDetail)+direction,1,5)));break;
        case VideoRow::WindowMode:video.screenMode=static_cast<ScreenMode>(step(unsigned(video.screenMode),3));break;
        case VideoRow::Resolution:{
            const auto modes=platform::NativeScreenResolutions();
            if(modes.empty())return;
            const platform::NativeScreenResolution current{video.screenWidth,video.screenHeight};
            const auto found=std::find(modes.begin(),modes.end(),current);
            const unsigned index=found==modes.end()?(direction<0?unsigned(modes.size()-1):0):step(unsigned(found-modes.begin()),unsigned(modes.size()));
            video.screenWidth=modes[index].width;video.screenHeight=modes[index].height;break;
        }
        case VideoRow::VSync:video.vsync=!video.vsync;break;
        case VideoRow::FpsLimit:video.fpsLimit=NextVideoFps(video.fpsLimit,direction);break;
        case VideoRow::Gamma:video.gammaPercent=std::clamp(video.gammaPercent+direction*5,50,150);break;
        case VideoRow::Brightness:video.brightnessPercent=std::clamp(video.brightnessPercent+direction*5,50,150);break;
        case VideoRow::GraphicsProfile:video.graphicsProfile=video.graphicsProfile==GraphicsProfile::PC?
            GraphicsProfile::Xbox360:GraphicsProfile::PC;break;
        case VideoRow::WorldLod:video.worldLod=unsigned(std::clamp(int(video.worldLod)+direction,0,3));break;
        case VideoRow::ShadowDetail:video.shadowDetail=unsigned(std::clamp(int(video.shadowDetail)+direction,0,2));break;
        case VideoRow::CarLod:video.carLod=!video.carLod;break;
        case VideoRow::RoadReflection:video.roadReflection=unsigned(std::clamp(int(video.roadReflection)+direction,0,3));break;
        case VideoRow::CarReflectionUpdate:video.carReflectionUpdate=!video.carReflectionUpdate;break;
        case VideoRow::CarReflection:video.carReflection=unsigned(std::clamp(int(video.carReflection)+direction,0,3));break;
        case VideoRow::Rain:video.rain=!video.rain;break;
        case VideoRow::OverBright:video.overBright=!video.overBright;break;
        case VideoRow::AntiAliasing:video.antiAliasingQuality=step(std::min(video.antiAliasingQuality,platform::NativeAntiAliasingMaximum()),platform::NativeAntiAliasingMaximum()+1);break;
        case VideoRow::TextureFiltering:video.textureFiltering=step(video.textureFiltering,3);break;
        case VideoRow::Shadows:{constexpr unsigned sizes[]{1024,2048,4096};
            const unsigned index=video.shadowResolution==1024?0:video.shadowResolution==2048?1:2;
            video.shadowResolution=sizes[step(index,std::size(sizes))];break;}
        case VideoRow::VisualTreatment:video.visualTreatment=!video.visualTreatment;break;
        case VideoRow::MotionBlur:video.motionBlur=!video.motionBlur;break;
        case VideoRow::Overlay:video.perfOverlay=!video.perfOverlay;break;
        }
    } else if(category_==ExtendedCategory) {
        switch(VideoRows(videoSection_)[row_]) {
        case VideoRow::GraphicsProfile:{constexpr GraphicsProfile profiles[]{GraphicsProfile::PC,
                GraphicsProfile::Xbox360,GraphicsProfile::Enhanced};
            const unsigned index=unsigned(ConfiguredGraphicsProfile());
            SaveGraphicsProfile(profiles[(index+(direction<0?2u:1u))%3u]);break;}
        case VideoRow::Shadows:{constexpr unsigned sizes[]{1024,2048,4096};
            const unsigned resolution=ShadowResolution();
            const unsigned index=resolution==1024?0:resolution==2048?1:2;
            SaveShadowResolution(sizes[(index+(direction<0?2u:1u))%3u]);break;}
        case VideoRow::Gamma:{int gamma=ScreenGammaPercent(),brightness=ScreenBrightnessPercent();
            gamma=std::clamp(gamma+direction*5,50,150);SaveScreenCalibration(gamma,brightness);break;}
        case VideoRow::Brightness:{int gamma=ScreenGammaPercent(),brightness=ScreenBrightnessPercent();
            brightness=std::clamp(brightness+direction*5,50,150);SaveScreenCalibration(gamma,brightness);break;}
        case VideoRow::MotionBlur:SaveMotionBlur(!MotionBlurEnabled());break;
        case VideoRow::Overlay:SavePerfOverlay(!PerfOverlayEnabled());break;
        default:return;
        }
    } else if(category_==3) {
        const unsigned row=GameplayRow(row_);
        if(row<4)settings_.gameplay[row]=!settings_.gameplay[row];
        else if(row==4)settings_.metric=!settings_.metric;
        else {
            auto& mode=settings_.gameplay[row-1];
            mode=direction<0?(mode==0?2:mode-1):(mode>=2?0:mode+1);
        }
    } else if(category_==4) {
        if(row_==0)SaveGamepadIcons((std::clamp(GamepadIcons(),1u,4u)-1+unsigned(direction<0?3:1))%4+1);
        else {
            const unsigned current=row_==1?LeftStickDeadzone():RightStickDeadzone();
            SaveStickDeadzone(row_==2,unsigned(std::clamp(int(current)+direction,0,50)));
        }
    }
    else if(PlayerRow(row_)==0) {
        // StepDrivingCamera 51C870 wraps 0..6 and skips modes rejected by
        // CameraModeAvailability::IsAllowed for the current vehicle.
        auto mode=settings_.camera<=6?settings_.camera:2u;
        for(unsigned i=0;i<7;++i) {
            mode=(mode+(direction<0?6:1))%7;
            if(cameraModes_&(1u<<mode)){settings_.camera=mode;break;}
        }
    }
    else {
        const unsigned playerRow=PlayerRow(row_);
        if(playerRow==8)settings_.splitTime=settings_.splitTime?0:4;
        else Toggle(settings_,playerRow)=!Toggle(settings_,playerRow);
    }
    changed_=true;Publish();
}
bool NativeRaceOptions::Input(MainMenuEvent event) {
    if(!package_)return false;
    const bool confirmKey=event.message==0x0c407210u && !event.first;
    if(event.first&&(event.message==0xc98356bau||event.message==0x0c407210u||event.message==0x7eabca56u))
        event.first=ButtonGuid(std::uint32_t(event.first));
    if(event.first && (event.message==0x0c407210u||event.message==0x7eabca56u)) {
        const auto* button=package_->FindGuid(ButtonGuid(std::uint32_t(event.first)));
        if(button&&(button->hash==kBack||button->hash==kFrontendBack)){event.message=0x911ab364u;event.first=0;}
        else if(button&&(button->hash==kDefaults||button->hash==kFrontendDefaults)){event.message=0xd05fc3a3u;event.first=0;}
    }
    // The native window reports key 1 as Statistics; the authored footer uses
    // it for RestoreDefaults (UIOptionsScreen's D05FC3A3 handler).
    if(event.message==0xd05fc3a3u||event.message==0xc519bfc4u){Defaults();return false;}
    if(event.message==0x911ab364u){
        if(directPage_){if(category_==2)CancelVideoOptions();return true;}
        if(!editing_)return true;editing_=false;row_=category_;Publish();return false;
    }
    if(event.message==0x9cdd83cau && directPage_ && editing_ && category_==2){
        videoSection_=videoSection_==0?1u:0u;row_=first_=0;Publish();return false;
    }
    const auto* button=event.first ? package_->FindGuid(std::uint32_t(event.first)) : nullptr;
    const bool confirmButton=(event.message==0x0c407210u||event.message==0x7eabca56u) &&
        button && (button->hash==kAccept||button->hash==kFrontendAccept);
    if(editing_ && (confirmKey || confirmButton)){
        if(directPage_){
            if(category_!=2)return true;
            if(!VideoOptionsChanged()){CancelVideoOptions();return true;}
            PreviewVideoOptions();videoConfirmation_=true;return false;
        }
        editing_=false;
        row_=category_;
        Publish();
        return false;
    }
    if(event.first && (event.message==0xc98356bau||event.message==0x7eabca56u||event.message==0x0c407210u)) {
        auto hit=std::uint32_t(event.first);
        const unsigned visibleRows=editing_ && directPage_ && category_==0 ? 8u : 7u;
        for(unsigned i=0;i<visibleRows && first_+i<(editing_?RowCount():2u);++i) {
            auto* o=package_->FindHash(Hash("OPTION_NAME_"+std::to_string(i+1)));
            auto* d=package_->FindHash(Hash("OPTION_DATA_"+std::to_string(i+1)));
            if((o&&o->guid==hit)||(d&&d->guid==hit)){row_=first_+i;Publish();break;}
            for(auto prefix:{"LEFT_ARROW_","RIGHT_ARROW_"})
                if(auto* arrow=package_->FindHash(Hash(std::string(prefix)+std::to_string(i+1)));arrow&&arrow->guid==hit) {
                    row_=first_+i;
                    if(event.message!=0xc98356bau)
                        event.message=prefix==std::string_view("LEFT_ARROW_")?0x9120409eu:0xb5971bf1u;
                }
        }
    }
    const unsigned count=editing_?RowCount():2;
    // SliderRowList::Previous/Next (5A8CB0/5A8C50) play common code zero
    // for a wrapping list. This physical owner does not broadcast the key
    // through FNG; scripted accept/back sounds remain with their FNG owner.
    if(event.message==0x911c0a4bu) {
        if(navigationSound_)navigationSound_->Play(0);
        row_=(row_+count-1)%count;
    }
    else if(event.message==0x72619778u) {
        if(navigationSound_)navigationSound_->Play(0);
        row_=(row_+1)%count;
    }
    else if(event.message==0x9120409eu || event.message==0xb5971bf1u) {
        const auto settings=settings_;
        const auto video=category_==2?EditableVideoOptions():VideoOptions{};
        const unsigned section=videoSection_;
        const auto profile=ConfiguredGraphicsProfile();const auto shadows=ShadowResolution();
        const int gamma=ScreenGammaPercent(),brightness=ScreenBrightnessPercent();
        const bool motionBlur=MotionBlurEnabled(),overlay=PerfOverlayEnabled();
        const std::array pad{GamepadIcons(),LeftStickDeadzone(),RightStickDeadzone()};
        Change(event.message==0x9120409eu?-1:1);
        // SliderControl::Step (via 574BC0) distinguishes a real volume step.
        // The selected OPTION_NAME's direction response supplies common code 2
        // for player, gameplay and video rows as well as audio rows.
        const bool changed=editing_ && (settings!=settings_ ||
            (category_==2 && (video!=EditableVideoOptions() || section!=videoSection_)) ||
            (category_==ExtendedCategory && (profile!=ConfiguredGraphicsProfile() || shadows!=ShadowResolution() ||
                gamma!=ScreenGammaPercent() || brightness!=ScreenBrightnessPercent() ||
                motionBlur!=MotionBlurEnabled() || overlay!=PerfOverlayEnabled())) ||
            (category_==4 && pad!=std::array{GamepadIcons(),LeftStickDeadzone(),RightStickDeadzone()}));
        if(changed && navigationSound_)navigationSound_->Play(2);
    }
    else if(event.message==0x0c407210u||event.message==0x7eabca56u){
        if(!editing_){category_=row_;row_=0;editing_=true;}else Change(1);
    }
    Publish();return false;
}
bool NativeRaceOptions::ResolveVideoConfirmation(bool keep){
    if(keep&&AcceptVideoOptions())return true;
    // Original85347AE1 restores the saved display draft and stays on Video.
    CancelVideoOptions();BeginVideoOptions();Publish();return false;
}
bool NativeRaceOptions::TakeSettingsChanged(){return std::exchange(changed_,false);}
std::uint32_t NativeRaceOptions::ButtonGuid(std::uint32_t hit) const {
    if(!package_)return 0;
    auto* object=package_->FindGuid(hit);
    while(object) {
        if(object->hash==kAccept||object->hash==kBack||object->hash==kDefaults||
           object->hash==kFrontendAccept||object->hash==kFrontendBack||object->hash==kFrontendDefaults)return object->guid;
        for(unsigned i=1;i<=9;++i) {
            for(auto stem:{"OPTION_NAME_","OPTION_DATA_","LEFT_ARROW_","RIGHT_ARROW_"})
                if(object->hash==Hash(std::string(stem)+std::to_string(i)))return object->guid;
        }
        if(object->parent==std::size_t(-1))break;
        object=&package_->Objects()[object->parent];
    }
    return 0;
}
}
