#pragma once
#include "game/frontend/screens/native_main_menu_screen.h"
#include "game/frontend/screens/native_menu_controls.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/screens/native_race_options.h"
namespace nfs::frontend::native {
// SettingsMainScreen528F30/545310 uses Pause_Main's real icon scroller.
class NativePauseSettings {
public:
    explicit NativePauseSettings(NativeRaceOptions& options):options_(options){}
    bool Bind(NativePackageRegistry&,NativeTextResources&,std::string&);
    void ReadProfile(std::span<const std::uint8_t> profile){profile_.assign(profile.begin(),profile.end());bindingsWritten_=false;}
    void SetRaceContext(int type,bool primaryAllowed){raceType_=type;primaryAllowed_=primaryAllowed;}
    void SetGamepadConnected(bool connected){connected_=connected;if(page_==4)controls_.SetGamepadConnected(connected);}
    bool Open(std::string&);
    bool Input(MainMenuEvent,std::string&);
    bool Advance(std::int32_t,std::string&);
    bool Closed()const{return closed_;}
    NativePackage* Package(){return dialog_.Active()?&dialog_.Package():&package_;}
    NativePackage* UnderDialog(){return dialog_.Active()?&package_:nullptr;}
    NativeMenuControls* Controls(){return page_==4&&!dialog_.Active()?&controls_:nullptr;}
    std::uint32_t ButtonGuid(std::uint32_t)const;
    bool WriteBindings(std::span<std::uint8_t>,std::string&)const;
    bool TakeBindingsChanged(){return std::exchange(bindingsChanged_,false);}
    bool BindingsReloadPending()const{return bindingsReload_;}
    std::span<const std::uint8_t> ControlProfile()const{return profile_;}
    bool TakeBindingsReload(){return std::exchange(bindingsReload_,false);}
private:
    bool Selector(std::string&);
    bool Page(unsigned,std::string&);
    bool Complete(std::string&);
    void LeavePage();
    void FlushEvents();
    bool SaveControls(std::string&);
    NativeRaceOptions& options_;
    NativePackageRegistry* registry_=nullptr;
    NativeTextResources* text_=nullptr;
    std::array<const NativePackage*,4> sources_{};
    NativePackage package_;
    FrontendEvents events_;
    MainMenuScreen menu_;
    NativeMenuControls controls_;
    NativeQuitDialog dialog_;
    NativeRaceSettings snapshot_;
    std::vector<std::uint8_t> profile_;
    unsigned selection_=0,page_=~0u,prompt_=0;
    int raceType_=-1;
    bool connected_=false,primaryAllowed_=false,leaving_=false,closed_=true;
    bool bindingsChanged_=false,bindingsReload_=false,bindingsWritten_=false,padOptions_=false;
};
}
