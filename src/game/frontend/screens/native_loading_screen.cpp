#include "game/frontend/screens/native_loading_screen.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/types/fe_color_channels.h"
#include "game/render/resources/texture_archive.h"
#include "game/math/scalar/random.h"
#include "game/time/published_clock_ticks.h"
#include "game/file/archives/resource_bundle.h"
#include "platform/native_frontend_window.h"
#include "platform/game_directory.h"
#include "core/log.h"
#include "core/config.h"
#include <bit>
#include <fstream>
#include <sstream>
#include <thread>
#include <cstring>
#include <utility>
#include <algorithm>

namespace nfs::frontend::native {
namespace {
struct Tip {unsigned number=0,category=0,progress=0,flags=0;std::string name;};
unsigned Word(std::span<const std::uint8_t> bytes,unsigned offset) {
    unsigned value=0;if(offset+4<=bytes.size())std::memcpy(&value,bytes.data()+offset,4);return value;
}
}
bool NativeLoadingScreen::Open(NativePackageRegistry& packages,render::TextureArchive& textures,
        NativeTextResources& text,platform::frontend::Window& window,std::span<std::uint8_t> profile,
        const race::native::NativeRaceLaunch& launch,const NativePlayerCarCatalog& cars,std::string& error) {
    std::ifstream manifest(platform::BundledAssetPath("manifests/loading-tips.txt"));
    if(!manifest){error="cannot open loading-tips.txt";return false;}
    std::vector<Tip> tips;std::filesystem::path archive,bundlePath;std::string line;
    bool recordColourRead=false;
    while(std::getline(manifest,line)) {
        std::istringstream row(line);std::string kind;row>>kind;
        if(kind.empty()||kind[0]=='#')continue;
        if(kind=="archive") {std::string path;if(!(row>>path)){error="invalid loading-tip archive";return false;}archive=path;}
        else if(kind=="bundle") {std::string path;if(!(row>>path)){error="invalid loading bundle";return false;}bundlePath=path;}
        else if(kind=="driving-record-colour") {
            if(recordColourRead || !(row>>std::hex>>recordColour_)) {
                error="invalid driving loading-record colour";return false;
            }
            recordColourRead=true;
        }
        else if(kind=="tip") {
            Tip tip;if(!(row>>tip.number>>tip.name>>std::hex>>tip.category>>tip.progress>>tip.flags)) {
                error="invalid loading-tip descriptor";return false;
            }
            if(tip.number!=tips.size()){error="unordered loading-tip descriptor";return false;}
            tips.push_back(std::move(tip));
        } else {error="unknown loading-tip manifest record";return false;}
    }
    if(!manifest.eof()||tips.size()!=28||archive.empty()||bundlePath.empty()||!recordColourRead){error="incomplete loading-tip manifest";return false;}
    // UseRetailWidescreenAssets 4FB000 returns false on i686. Both ordinary
    // loading packages belong to THINSCREEN_GLOBAL even in a widescreen boot;
    // import only them, preserving the already resident wide menu packages.
    constexpr std::string_view loadingNames[]{"Loading.fng","Loading_Tips.fng"};
    file::ResourceBundle bundle;
    if(!packages.Find(loadingNames[0])||!packages.Find(loadingNames[1])) {
        if(!bundle.Read(bundlePath,error))return false;
        if(!bundle.Visit([&](unsigned kind,std::span<const std::uint8_t> payload) {
            if(kind!=NativePackageRegistry::RawChunk&&kind!=NativePackageRegistry::CompressedChunk)return true;
            unsigned key=0;
            if(kind==NativePackageRegistry::CompressedChunk)key=Word(payload,0);
            else if(payload.size()>0x28) {
                const auto* name=reinterpret_cast<const char*>(payload.data()+0x28);
                const auto end=std::find(payload.begin()+0x28,payload.end(),0);
                if(end!=payload.end())key=NativePackageRegistry::NameHash(std::string_view(name,std::size_t(end-(payload.begin()+0x28))));
            }
            for(const auto name:loadingNames)
                if(key==NativePackageRegistry::NameHash(name)&&!packages.Find(name))return packages.Register(kind,payload,error);
            return true;
        },error))return false;
    }
    // RegionLoadStart 666DE0 always constructs ELoadingScreenOn(mode=1).
    // 597CF0 checks the last usable car, then the world-map tutorial, before
    // 56ADA0 intersects category, startup-race and mode masks.
    const bool career=launch.mode!=race::native::NativeDriveMode::QuickRace;
    const bool noStartupRace=launch.mode==race::native::NativeDriveMode::FreeRoam;
    unsigned flags=Word(profile,0x401b),selected=28;
    const auto* car=cars.FindRecord(launch.ride.recordKey);
    unsigned idle=0;
    for(const auto& item:cars.Cars())if(item.hasCareerHeat&&item.impoundState==0)++idle;
    if(career&&noStartupRace&&idle==1&&car&&car->strikes==int(car->strikeBoxes)-1)selected=0; // 58EE30.
    else if(career&&noStartupRace&&(flags&0x20u)&&!(flags&0x80000u)) {
        selected=2;flags|=0x80000u; // RaiseNodeBit 56AEC0.
        if(profile.size()>=0x401f)std::memcpy(profile.data()+0x401b,&flags,4);
    } else {
        const unsigned rank=profile.size()>0x4014?profile[0x4014]:16u;
        const unsigned category=(flags&1u)?1u<<(rank&31u):0x1e000u;
        const unsigned progress=noStartupRace?0x11u:1u;
        std::vector<unsigned> candidates;
        for(const auto& tip:tips)
            if(tip.number!=27&&(tip.category&category)&&(tip.progress&progress)&&(tip.flags&0x20fu))
                candidates.push_back(tip.number);
        if(!candidates.empty())selected=candidates[math::RandomBelow(candidates.size())];
    }
    const auto* source=packages.Materialize(selected==28?"Loading.fng":"Loading_Tips.fng",error);
    if(!source)return false;
    package_=*source;events_.Clear();
    events_.Advance(package_,0); // PackageWasLoaded 525520.
    if(selected!=28) {
        const auto& tip=tips[selected];
        const unsigned key=NativePackageRegistry::NameHash(tip.name);
        if(!textures.Find(key)&&!textures.LoadMatching(std::filesystem::current_path()/archive,std::span(&key,1),error))return false;
        if(!textures.Find(key)){error="missing loading-tip image: "+tip.name;return false;}
        if(!textures.EnsureImage(window.Device(),key,error))return false;
        // LoadingTipsScreen 58EF50 clears the panel's hidden bit. Setup 57DFA0
        // publishes the image, localized strings, and its authored entry.
        package_.SetTreeVisible(0x06d91704u,true);
        for(const auto [object,suffix]:{std::pair{0xc5fbc710u,"_DESC"},std::pair{0x0d555245u,"_HEADER"}})
            if(auto* label=package_.FindHash(object)) {
                const unsigned key=NativePackageRegistry::NameHash(tip.name+suffix);
                if(!text.LookupExact(key)){error="missing loading-tip string: "+tip.name+suffix;return false;}
                label->text.clear();label->textHash=key;label->flags&=~2u;
            }
        auto* image=package_.FindHash(0xc9d77cb6u);auto* surface=package_.FindHash(0x3248e720u);
        if(!image||!surface||!surface->SelectScript(0x5079c8f8u)){error="missing loading-tip FNG objects";return false;}
        image->resourceHash=key;image->flags|=0x02400000u;
        imageShownTicks_=static_cast<unsigned>(copy::publishedWallClockTicks);
        waitForAccept_=(tip.flags&0x400u)!=0;
        LogInfo("Driving loading tip: %u %s",selected,tip.name.c_str());
    }
    // Load the textures referenced by this instance after the selected tip
    // has replaced its template image. FE text retains its usual fallback.
    std::vector<unsigned> missing;
    for (const auto& object : package_.Objects()) {
        if (object.kind != 1 && object.kind != 9 && object.kind != 12) continue;
        if (object.resourceHash && !textures.Find(object.resourceHash))
            missing.push_back(object.resourceHash);
    }
    if (!missing.empty() && !textures.LoadMatching(bundlePath,missing,error)) return false;
    for (const auto key : missing) {
        if (textures.Find(key) && !textures.EnsureImage(window.Device(),key,error)) return false;
    }
    previous_=std::chrono::steady_clock::now();
    LogInfo("Driving loading screen: %.*s",int(package_.Name().size()),package_.Name().data());
    return true;
}
bool NativeLoadingScreen::ApplyRecordColour(std::string& error) {
    // FrontendGameInterface::UpdateRecord 516630 publishes the driving
    // record variant for bit 0x10 after script advancement. It copies the
    // preset's four channels; the enclosing FNG group's pulse stays live.
    FEColorChannels colour;
    colour.AssignPacked(recordColour_);
    for(auto& object:package_.Objects())if(object.flags&0x10u) {
        if(object.slots.size()<4){error="loading record has no colour channels";return false;}
        for(unsigned i=0;i<4;++i)object.slots[i]=unsigned(colour.components[i]);
    }
    return true;
}
bool NativeLoadingScreen::Frame(platform::frontend::Window& window,render::TextureArchive& textures,
        NativeTextResources& text,std::string& error,const std::function<bool(float,const NativePackage*&)>& serviceReady) {
    const auto now=std::chrono::steady_clock::now();
    // Message_57DF10/EnterOnce_56AF70 require a completed load and more than
    // 20,000 published quarter-millisecond ticks. Long loading frames
    // advance these clocks by the original capped frame delta (65C6D0).
    const int elapsedTicks=std::bit_cast<int>(static_cast<unsigned>(copy::publishedWallClockTicks)-imageShownTicks_);
    if(ready_&&waitForAccept_&&!prompt_&&elapsedTicks>20000) {
        prompt_=true;events_.Dispatch(package_,{0x9938a38fu});
    }
    platform::frontend::Event input;
    while(window.Poll(input)) {
        if(input.type==platform::frontend::EventType::Quit){quit_=true;return false;}
        if(prompt_&&input.type==platform::frontend::EventType::KeyPress&&input.key==platform::frontend::Key::Accept)
            accepted_=true;
    }
    // Pump input at every safe loading boundary, but avoid presenting one
    // frame per texture/model when many small uploads complete together.
    if(presented_&&now-presentationFinished_<std::chrono::milliseconds(8))return true;
    const float elapsed=std::chrono::duration<float>(now-previous_).count();
    previous_=now;
    const NativePackage* overlay=nullptr;
    if(serviceReady&&!serviceReady(elapsed,overlay))return false;
    events_.AdvanceSeconds(package_,elapsed);
    if(!ApplyRecordColour(error))return false;
    if(!window.ApplyPendingVideoSettings()||!window.Begin()){error="cannot begin driving loading frame";return false;}
    bool rendered=frame_.Render(window,package_,textures,text);
    if(rendered&&ready_&&overlay) {
        // The game-flow5 uncontrolled layer uses the same authored HUD
        // placement and Xbox safe area as the subsequent driving frame.
        const bool hudScale=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360 &&
            overlay->Hash()==NativePackageRegistry::NameHash("EA_Trax.fng");
        rendered=overlayFrame_.Render(window,*overlay,textures,text,nullptr,false,nullptr,hudScale);
    }
    const bool presented=window.End(false);
    if(!rendered||!presented){error="cannot present driving loading frame";return false;}
    // Present may wait a full refresh. Give the loader time to make progress
    // after that wait before submitting the next animation frame.
    presentationFinished_=std::chrono::steady_clock::now();
    presented_=true;
    return true;
}
bool NativeLoadingScreen::Finish(platform::frontend::Window& window,render::TextureArchive& textures,
        NativeTextResources& text,std::string& error,const std::function<bool(float,const NativePackage*&)>& serviceReady) {
    ready_=true;
    do {
        if(!Frame(window,textures,text,error,serviceReady))return false;
        if(!waitForAccept_||accepted_)return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    } while(true);
}
}
