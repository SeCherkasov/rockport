#include "game/frontend/screens/native_pause_settings.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/portoptions.h"
#include "core/config.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include <algorithm>
namespace nfs::frontend::native {
namespace {
unsigned Hash(std::string_view value){return NativePackageRegistry::NameHash(value);}
constexpr MainMenuOption choices[]{
    {0xf37af144u,kExtendedOptionsTitle,0},
    {0xf37af144u,0xe76cd783u,0}, {0x8a006328u,0xe8e24508u,2},
    {0x4df98fb2u,0xd0cf6ee1u,3}, {0xd708efefu,0xf760eabeu,1},
    {0xa04a7b26u,0x04dc6db5u,4}};
}
bool NativePauseSettings::Bind(NativePackageRegistry& registry,NativeTextResources& text,std::string& error){
    registry_=&registry;text_=&text;
    constexpr const char* names[]{"Pause_Main.fng","Pause_Options.fng","Pause_PCDisplayOptions.fng","Pause_PC_Controller.fng"};
    for(unsigned i=0;i<4;++i){sources_[i]=registry.Materialize(names[i],error);if(!sources_[i])return false;}
    return true;
}
bool NativePauseSettings::Open(std::string& error){selection_=0;closed_=false;dialog_={};return Selector(error);}
bool NativePauseSettings::Selector(std::string& error){
    options_.UnbindPackage();package_=*sources_[0];events_.Clear();
    events_.Dispatch(package_,{Hash("INITIALIZE_SCREEN")});
    page_=~0u;leaving_=padOptions_=false;
    if(!menu_.BindCatalogue(package_,choices,0,error,selection_))return false;
    for(unsigned i=1;i<=9;++i)if(auto* image=package_.FindHash(Hash("option_"+std::to_string(i)));image&&image->slots.size()>=4){image->slots[0]=0x40;image->slots[1]=0xae;image->slots[2]=0xff;}
    package_.SetTreeVisible(0x812a09d4u,true);
    // SettingsMainScreen::SetCaptionAndRefresh uses the paused caption.
    for(auto key:{0x863404b5u,0xb71b576du})if(auto* object=package_.FindHash(key)){
        const auto publish=[&](auto&& self,NativeObject& node)->void {
            if(node.kind==2){node.textHash=0x1d7bb6c9u;node.text.clear();node.flags=(node.flags&~2u)|0x02400000u;}
            for(auto child:node.children)self(self,package_.Objects()[child]);
        };publish(publish,*object);
    }
    return true;
}
bool NativePauseSettings::Page(unsigned index,std::string& error){
    selection_=index;page_=index==0?6u:index-1u;leaving_=false;options_.UnbindPackage();
    package_=*sources_[page_==4?3:page_==1?2:1];events_.Clear();
    events_.Dispatch(package_,{Hash("INITIALIZE_SCREEN")});
    if(page_==4)return controls_.BindPackage(package_,*text_,profile_,connected_,error);
    if(!options_.BindPackage(package_,*text_,error))return false;
    snapshot_=options_.Settings();options_.SetPauseContext(raceType_,primaryAllowed_);
    options_.OpenPage(page_==6?NativeRaceOptions::ExtendedCategory:page_==0?0:page_==1?2:page_==2?3:1,true);return true;
}
void NativePauseSettings::LeavePage(){leaving_=true;events_.Dispatch(package_,{0x587c018bu});}
bool NativePauseSettings::SaveControls(std::string& error){
    if(!controls_.Dirty())return true;
    // A guest has a live default binding image but no serialized save target.
    if(profile_.empty())profile_.resize(NativeProfileImage::SerializedBytes);
    const auto previous=profile_;
    if(!controls_.WriteProfile(profile_,error))return false;
    if(profile_!=previous)bindingsWritten_=bindingsChanged_=bindingsReload_=true;
    return true;
}
bool NativePauseSettings::Complete(std::string& error){
    const auto action=menu_.TakeCompletedAction();
    if(action.message==0x911ab364u){closed_=true;return true;}
    if(action.message==0x0c407210u)return Page(unsigned(menu_.SelectedIndex()),error);
    return true;
}
bool NativePauseSettings::Input(MainMenuEvent event,std::string& error){
    if(dialog_.Active()){dialog_.Input(event);return true;}
    if(leaving_)return true;
    if(page_==~0u){
        if(!events_.InputEnabled())return true;
        const bool wasLive=menu_.InputLive();menu_.HandleMessage(event);
        if(wasLive&&!menu_.InputLive()){
            // SettingsMainScreen545310 chooses its own entry script. MainMenu_Sub's
            // generic leave broadcast is not Pause_Main's transition owner.
            auto* entry=package_.FindHash(0x47ff4e7cu);
            if(!entry||!entry->SelectScript(0xde6eff34u)){
                error="pause settings selector is missing its native leave script";return false;
            }
        }
        return Complete(error);
    }
    if(page_==4){
        controls_.HandleMessage(event);
        if(!SaveControls(error))return false;
        if(controls_.TakeDefaultsPrompt())prompt_=0x8aef5ae8u;
        else if(controls_.TakeDeviceSwitchPrompt())prompt_=0xf98fa043u;
        if(prompt_&&!dialog_.OpenConfirmation(*registry_,*text_,prompt_,error,{},true))return false;
        if(controls_.TakeGamepadOptionsRequest()){
            padOptions_=true;page_=5;options_.UnbindPackage();package_=*sources_[1];events_.Clear();
            events_.Dispatch(package_,{Hash("INITIALIZE_SCREEN")});
            if(!options_.BindPackage(package_,*text_,error))return false;
            options_.OpenPage(4,true);
        }
        return true;
    }
    if(event.first&&(event.message==0x0c407210u||event.message==0x7eabca56u)){
        if(const auto* button=package_.FindGuid(options_.ButtonGuid(event.first))){
            if(button->hash==0x523250e9u||button->hash==0xc0a32823u)event={0x911ab364u};
            else if(button->hash==0x3fc72f9du||button->hash==0xd6463100u)event={0xc519bfc4u};
        }
    }
    if(event.message==0xc519bfc4u){prompt_=0x8aef5ae8u;return dialog_.OpenConfirmation(*registry_,*text_,prompt_,error,{},true);}
    if(event.message==0x911ab364u&&page_!=5&&
        (options_.Settings()!=snapshot_||(page_==1&&VideoOptionsChanged()))){
        prompt_=0xe9cb802fu;return dialog_.OpenConfirmation(*registry_,*text_,prompt_,error,{},true);
    }
    if(options_.Input(event))LeavePage();
    if(options_.TakeVideoConfirmationRequest()){
        prompt_=0x07770ce7u;return dialog_.OpenTimedVideo(*registry_,*text_,true,error);
    }
    return true;
}
void NativePauseSettings::FlushEvents(){
    if(page_==~0u){for(auto event:menu_.PendingEvents())if(event.message!=0x587c018bu)events_.Dispatch(package_,event);menu_.ClearEvents();}
    else if(page_==4){for(auto event:controls_.PendingEvents())events_.Dispatch(package_,event);controls_.ClearEvents();}
}
bool NativePauseSettings::Advance(std::int32_t milliseconds,std::string& error){
    if(closed_)return true;
    if(dialog_.Active()){
        dialog_.Advance(milliseconds);
        if(auto answer=dialog_.TakeAnswer()){
            if(prompt_==0x07770ce7u){
                if(options_.ResolveVideoConfirmation(*answer))LeavePage();
            }else if(prompt_==0xe9cb802fu&&*answer){
                options_.SetSettings(snapshot_);if(page_==1)CancelVideoOptions();LeavePage();
            }else if(prompt_==0x8aef5ae8u&&*answer){
                if(page_==4){controls_.RestoreDefaults();if(!SaveControls(error))return false;}
                else options_.Input({0xd05fc3a3u});
            }else if(prompt_==0xf98fa043u){controls_.ConfirmDeviceSwitch(*answer);if(!SaveControls(error))return false;}
            prompt_=0;
        }
        return true;
    }
    if(page_==~0u){
        menu_.Update(float(milliseconds)/1000.f);
        // SettingsMainScreen545250 publishes the paused orange scroller.
        for(unsigned i=1;i<=9;++i)if(auto* image=package_.FindHash(Hash("option_"+std::to_string(i)));image&&image->slots.size()>=4){image->slots[0]=0x40;image->slots[1]=0xae;image->slots[2]=0xff;}
    }
    else if(page_==4){controls_.Update(float(milliseconds)/1000.f);if(!SaveControls(error))return false;}
    else if(!leaving_)options_.RefreshPage();
    FlushEvents();events_.Advance(package_,milliseconds);
    for(auto event:events_.TakeNotifications()){
        if(page_==~0u)menu_.HandleMessage(event);
        else if(page_==4){controls_.HandleMessage(event);if(!controls_.TakeTransition().package.empty())return Selector(error);}
        else if(leaving_&&event.message==0xe1fde1d1u){
            if(padOptions_){padOptions_=false;return Page(5,error);}return Selector(error);
        }
    }
    return page_==~0u?Complete(error):true;
}
std::uint32_t NativePauseSettings::ButtonGuid(std::uint32_t hit)const{
    if(dialog_.Active()){constexpr unsigned keys[]{0xb8a7c6ccu,0xb8a7c6cdu};return NativeButtonGuid(dialog_.Package(),hit,keys);}
    return page_==~0u?hit:page_==4?controls_.ButtonGuid(hit):options_.ButtonGuid(hit);
}
bool NativePauseSettings::WriteBindings(std::span<std::uint8_t> target,std::string& error)const{
    if(!bindingsWritten_||profile_.empty()||target.empty())return true;
    // Merge only the native controller's binding fields; never overwrite live
    // race/profile changes with this page's opening snapshot.
    return controls_.WriteProfile(target,error);
}
}
