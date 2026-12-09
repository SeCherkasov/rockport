#pragma once
#include "game/frontend/screens/native_main_menu_screen.h"
#include "game/frontend/text/native_text_resources.h"
#include <filesystem>
namespace nfs::frontend::native {
// Menu credits only: 532E90, 533030, 533160..5332xx. FNG events own
// cadence and motion; UTF-16 text and all line styles stay in external files.
class NativeMenuCredits {
public:
    bool BindPackage(NativePackage&,const std::filesystem::path& root,
                     const NativeLanguageSelection&,std::string& error,bool northAmerica=true,bool endGame=false);
    bool HandleMessage(MainMenuEvent);
    std::span<const MainMenuEvent> PendingEvents() const{return events_;}
    void ClearEvents(){events_.clear();}
    MainMenuTransition TakeTransition();
    std::size_t LineCount() const{return lines_.size();}
    std::size_t ActiveLines() const{return live_.size();}
    std::size_t EmittedLines() const{return emitted_;}
    const std::filesystem::path& TextPath() const{return textPath_;}
    const std::string& Error() const{return error_;}
private:
    bool Load(const std::filesystem::path&,std::string& error);
    void AdvanceLine();
    void Retire(unsigned guid);
    void Finish();
    NativePackage* package_=nullptr;
    std::vector<std::u16string> lines_;
    std::vector<unsigned> live_,free_;
    std::vector<MainMenuEvent> events_;
    std::size_t next_=0,emitted_=0;
    unsigned template_=0,parked_=0;
    bool rolling_=false,leaving_=false;
    bool endGame_=false;
    std::filesystem::path textPath_;
    std::string error_;
    MainMenuTransition transition_;
};
}
