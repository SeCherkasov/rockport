#include "game/frontend/resources/native_hud_resources.h"
#include "game/frontend/map/native_minimap.h"
#include "game/render/resources/texture_archive.h"
#include "platform/fp_environment.h"
#include "platform/game_directory.h"
#include <atomic>
#include <future>
#include <fstream>
#include <sstream>
#include <chrono>
#include <exception>
namespace nfs::frontend::native {
struct NativeHudResources::State {
    enum class Stage {Empty,Textures,Minimap,Gauge,Ready,Failed};
    struct Result {
        unsigned generation=0;Stage stage=Stage::Empty;
        std::unique_ptr<render::TextureArchive> textures;
        std::unique_ptr<NativeMinimap> minimap;
        std::string error;
    };
    Request request;
    unsigned generation=0;
    Stage stage=Stage::Empty;
    bool rebind=false;
    std::unique_ptr<render::TextureArchive> textures=std::make_unique<render::TextureArchive>();
    std::unique_ptr<NativeMinimap> minimap;
    std::shared_ptr<std::atomic_bool> cancelled;
    std::future<Result> pending;
    bool Same(const Request& other)const {
        const auto&a=request;const auto&b=other;
        return a.root==b.root&&a.event==b.event&&a.drag==b.drag&&a.induction==b.induction&&
            a.gauge.style==b.gauge.style&&a.gauge.ceiling==b.gauge.ceiling&&a.gauge.colours==b.gauge.colours&&
            a.gauge.redlinePosition==b.gauge.redlinePosition&&a.gauge.dragRedlinePosition==b.gauge.dragRedlinePosition;
    }
    void Join(){if(cancelled)*cancelled=true;if(pending.valid())pending.wait();pending={};cancelled.reset();}
    void Launch(Stage next) {
        stage=next;
        const auto input=request;const auto number=generation;
        const auto mode=platform::NativeFpMode::Capture();
        cancelled=std::make_shared<std::atomic_bool>(false);const auto stop=cancelled;
        pending=std::async(std::launch::async,[input,number,next,mode,stop] {
            mode.Apply();Result result;result.generation=number;result.stage=next;
            if(*stop)return result;
            try {
                if(next==Stage::Textures) {
                    result.textures=std::make_unique<render::TextureArchive>();
                    std::ifstream manifest(platform::BundledAssetPath("manifests/race-bundles.txt"));
                    if(!manifest){result.error="cannot open HUD resource manifest";return result;}
                    std::string line;unsigned matched=0;
                    while(std::getline(manifest,line)) {
                        if(*stop)return result;
                        std::istringstream row(line);std::string kind,family,path,extra;
                        if(!(row>>kind)||kind!="hud-textures")continue;
                        if(!(row>>family>>path)||(row>>extra)||(family!="race"&&family!="drag")) {
                            result.error="invalid HUD texture manifest record";return result;
                        }
                        if(family!=(input.drag?"drag":"race"))continue;
                        if(!result.textures->Load(input.root/path,result.error))return result;
                        ++matched;
                    }
                    if(!manifest.eof()||!matched)result.error="missing HUD texture resource family";
                } else if(next==Stage::Minimap) {
                    result.minimap=std::make_unique<NativeMinimap>();
                    result.minimap->PrepareResources(input.root,input.event,result.error);
                } else {
                    result.textures=std::make_unique<render::TextureArchive>();
                    if(input.drag) {unsigned key=0;PrepareNativeDragGaugeArt(input.root,input.gauge.ceiling,*result.textures,nullptr,key,result.error);}
                    else {NativeGaugeArt art;PrepareNativeGaugeArt(input.root,input.gauge.style,input.gauge.ceiling,*result.textures,nullptr,art,result.error,input.induction);}
                }
            }catch(const std::exception& failure){result.error=failure.what();}
            return result;
        });
    }
};
NativeHudResources::NativeHudResources():state_(std::make_unique<State>()){}
NativeHudResources::~NativeHudResources(){state_->Join();}
void NativeHudResources::Cancel(){auto&s=*state_;s.Join();++s.generation;s.stage=State::Stage::Empty;s.rebind=false;s.minimap.reset();s.textures=std::make_unique<render::TextureArchive>();}
bool NativeHudResources::Begin(Request request,std::string& error){
    auto&s=*state_;const bool retained=s.stage==State::Stage::Ready&&s.Same(request);
    s.Join();++s.generation;s.request=std::move(request);s.rebind=true;
    if(retained){error.clear();return true;}
    s.minimap.reset();s.textures=std::make_unique<render::TextureArchive>();
    try{s.Launch(State::Stage::Textures);}catch(const std::exception& failure){s.stage=State::Stage::Failed;error=failure.what();return false;}
    error.clear();return true;
}
bool NativeHudResources::Poll(NativePackage& hud,render::TextureArchive& shared,void* device,std::string& error){
    auto&s=*state_;
    if(s.stage==State::Stage::Empty)return true;
    if(s.stage==State::Stage::Failed){error="HUD resource owner failed";return false;}
    // Drain every actually completed stage; a render frame is not a stage timer.
    while(s.pending.valid()) {
        if(s.pending.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return true;
        auto result=s.pending.get();
        if(result.generation!=s.generation)return true;
        if(!result.error.empty()){s.stage=State::Stage::Failed;error=std::move(result.error);return false;}
        if(result.textures){
            if(!result.textures->Upload(device,error)){s.stage=State::Stage::Failed;return false;}
            s.textures->TakeRange(*result.textures,0,result.textures->Textures().size());
        }
        if(result.minimap)s.minimap=std::move(result.minimap);
        try {
            if(result.stage==State::Stage::Textures)s.Launch(s.request.drag?State::Stage::Gauge:State::Stage::Minimap);
            else if(result.stage==State::Stage::Minimap)s.Launch(State::Stage::Gauge);
            else s.stage=State::Stage::Ready;
        }catch(const std::exception& failure){s.stage=State::Stage::Failed;error=failure.what();return false;}
    }
    if(s.stage==State::Stage::Ready&&s.rebind){
        if(s.minimap&&!s.minimap->BindPrepared(hud,shared,device,error,s.textures.get())){s.stage=State::Stage::Failed;return false;}
        s.rebind=false;
    }
    return true;
}
bool NativeHudResources::Begun()const{return state_->stage!=State::Stage::Empty;}
bool NativeHudResources::Ready()const{return state_->stage==State::Stage::Ready&&!state_->rebind;}
unsigned NativeHudResources::Generation()const{return state_->generation;}
render::TextureArchive& NativeHudResources::Textures(){return *state_->textures;}
NativeMinimap* NativeHudResources::Minimap(){return Ready()?state_->minimap.get():nullptr;}
}
