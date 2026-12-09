#pragma once
#include "game/frontend/screens/native_quit_dialog.h"
#include <filesystem>
namespace nfs::render { class TextureArchive; }
namespace nfs::frontend::native {
// 595E20/58CEF0/5A15B0: owns one terminal arrest, including its deferred save.
class NativePostPursuitScreen {
public:
    bool Open(const std::filesystem::path&,NativePackageRegistry&,NativeTextResources&,render::TextureArchive&,
              std::span<const std::uint8_t> recordedProfile,unsigned carRecord,unsigned infractions,
              unsigned language,std::string& error);
    bool Input(MainMenuEvent,std::string& error);
    bool Advance(float,std::string& error);
    bool Active()const{return active_;}
    bool Complete()const{return complete_;}
    unsigned SelectionFlags()const{return selectionFlags_;}
    NativePackage& Package(){return package_;}
    NativePackage* Dialog(){return notice_.Active()?&notice_.Package():nullptr;}
    std::span<const std::uint8_t> Profile()const{return profile_;}
    void Close(){active_=false;}
private:
    bool Notifications(std::string&);
    bool Choose(unsigned,std::string&);
    void PublishMarkers();
    void Select(unsigned);
    unsigned MarkerCount()const;
    NativePackage package_;
    FrontendEvents events_;
    NativeQuitDialog notice_;
    NativePackageRegistry* registry_=nullptr;
    NativeTextResources* text_=nullptr;
    std::vector<std::uint8_t> profile_;
    unsigned row_=0,infractions_=0,total_=0,heldCash_=0,selectionFlags_=1;
    bool active_=false,complete_=false,accepting_=false,chosen_=false,seeded_=false,initialNotice_=false;
};
}
